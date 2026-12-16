// PlantsService for real builds (EXPO_PUBLIC_MOCK_AUTH unset, Supabase configured). Real: listPlants, getPlantDetail (with the 168-hour grid, null gaps),
// listPhotos, deletePlant, removePhotoObjects, exportData. NOT real: releaseDevice (POST /device-release, still "not configured").
// A-107 (Arsany, option b): for JSON, exportData also downloads every photo behind the signed URLs into ONE archive (export.json + photos/*) and hands that over.
// If any photo fails, nothing is handed over and exportData rejects (photos_failed / photos_expired / photos_rejected / photos_none / photos_too_large / photos_archive), so the gate stays closed. CSV never counts as complete.
// `exported` semantics: exportData resolves ONLY after the file hand-off succeeded (written, shared, user confirmed), so the delete gate cannot open on a
// fetch that never reached the user. Any failure rejects with PlantsError('network') and leaves the gate closed.
import { PlantsError, type AlertKind, type ExportResult, type HourlyPoint, type PlantDetail, type PlantPhoto, type PlantSummary, type PlantsService } from './types';
import { LOCATION_TYPES, SOIL_TYPES, type LocationType, type SoilType } from '../provisioning/types';
import { unconfiguredPlants } from './unconfiguredPlants';
import { hourlyGrid, HOURS } from './hourly';
import { isPhotoPath } from './photoPath';
import { call, removeObjects, rpc, selectAll, type RestDeps } from './plantsRest';
import { ExportApiError, fetchExport, type ExportFormat } from '../export/exportClient';
import { HandOffError, type FileHandOff } from '../export/fileHandOff';
import { PhotoExportError, downloadPhotos, readPhotoRefs } from '../export/photoExport';
import { buildStoredZip } from '../export/zip';

export interface RealPlantsDeps {
  baseUrl: string;
  publishableKey: string;
  getAccessToken: () => Promise<string | null>;
  handOff: FileHandOff;
  now?: () => Date;
  fetchImpl?: typeof fetch;
  /** photo downloads; defaults to fetchImpl. Separate so tests can see what is fetched from where. */
  photoFetchImpl?: typeof fetch;
}

/**
 * Name of the per-sensor id column in plant_status (A-196; A-223 option b: read by join, = devices.hw_id, for v1 devices too).
 * Live since migration 20261212000014 (A-228), so it is in detailCols. The one place that names it.
 */
export const SENSOR_ID_FIELD = 'sensor_id';

const fileName = (now: Date) => `plant-monitor-export-${now.toISOString().slice(0, 10)}.zip`; // json: export.json + photos/, csv: the tables

const ALERTS: readonly string[] = ['too_dry', 'too_wet', 'low_battery', 'device_offline', 'wetting_unexpected', 'waterlogged', 'sensor_out_of_soil', 'sensor_fault'];
const UUID = /^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$/i;
const bad = (m: string) => new PlantsError('unknown', m);
const num = (v: unknown): number | null => (typeof v === 'number' && Number.isFinite(v) ? v : null);
const str = (v: unknown): string | null => (typeof v === 'string' ? v : null);
/** Malformed sensor_id (not a string, blank, over 64 chars = the schema maxLength) counts as absent: the row falls back to the device id. [assumption: lenient on the nw- pattern, v1 hw_id forms are not pinned] */
const sensorIdOf = (v: unknown): string | null => (typeof v === 'string' && v.trim() !== '' && v.length <= 64 ? v : null);

/** plant_status row -> PlantSummary. A row without id, name or a valid location/soil is an error, never a half-filled plant. */
export function toSummary(r: Record<string, unknown>): PlantSummary {
  const id = str(r.plant_id), name = str(r.name);
  if (!id || !name) throw bad('plant row without id or name');
  if (!(LOCATION_TYPES as readonly unknown[]).includes(r.location_type) || !(SOIL_TYPES as readonly unknown[]).includes(r.soil_type)) throw bad('plant row with unknown location or soil type');
  const ts = str(r.reading_ts);
  return {
    id, name, locationType: r.location_type as LocationType, area: str(r.area), soilType: r.soil_type as SoilType,
    deviceId: str(r.device_id), deviceName: str(r.device_name), lastSeenAt: str(r.last_seen_at),
    openAlerts: (Array.isArray(r.open_alerts) ? r.open_alerts : []).filter((k): k is AlertKind => typeof k === 'string' && ALERTS.includes(k)),
    dryThresholdPct: num(r.dry_threshold_pct) ?? 25, wetThresholdPct: num(r.wet_threshold_pct) ?? 85,
    forecastH: num(r.forecast_h),
    sensorId: sensorIdOf(r[SENSOR_ID_FIELD]),
    latest: ts ? { ts, moisturePct: num(r.moisture_pct), tempC: num(r.temp_c), rhPct: num(r.rh_pct), lux: num(r.lux), vbatMv: num(r.vbat_mv) } : null,
  };
}

