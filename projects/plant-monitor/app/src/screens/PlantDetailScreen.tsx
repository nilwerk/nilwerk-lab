// S21 Plant detail. Requirements: FR-A06 (latest values = last report, 7-day hourly chart and hourly table), FR-A04 (location type, room, soil type shown), FR-A05 (entry to the photo gallery), FR-A08 (entry to remove, A-022), FR-A07 (dry/wet thresholds drawn on the chart), NFR-06.
// FR-P02 (care tips entry: the tips screen reads the stored tips of this plant), FR-P04 (the entry is shown to every account; the tips screen itself shows the upgrade notice to free accounts and reads nothing), NFR-06 (the tips screen reads own rows only, under RLS).
import React, { useCallback, useEffect, useState } from 'react';
import { View } from 'react-native';
import { Body, Button, Choice, Field, Notice, Screen } from '../ui/primitives';
import { StatusChip } from '../ui/StatusChip';
import { MoistureChart } from '../ui/MoistureChart';
import { HourlyTable } from '../ui/HourlyTable';
import { PlantMeta } from '../ui/PlantMeta';
import { Card, Caption, SectionTitle } from '../ui/kit';
import { Row, Type } from '../ui/kit';
import { t } from '../i18n';
import { usePlants } from '../plants/PlantsContext';
import { ageParts, plantChips } from '../plants/status';
import { PlantsError, type PlantDetail, type PlantEdit, type PlantSummary } from '../plants/types';
import { LOCATION_TYPES, SOIL_TYPES, type LocationType, type SoilType } from '../provisioning/types';
import { validateArea, validatePlantName } from '../validation';
import { useTheme } from '../ui/useTheme';

const fmt = (v: number | null | undefined, digits: number) => (v === null || v === undefined ? null : v.toFixed(digits));

/** Edit the four plant fields (FR-A04). The same rules as the create form: name and room or area are required; location and soil come from the lists. */
function PlantEditForm({ initial, onSave, onCancel, saving, saveError }: { initial: PlantEdit; onSave: (f: PlantEdit) => void; onCancel: () => void; saving: boolean; saveError: string | null }) {
  const th = useTheme();
  const [d, setD] = useState<PlantEdit>(initial);
  const nameErr = validatePlantName(d.name);
  const areaErr = validateArea(d.area);
  const invalid = !!nameErr || !!areaErr;
  const msg = (e: { key: string; params?: Record<string, string | number> } | null) => (e ? t(e.key, e.params) : null);
  return (
    <Card>
      <Field label={t('setup.details.name')} value={d.name} onChangeText={(v) => setD((p) => ({ ...p, name: v }))} error={msg(nameErr)} />
      <Caption>{t('setup.details.location')}</Caption>
      <Row gap="sm" wrap>
        {LOCATION_TYPES.map((l: LocationType) => <Choice key={l} label={t(`setup.location.${l}`)} selected={d.locationType === l} onPress={() => setD((p) => ({ ...p, locationType: l }))} />)}
      </Row>
      <Field label={t('setup.details.area')} value={d.area} onChangeText={(v) => setD((p) => ({ ...p, area: v }))} error={msg(areaErr)} />
      <Caption>{t('setup.details.soil')}</Caption>
      <Row gap="sm" wrap>
        {SOIL_TYPES.map((s: SoilType) => <Choice key={s} label={t(`setup.soil.${s}`)} selected={d.soilType === s} onPress={() => setD((p) => ({ ...p, soilType: s }))} />)}
      </Row>
      {saveError ? <Notice kind="error" text={saveError} /> : null}
      <Row gap="sm" wrap>
        <Button label={t('plant.edit.save')} onPress={() => onSave(d)} busy={saving} disabled={invalid || saving} />
        <Button label={t('common.cancel')} variant="secondary" onPress={onCancel} disabled={saving} />
      </Row>
      <Body muted>{t('plant.edit.hint')}</Body>
      <View style={{ height: th.spacing.xs }} />
    </Card>
  );
}

