// Premium view: latest hub-fed readings and forecast badge per plant (task 7.8). Forecast: ADR-019 decision 3, rule-based (FR-E01 is deferred) for the badge dry soon / OK from forecast_h,
// FR-P04 (premium only: free accounts never call listPlants and see the standard screen unchanged), NFR-06 (own rows only, RLS).
// Mocked backend: a PlantsService whose listPlants is a jest mock, and a fake analytics service. No Supabase call, no network, no phone.
import React from 'react';
import { act, render, screen, fireEvent } from '@testing-library/react-native';
import { SafeAreaProvider } from 'react-native-safe-area-context';
import { AuthProvider } from '../auth/AuthContext';
import { createFakeAuth } from '../auth/fakeAuth';
import { PremiumDashboardScreen } from '../screens/PremiumDashboardScreen';
import { PlantsProvider } from '../plants/PlantsContext';
import { unconfiguredPlants } from '../plants/unconfiguredPlants';
import { createRealPlants, SENSOR_ID_FIELD, toSummary } from '../plants/realPlants';
import { forecastBadge, DRY_SOON_HOURS } from '../plants/forecast';
import { PlantsError, type PlantSummary, type PlantsService } from '../plants/types';
import type { AnalyticsService } from '../analytics/analyticsApi';
import type { AnalyticsResponse, AnalyticsWindow } from '../analytics/analyticsModel';
import { t } from '../i18n';

// Test fixtures (not app data).
const plant = (over: Partial<PlantSummary> & { id: string; name: string }): PlantSummary => ({
  locationType: 'house', area: 'Kitchen', soilType: 'potting', deviceId: 'd-1', deviceName: 'NW-d1', lastSeenAt: '2026-12-05T10:00:00Z', openAlerts: [],
  dryThresholdPct: 25, wetThresholdPct: 85, forecastH: 30,
  latest: { ts: '2026-12-05T10:00:00Z', moisturePct: 38.2, tempC: 21.4, rhPct: 48, lux: 1240, vbatMv: 3820 },
  ...over,
});
const basil = plant({ id: 'p-basil', name: 'Basil' });
const cactus = plant({ id: 'p-cactus', name: 'Cactus', forecastH: 6, latest: { ts: '2026-12-05T10:00:00Z', moisturePct: 12, tempC: null, rhPct: null, lux: null, vbatMv: 3700 } });
const fern = plant({ id: 'p-fern', name: 'Fern', forecastH: 72 });
const offline = plant({ id: 'p-orchid', name: 'Orchid', forecastH: null, latest: null });
const noSensor = plant({ id: 'p-rubber', name: 'Rubber tree', deviceId: null, deviceName: null, lastSeenAt: null, forecastH: null, latest: null });

const svcWith = (isPremium: boolean) => ({
  ...createFakeAuth(),
  getSession: async () => ({ id: 'user-test', email: 'test@example.invalid' }),
  getProfile: async () => ({ displayName: null, isPremium }),
});
const analyticsStub = (): AnalyticsService => ({ fetchWindow: jest.fn(async (w: AnalyticsWindow): Promise<AnalyticsResponse> => ({ windowDays: w, plants: [] })) });
const plantsMock = (listPlants: PlantsService['listPlants']) => ({ ...unconfiguredPlants(), listPlants: jest.fn(listPlants) }) as PlantsService & { listPlants: jest.Mock };

const frame = { frame: { x: 0, y: 0, width: 390, height: 844 }, insets: { top: 0, left: 0, right: 0, bottom: 0 } };
const mount = async (isPremium: boolean, plants: PlantsService) => {
  await render(<SafeAreaProvider initialMetrics={frame}><AuthProvider service={svcWith(isPremium)}><PlantsProvider service={plants}>
    <PremiumDashboardScreen analytics={analyticsStub()} onBack={() => undefined} onPremium={() => undefined} />
  </PlantsProvider></AuthProvider></SafeAreaProvider>);
};