function toHourly(r: Record<string, unknown>): HourlyPoint | null {
  const hour = str(r.hour);
  if (!hour || !Number.isFinite(Date.parse(hour))) return null;
  return { hour, n: num(r.n), moistureAvg: num(r.moisture_avg), moistureMin: num(r.moisture_min), moistureMax: num(r.moisture_max), tempAvg: num(r.temp_avg), rhAvg: num(r.rh_avg), luxAvg: num(r.lux_avg), vbatMinMv: num(r.vbat_min_mv) };
}

export function createRealPlants(d: RealPlantsDeps): PlantsService {
  const rest: RestDeps = { baseUrl: d.baseUrl, publishableKey: d.publishableKey, getAccessToken: d.getAccessToken, fetchImpl: d.fetchImpl };
  const now = () => (d.now ?? (() => new Date()))();
  const checkId = (id: string) => { if (!UUID.test(id)) throw new PlantsError('not_found'); };
  const detailCols = 'plant_id,name,location_type,area,soil_type,device_id,device_name,last_seen_at,open_alerts,dry_threshold_pct,wet_threshold_pct,forecast_h,reading_ts,moisture_pct,temp_c,rh_pct,lux,vbat_mv,sensor_id';
  return {
    ...unconfiguredPlants(),
    async listPlants() {
      return (await selectAll(rest, `plant_status?select=${detailCols}&order=name.asc,plant_id.asc`)).map(toSummary);
    },
    async getPlantDetail(plantId) {
      checkId(plantId);
      const rows = await selectAll(rest, `plant_status?select=${detailCols}&plant_id=eq.${plantId}`);
      if (rows.length === 0) throw new PlantsError('not_found');
      const at = now();
      const start = new Date(Math.floor(at.getTime() / 3600_000) * 3600_000 - (HOURS - 1) * 3600_000).toISOString();
      const hourly = (await selectAll(rest, `readings_hourly?select=hour,n,moisture_avg,moisture_min,moisture_max,temp_avg,rh_avg,lux_avg,vbat_min_mv&plant_id=eq.${plantId}&hour=gte.${encodeURIComponent(start)}&order=hour.asc`))
        .map(toHourly).filter((p): p is HourlyPoint => p !== null);
      const detail: PlantDetail = { plant: toSummary(rows[0]), hourly: hourlyGrid(hourly, at) };
      return detail;
    },
    async updatePlant(plantId, fields) {
      checkId(plantId);
      if (!fields.name.trim() || !fields.area.trim() || !(LOCATION_TYPES as readonly string[]).includes(fields.locationType) || !(SOIL_TYPES as readonly string[]).includes(fields.soilType)) throw bad('invalid plant fields');
      // the user's session: RLS lets the owner update own rows only; an empty answer means no row was visible (not found, or not theirs)
      const body = { name: fields.name.trim(), location_type: fields.locationType, area: fields.area.trim(), soil_type: fields.soilType };
      const { json } = await call(rest, `/rest/v1/plants?id=eq.${plantId}`, { method: 'PATCH', body, prefer: 'return=representation' });
      if (!Array.isArray(json)) throw bad('unexpected response');
      if (json.length === 0) throw new PlantsError('not_found');
    },
    async listPhotos(plantId): Promise<PlantPhoto[]> {
      checkId(plantId);
      return (await selectAll(rest, `plant_images?select=id,plant_id,taken_at,storage_path&plant_id=eq.${plantId}&order=taken_at.asc,id.asc`)).map((r) => {
        const id = str(r.id), pid = str(r.plant_id), takenAt = str(r.taken_at), storagePath = str(r.storage_path);
        if (!id || !pid || !takenAt || !storagePath) throw bad('photo row incomplete');
        return { id, plantId: pid, takenAt, storagePath };
      });
    },
    async deletePlant(plantId) {
      checkId(plantId);
      const res = (await rpc(rest, 'delete_plant', { p_plant: plantId })) as { photo_paths?: unknown } | null;
      // the plant is already gone when this answer arrives; a malformed list must not look like "no photos" (NFR-07), so it is an error the caller can see
      if (!res || !Array.isArray(res.photo_paths) || !res.photo_paths.every((p) => typeof p === 'string')) throw bad('delete_plant answer without photo_paths');
      return { photoPaths: res.photo_paths as string[] };
    },
    async removePhotoObjects(paths) {
      if (paths.length === 0) return;
      // The plant rows are already gone (delete_plant), so one odd path must not orphan the others: remove every well-formed path, then report the rest.
      // Storage policy photos_own already confines the call to the caller's own folder; the shape check only keeps traversal-like strings out of the request.
      const good = paths.filter((p) => isPhotoPath(p));
      const left = paths.filter((p) => !isPhotoPath(p));
      for (let i = 0; i < good.length; i += 100) {
        try { await removeObjects(rest, 'plant-photos', good.slice(i, i + 100)); }
        catch (e) {
          const code = e instanceof PlantsError ? e.code : 'unknown';
          throw new PlantsError(code, e instanceof Error ? e.message : undefined, [...good.slice(i), ...left]);
        }
      }
      if (left.length > 0) throw new PlantsError('unknown', 'photo path outside the <uid>/<plant_id>/<file> layout', left);
    },
    async exportData(format): Promise<ExportResult> {
      const token = await d.getAccessToken().catch(() => null);
      let payload;
      try {
        payload = await fetchExport({ baseUrl: d.baseUrl, publishableKey: d.publishableKey, accessToken: token ?? '', format, fetchImpl: d.fetchImpl });
      } catch (e) {
        throw new PlantsError(e instanceof ExportApiError && e.code === 'unauthorized' ? 'unknown' : 'network', e instanceof Error ? e.message : undefined);
      }
      const now = d.now ?? (() => new Date());
      const name = fileName(now());
      let bytes = payload.bytes;
      let photoCount: number | null = null;
      let photosMissing = 0;
      if (format === 'json') {
        const refs = readPhotoRefs(payload.bytes);
        if (!refs) throw new PlantsError('photos_failed', 'export has no photo list', { failed: 0, total: 0 }); // cannot prove the copy is complete
        try {
          const got = await downloadPhotos(refs, { baseUrl: d.baseUrl, fetchImpl: d.photoFetchImpl ?? d.fetchImpl, now });
          // C2 (Theo): photos listed but not one saved = nothing to give the user; a systematic signing/path bug would otherwise unlock delete. `url:null` is "missing, not blocking" only when >= 1 photo was saved or the list is empty.
          if (got.total > 0 && got.saved.length === 0) throw new PlantsError('photos_none', 'photos listed but none could be saved', { failed: got.total, total: got.total });
          bytes = buildStoredZip([{ name: 'export.json', bytes: payload.bytes }, ...got.saved.map((s) => ({ name: s.entryName, bytes: s.bytes }))], now());
          photoCount = got.saved.length; photosMissing = got.missing;
        } catch (e) {
          if (e instanceof PlantsError) throw e;
          if (!(e instanceof PhotoExportError)) throw new PlantsError('photos_archive', 'photo archive failed'); // e.g. archive too large / out of memory: not a per-photo failure, no counts
          throw new PlantsError(e.reason === 'expired' ? 'photos_expired' : e.reason === 'rejected_host' ? 'photos_rejected' : e.reason === 'too_large' ? 'photos_too_large' : 'photos_failed', e.message, { failed: e.failed, total: e.total });
        }
      }
      try {
        await d.handOff({ fileName: name, contentType: 'application/zip', bytes });
      } catch (e) {
        throw new PlantsError('unknown', e instanceof HandOffError ? e.message : 'export hand-off failed');
      }
      return { format, fileName: name, contentType: 'application/zip', plantCount: payload.plantCount, photoCount, complete: format === 'json', photosMissing };
    },
  };
}
