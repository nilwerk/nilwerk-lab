// Premium view: latest cloud reading and forecast badge per plant (task 7.8). Requirements: FR-E01 (forecast badge: dry soon / OK, from devices.forecast_h),
// FR-P01 (premium view), FR-P04 (rendered only inside the premium branch of PremiumDashboardScreen, so free accounts never call listPlants), NFR-06 (own rows, RLS).
// Null is shown as "no data", never as 0. Values come only from plant_status via PlantsService.listPlants (the cloud copy); nothing is estimated here.
import React, { useCallback, useEffect, useState } from 'react';
import { Text, View, useColorScheme } from 'react-native';
import { statusStyle } from '../../theme';
import { Body, Button, Notice } from './primitives';
import { Caption, Card, ListItem, SectionTitle, Stack } from './kit';
import { useTheme } from './useTheme';
import { t } from '../i18n';
import { usePlants } from '../plants/PlantsContext';
import type { PlantSummary } from '../plants/types';
import { forecastBadge, FORECAST_CAP_HOURS, type ForecastBadge } from '../plants/forecast';
import { fmtHour } from '../plants/format';
import { fmtPct, fmtVolt } from '../analytics/analyticsModel';

const GLYPH: Record<ForecastBadge, string> = { dry_soon: '▲', ok: '●', no_data: '○' };
const BADGE_KEY: Record<ForecastBadge, string> = { dry_soon: 'dashboard.latest.badge.drySoon', ok: 'dashboard.latest.badge.ok', no_data: 'dashboard.latest.noData' };

const orNoData = (v: number | null, fmt: (n: number) => string): string => (v === null ? t('dashboard.latest.noData') : fmt(v));

/** One reading row per sensor: the cloud's sensor id when sent, else the device id (today one device per plant). */
const sensorKey = (p: PlantSummary): string => p.sensorId ?? p.deviceId ?? 'none';

/** Forecast text under the badge. The device caps the forecast at 72 h (more than 3 days). */
function forecastText(h: number | null | undefined): string {
  if (typeof h !== 'number' || !Number.isFinite(h)) return t('dashboard.latest.noData');
  if (h >= FORECAST_CAP_HOURS) return t('dashboard.latest.forecast.days');
  return t('dashboard.latest.forecast.hours', { hours: Math.round(h) });
}

function ForecastBadgeChip({ badge }: { badge: ForecastBadge }) {
  const th = useTheme();
  const scheme = useColorScheme();
  // dry soon uses the dry colours; OK the OK colours; no data a neutral surface. Shape and words carry the meaning too (never colour alone).
  const st = badge === 'no_data' ? null : statusStyle(badge === 'dry_soon' ? 'dry' : 'ok', scheme);
  return (
    <View accessible accessibilityLabel={t('dashboard.latest.badgeLabel', { badge: t(BADGE_KEY[badge]) })}
      style={{ flexDirection: 'row', alignItems: 'center', gap: th.spacing.xs, alignSelf: 'flex-start', paddingHorizontal: th.spacing.sm, paddingVertical: th.spacing.xs, borderRadius: th.radius.pill, backgroundColor: st ? st.background : th.color.bg }}>
      <Text accessibilityElementsHidden importantForAccessibility="no" style={{ color: st ? st.color : th.color.muted, ...th.type.caption }}>{GLYPH[badge]}</Text>
      <Text style={{ color: st ? st.color : th.color.muted, ...th.type.caption, fontFamily: th.fontFamily.bodyStrong }}>{t(BADGE_KEY[badge])}</Text>
    </View>
  );
}

/** Friendly sensor label: "Sensor 1", "Sensor 2" by position within the plant. Never the raw sensor or device id. */
function LatestPlant({ p, n }: { p: PlantSummary; n: number }) {
  const badge = forecastBadge(p.forecastH);
  if (!p.deviceId) {
    return (
      <ListItem testID={`latest-${p.id}-none`}>
        <SectionTitle>{p.name}</SectionTitle>
        <Body muted>{t('dashboard.latest.noSensor')}</Body>
      </ListItem>
    );
  }
  const l = p.latest;
  return (
    <ListItem testID={`latest-${p.id}-${sensorKey(p)}`}>
      <SectionTitle>{p.name}</SectionTitle>
      <Caption>{t('dashboard.latest.sensor', { number: n })}</Caption>
      <ForecastBadgeChip badge={badge} />
      <Body>{t('dashboard.latest.forecast', { text: forecastText(p.forecastH) })}</Body>
      {l ? (
        <>
          <Caption>{t('dashboard.latest.at', { time: fmtHour(l.ts) })}</Caption>
          <Body>{t('dashboard.latest.soil', { value: l.moisturePct !== null ? `${fmtPct(l.moisturePct)} %` : t('dashboard.latest.noData') })}</Body>
          <Body>{t('dashboard.latest.temp', { value: orNoData(l.tempC, (v) => `${v.toFixed(1)} °C`) })}</Body>
          <Body>{t('dashboard.latest.rh', { value: orNoData(l.rhPct, (v) => `${Math.round(v)} %`) })}</Body>
          <Body>{t('dashboard.latest.lux', { value: orNoData(l.lux, (v) => `${Math.round(v)} lx`) })}</Body>
          <Body>{t('dashboard.latest.battery', { value: orNoData(l.vbatMv, (v) => `${fmtVolt(v)} V`) })}</Body>
        </>
      ) : (
        <Caption>{t('dashboard.latest.none')}</Caption>
      )}
    </ListItem>
  );
}

type LatestState = { status: 'loading' } | { status: 'error' } | { status: 'ready'; plants: PlantSummary[] };

/** Premium only: mounted by PremiumDashboardScreen after the plan check says premium. One cloud read (listPlants); no other request. */
export function LatestReadingsSection() {
  const plants = usePlants();
  const [state, setState] = useState<LatestState>({ status: 'loading' });
  const load = useCallback(async () => {
    setState({ status: 'loading' });
    try {
      setState({ status: 'ready', plants: await plants.listPlants() });
    } catch {
      setState({ status: 'error' });
    }
  }, [plants]);
  useEffect(() => { load(); }, [load]);

  return (
    <Card testID="latest-readings">
      <SectionTitle>{t('dashboard.latest.title')}</SectionTitle>
      <Body muted>{t('dashboard.latest.intro')}</Body>
      {state.status === 'loading' ? <Body muted>{t('dashboard.latest.loading')}</Body> : null}
      {state.status === 'error' ? (
        <Stack>
          <Notice kind="error" text={t('dashboard.latest.error')} />
          <Button label={t('common.tryAgain')} variant="secondary" onPress={load} />
        </Stack>
      ) : null}
      {state.status === 'ready' && state.plants.length === 0 ? <Body muted>{t('dashboard.latest.noPlants')}</Body> : null}
      {state.status === 'ready' ? state.plants.map((p, i) => (
        <LatestPlant key={`${p.id}-${sensorKey(p)}`} p={p} n={state.plants.slice(0, i).filter((q) => q.id === p.id).length + 1} />
      )) : null}
    </Card>
  );
}