export function PlantDetailScreen({ plantId, onBack, onRemove, onGallery, onTips, now = () => new Date() }: { plantId: string; onBack: () => void; onRemove: (d: PlantDetail) => void; onGallery: (p: PlantSummary) => void; onTips?: (p: PlantSummary) => void; now?: () => Date }) {
  const svc = usePlants();
  const [detail, setDetail] = useState<PlantDetail | null>(null);
  const [error, setError] = useState<string | null>(null);
  const [editing, setEditing] = useState(false);
  const [saving, setSaving] = useState(false);
  const [saveError, setSaveError] = useState<string | null>(null);

  const load = useCallback(async () => {
    setError(null);
    try { setDetail(await svc.getPlantDetail(plantId)); }
    catch (e) { setError(t(e instanceof PlantsError && e.code === 'not_found' ? 'plant.error.notFound' : 'plant.error.load')); }
  }, [svc, plantId]);
  useEffect(() => { load(); }, [load]);

  // Edit: nothing is written until Save; a failed save changes nothing and keeps the form open with the typed values.
  const save = async (f: PlantEdit) => {
    setSaving(true); setSaveError(null);
    try {
      await svc.updatePlant(plantId, f);
      setEditing(false);
      await load();
    } catch (e) {
      setSaveError(t(e instanceof PlantsError && e.code === 'not_found' ? 'plant.error.notFound' : 'plant.edit.error'));
    } finally {
      setSaving(false);
    }
  };

  const p = detail?.plant;
  const l = p?.latest;
  const age = ageParts(l?.ts ?? p?.lastSeenAt ?? null, now());
  const cell = (labelKey: string, valueKey: string, v: string | null) => (
    <Card key={labelKey}>
      <Caption>{t(labelKey)}</Caption>
      <Type variant="h2">{v === null ? t('plant.latest.none') : t(valueKey, { value: v })}</Type>
    </Card>
  );

  return (
    <Screen title={p?.name ?? t('plants.title')} onBack={onBack}>
      {error ? <Notice kind="error" text={error} /> : null}
      {error ? <Button label={t('common.tryAgain')} variant="secondary" onPress={load} /> : null}
      {!detail && !error ? <Body muted>{t('common.loading')}</Body> : null}
      {p ? (
        <>
          {editing ? (
            <PlantEditForm initial={{ name: p.name, locationType: p.locationType, area: p.area ?? '', soilType: p.soilType }} onSave={save}
              onCancel={() => { setEditing(false); setSaveError(null); }} saving={saving} saveError={saveError} />
          ) : (
            <>
              <PlantMeta plant={p} />
              <Button label={t('plant.edit.button')} variant="secondary" onPress={() => { setEditing(true); setSaveError(null); }} />
            </>
          )}
          <Caption>{t(age.key, age.n === undefined ? undefined : { n: age.n })}</Caption>
          {/* hero reading: the soil value with its status word beside it; the other readings follow in the grid */}
          <Row between wrap>
            <Type variant="number">{fmt(l?.moisturePct, 0) === null ? t('plant.latest.none') : t('plant.latest.soilValue', { value: fmt(l?.moisturePct, 0) ?? '' })}</Type>
            <Row gap="xs" wrap testID="plant-chips">{plantChips(p).map((c) => <StatusChip key={c} kind={c} />)}</Row>
          </Row>
          <Caption>{t('plant.reading.soilLabel')}</Caption>
          <SectionTitle>{t('plant.latest.title')}</SectionTitle>
          <Row wrap>
            {cell('plant.latest.temp', 'plant.latest.tempValue', fmt(l?.tempC, 1))}
            {cell('plant.latest.humidity', 'plant.latest.humidityValue', fmt(l?.rhPct, 0))}
            {cell('plant.latest.light', 'plant.latest.lightValue', fmt(l?.lux, 0))}
            {cell('plant.latest.battery', 'plant.latest.batteryValue', l?.vbatMv == null ? null : (l.vbatMv / 1000).toFixed(2))}
          </Row>
          <MoistureChart points={detail.hourly} dry={p.dryThresholdPct} wet={p.wetThresholdPct} />
          <HourlyTable points={detail.hourly} />
          <Button label={t('plant.photos.button')} variant="primary" onPress={() => onGallery(p)} />
          {onTips ? <Button label={t('plant.tips.button')} variant="secondary" onPress={() => onTips(p)} /> : null}
          <Button label={t('plant.remove.button')} variant="danger" onPress={() => onRemove(detail)} />
        </>
      ) : null}
    </Screen>
  );
}