describe('forecast badge model (ADR-019 decision 3)', () => {
  test('dry soon at or under the proposed 24 h, OK above, no data for null or a non-number', () => {
    expect(DRY_SOON_HOURS).toBe(24);
    expect(forecastBadge(0)).toBe('dry_soon');
    expect(forecastBadge(6)).toBe('dry_soon');
    expect(forecastBadge(24)).toBe('dry_soon');
    expect(forecastBadge(24.1)).toBe('ok');
    expect(forecastBadge(72)).toBe('ok');
    expect(forecastBadge(null)).toBe('no_data');
    expect(forecastBadge(undefined)).toBe('no_data');
    expect(forecastBadge(Number.NaN)).toBe('no_data');
  });
});

describe('plant_status row -> summary keeps forecast_h (ADR-019 decision 3, NFR-06)', () => {
  const row = (forecast: unknown): Record<string, unknown> => ({ plant_id: 'p1', name: 'Basil', location_type: 'house', area: 'Kitchen', soil_type: 'potting', device_id: 'd1', device_name: 'NW-d1', last_seen_at: null, open_alerts: [], dry_threshold_pct: 25, wet_threshold_pct: 85, forecast_h: forecast, reading_ts: null });
  test('a forecast number is read as a number', () => expect(toSummary(row(6.5)).forecastH).toBe(6.5));
  test('a null forecast stays null (no data, never 0)', () => expect(toSummary(row(null)).forecastH).toBeNull());
  test('a non-number forecast is null, not 0', () => expect(toSummary(row('soon')).forecastH).toBeNull());
});

describe('premium latest readings: plan gate (FR-P04)', () => {
  test('free account: standard screen unchanged, listPlants is never called, no latest section', async () => {
    const plants = plantsMock(async () => [basil]);
    await mount(false, plants);
    expect(await screen.findByText(t('dashboard.upgrade.title'))).toBeTruthy();
    expect(plants.listPlants).not.toHaveBeenCalled();
    expect(screen.queryByTestId('latest-readings')).toBeNull();
    expect(screen.queryByText(t('dashboard.latest.title'))).toBeNull();
    expect(screen.queryByText('Basil')).toBeNull();
  });

  test('premium account: the cloud is read once for the latest section', async () => {
    const plants = plantsMock(async () => [basil]);
    await mount(true, plants);
    expect(await screen.findByTestId('latest-readings')).toBeTruthy();
    expect(plants.listPlants).toHaveBeenCalledTimes(1);
  });
});

describe('premium latest readings: content (ADR-019 decision 3, FR-P01)', () => {
  test('latest values and the forecast badge per plant, from the response', async () => {
    await mount(true, plantsMock(async () => [basil, cactus]));
    expect(await screen.findByTestId('latest-p-basil-d-1')).toBeTruthy();
    const b = screen.getByTestId('latest-p-basil-d-1');
    expect(b).toBeTruthy();
    expect(screen.getByText('OK')).toBeTruthy();
    expect(screen.getByText('Dry soon')).toBeTruthy();
    expect(screen.getByText(t('dashboard.latest.forecast', { text: t('dashboard.latest.forecast.hours', { hours: 30 }) }))).toBeTruthy();
    expect(screen.getByText(t('dashboard.latest.forecast', { text: t('dashboard.latest.forecast.hours', { hours: 6 }) }))).toBeTruthy();
    expect(screen.getByText(t('dashboard.latest.soil', { value: '38.2 %' }))).toBeTruthy();
    expect(screen.getByText(t('dashboard.latest.temp', { value: '21.4 °C' }))).toBeTruthy();
    expect(screen.getByText(t('dashboard.latest.rh', { value: '48 %' }))).toBeTruthy();
    expect(screen.getByText(t('dashboard.latest.lux', { value: '1240 lx' }))).toBeTruthy();
    expect(screen.getByText(t('dashboard.latest.battery', { value: '3.82 V' }))).toBeTruthy();
    expect(screen.getByText(t('dashboard.latest.soil', { value: '12.0 %' }))).toBeTruthy();
  });

  test('null values show as "no data" and never as 0', async () => {
    await mount(true, plantsMock(async () => [cactus]));
    await screen.findByTestId('latest-p-cactus-d-1');
    expect(screen.getByText(t('dashboard.latest.temp', { value: 'no data' }))).toBeTruthy();
    expect(screen.getByText(t('dashboard.latest.rh', { value: 'no data' }))).toBeTruthy();
    expect(screen.getByText(t('dashboard.latest.lux', { value: 'no data' }))).toBeTruthy();
    expect(screen.queryByText(/ 0(\.0)? ?(°C|%|lx| V)/)).toBeNull();
  });

  test('forecast 72 h shows "more than 3 days", a null forecast shows the no-data badge and text', async () => {
    await mount(true, plantsMock(async () => [fern, offline]));
    expect(await screen.findByText(t('dashboard.latest.forecast', { text: t('dashboard.latest.forecast.days') }))).toBeTruthy();
    expect(screen.getByText('OK')).toBeTruthy();
    expect(screen.getByText(t('dashboard.latest.forecast', { text: 'no data' }))).toBeTruthy();
    expect(screen.getAllByText('no data')).toHaveLength(1);   // exact text: the badge of the plant without a forecast (its forecast line reads 'Forecast: no data')
    expect(screen.getByText(t('dashboard.latest.none'))).toBeTruthy();
  });

  test('a sensor with no reading shows one "No reading yet." line, not a "no data" line per field', async () => {
    await mount(true, plantsMock(async () => [offline]));
    expect(await screen.findByTestId('latest-p-orchid-d-1')).toBeTruthy();
    expect(screen.getAllByText(t('dashboard.latest.none'))).toHaveLength(1);
    expect(screen.queryByText(t('dashboard.latest.soil', { value: 'no data' }))).toBeNull();
    expect(screen.queryByText(t('dashboard.latest.temp', { value: 'no data' }))).toBeNull();
    expect(screen.queryByText(t('dashboard.latest.battery', { value: 'no data' }))).toBeNull();
    expect(screen.getAllByText(/^(no data|Forecast: no data)$/)).toHaveLength(2); // the badge chip and the forecast line only
  });

  test('a plant without a sensor shows the no-sensor line and no forecast badge', async () => {
    await mount(true, plantsMock(async () => [noSensor]));
    expect(await screen.findByText(t('dashboard.latest.noSensor'))).toBeTruthy();
    expect(screen.queryByText('Dry soon')).toBeNull();
    expect(screen.queryByText('OK')).toBeNull();
  });

  test('no plants: says so in the latest section', async () => {
    await mount(true, plantsMock(async () => []));
    expect(await screen.findByText(t('dashboard.latest.noPlants'))).toBeTruthy();
  });

  test('the badge carries its words for screen readers (never colour alone)', async () => {
    await mount(true, plantsMock(async () => [cactus]));
    expect(await screen.findByLabelText(t('dashboard.latest.badgeLabel', { badge: 'Dry soon' }))).toBeTruthy();
  });
});

describe('premium latest readings: one reading per sensor (A-196, ADR-019a Accepted)', () => {
  test('each sensor row shows its own reading; the sensor id from the cloud labels it', async () => {
    const s1 = plant({ id: 'p-basil', name: 'Basil', deviceId: 'd-1', sensorId: 'sen-a', forecastH: 30, latest: { ts: '2026-12-05T10:00:00Z', moisturePct: 38.2, tempC: 21.4, rhPct: 48, lux: 1240, vbatMv: 3820 } });
    const s2 = plant({ id: 'p-basil', name: 'Basil', deviceId: 'd-2', sensorId: 'sen-b', forecastH: 6, latest: { ts: '2026-12-05T10:00:00Z', moisturePct: 12, tempC: 19, rhPct: null, lux: null, vbatMv: 3500 } });
    await mount(true, plantsMock(async () => [s1, s2]));
    expect(await screen.findByTestId('latest-p-basil-sen-a')).toBeTruthy();
    expect(screen.getByTestId('latest-p-basil-sen-b')).toBeTruthy();
    expect(screen.getByText(t('dashboard.latest.sensor', { number: 1 }))).toBeTruthy();
    expect(screen.getByText(t('dashboard.latest.sensor', { number: 2 }))).toBeTruthy();
    expect(screen.queryByText(/sen-a|sen-b/)).toBeNull();
    expect(screen.getByText(t('dashboard.latest.soil', { value: '38.2 %' }))).toBeTruthy();
    expect(screen.getByText(t('dashboard.latest.soil', { value: '12.0 %' }))).toBeTruthy();
    expect(screen.getByText(t('dashboard.latest.rh', { value: 'no data' }))).toBeTruthy();
  });

  test('without a cloud sensor id, the row is keyed by the device and labelled "Sensor 1", never by the raw device id', async () => {
    await mount(true, plantsMock(async () => [basil]));
    expect(await screen.findByTestId('latest-p-basil-d-1')).toBeTruthy();
    expect(screen.getByText(t('dashboard.latest.sensor', { number: 1 }))).toBeTruthy();
    expect(screen.queryByText(/d-1|NW-d1/)).toBeNull();
  });

  test('a v2 sensor (sensor_id sent) and a v1 device (none) in one list keep their own rows; the v1 row keeps its device key', async () => {
    const v2 = plant({ id: 'p-basil', name: 'Basil', deviceId: 'd-1', sensorId: 'sen-a' });
    const v1 = plant({ id: 'p-fern', name: 'Fern', deviceId: 'd-9', sensorId: null, forecastH: 72 });
    await mount(true, plantsMock(async () => [v2, v1]));
    expect(await screen.findByTestId('latest-p-basil-sen-a')).toBeTruthy();
    expect(screen.getByTestId('latest-p-fern-d-9')).toBeTruthy();
    expect(screen.getAllByText(t('dashboard.latest.sensor', { number: 1 }))).toHaveLength(2); // numbered within each plant
    expect(screen.queryByText(/sen-a|d-9|NW-d9/)).toBeNull();
  });

  test('the row maps sensor_id from plant_status when sent, and stays absent (not 0, not a crash) when not', () => {
    const base = { plant_id: 'p1', name: 'Basil', location_type: 'house', area: null, soil_type: 'potting', device_id: 'd1', device_name: null, last_seen_at: null, open_alerts: [], dry_threshold_pct: 25, wet_threshold_pct: 85, forecast_h: 6, reading_ts: null };
    expect(toSummary({ ...base, [SENSOR_ID_FIELD]: 'sen-a' }).sensorId).toBe('sen-a');
    expect(toSummary(base).sensorId).toBeNull();
    expect(toSummary({ ...base, [SENSOR_ID_FIELD]: 7 }).sensorId).toBeNull();
  });
});

describe('premium latest readings: states and retry', () => {
  test('loading line first, then the list', async () => {
    let answer!: (v: PlantSummary[]) => void;
    await mount(true, plantsMock(() => new Promise<PlantSummary[]>((r) => { answer = r; })));
    expect(await screen.findByText(t('dashboard.latest.loading'))).toBeTruthy();
    await act(async () => { answer([basil]); });
    expect(await screen.findByTestId('latest-p-basil-d-1')).toBeTruthy();
    expect(screen.queryByText(t('dashboard.latest.loading'))).toBeNull();
  });

  test('read fails: error notice, no values, Try again reads again and then shows the list', async () => {
    let fail = true;
    const plants = plantsMock(async () => { if (fail) throw new PlantsError('network'); return [basil]; });
    await mount(true, plants);
    expect(await screen.findByText(t('dashboard.latest.error'))).toBeTruthy();
    expect(screen.queryByTestId('latest-p-basil-d-1')).toBeNull();
    fail = false;
    await act(async () => { fireEvent.press(screen.getByRole('button', { name: t('common.tryAgain') })); });
    expect(await screen.findByTestId('latest-p-basil-d-1')).toBeTruthy();
    expect(screen.queryByText(t('dashboard.latest.error'))).toBeNull();
    expect(plants.listPlants).toHaveBeenCalledTimes(2);
  });
});
