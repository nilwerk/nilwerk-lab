// S20 Plant list. Requirements: FR-A06 (list with status chips), FR-A02 (no cap on plants/devices), NFR-06 (own rows only under RLS).
// "+ Add" / "Add your first sensor" (S10, FR-A03) is 4.A3 and not wired here.
// Alerts are reached from the footer tab (4.A5, FR-A07). Pull down at the top of the list to refresh (owner feedback 28 Nov).
import React, { useCallback, useEffect, useState } from 'react';
import { Pressable, View } from 'react-native';
import { Body, Button, Notice, Screen } from '../ui/primitives';
import { StatusChip } from '../ui/StatusChip';
import { Card, Caption, EmptyState } from '../ui/kit';
import { Row, Column, Type } from '../ui/kit';
import { t } from '../i18n';
import { usePlants } from '../plants/PlantsContext';
import { countOpenAlertPlants, plantChips } from '../plants/status';
import { PlantsError, type PlantSummary } from '../plants/types';

export const loadErrorKey = (e: unknown) => (e instanceof PlantsError && e.code === 'not_configured' ? 'plants.error.notConnected' : 'plants.error.load');

export function PlantsScreen({ onOpen, onCount }: { onOpen: (plantId: string) => void; onCount?: (n: number) => void }) {
  const svc = usePlants();
  const [plants, setPlants] = useState<PlantSummary[] | null>(null);
  const [error, setError] = useState<string | null>(null);
  const [refreshing, setRefreshing] = useState(false);

  const load = useCallback(async () => {
    setError(null);
    try { const ps = await svc.listPlants(); setPlants(ps); onCount?.(countOpenAlertPlants(ps)); } catch (e) { setError(t(loadErrorKey(e))); }
  }, [svc, onCount]);
  useEffect(() => { load(); }, [load]);
  const onRefresh = useCallback(async () => {
    setRefreshing(true);
    try { await load(); } finally { setRefreshing(false); }
  }, [load]);

  return (
    <Screen title={t('plants.title')} refresh={{ refreshing, onRefresh }}>
      {error ? <Notice kind="error" text={error} /> : null}
      {error ? <Button label={t('common.tryAgain')} variant="secondary" onPress={load} /> : null}
      {plants === null && !error ? <Body muted>{t('common.loading')}</Body> : null}
      {plants && plants.length === 0 ? <EmptyState title={t('plants.empty.title')} body={t('plants.empty.body')} /> : null}
      <Column>{plants?.map((p) => <PlantRow key={p.id} plant={p} onOpen={() => onOpen(p.id)} />)}</Column>
    </Screen>
  );
}

function PlantRow({ plant, onOpen }: { plant: PlantSummary; onOpen: () => void }) {
  const chips = plantChips(plant);
  const m = plant.latest?.moisturePct;
  const value = m === null || m === undefined ? t('plants.noValue') : t('plants.soilValue', { value: Math.round(m) });
  const statusText = chips.map((c) => t(c === 'noSensor' ? 'status.noSensor' : `status.${c}`)).join(', ');
  const label = plant.area
    ? t('plants.row.a11y', { name: plant.name, area: plant.area, status: statusText, value })
    : t('plants.row.a11yNoArea', { name: plant.name, status: statusText, value });
  return (
    <Pressable accessibilityRole="button" accessibilityLabel={label} onPress={onOpen}>
      <Card>
        <Row between align="flex-start" gap="md">
          {/* the name wraps to two lines and then ends with an ellipsis, so a long name never pushes the chips out of the card */}
          <View style={{ flex: 1, minWidth: 0 }}>
            <Column gap="xs">
              <Type variant="h3" lines={2}>{plant.name}</Type>
              <Caption>{plant.area ?? t('plants.noArea')}</Caption>
            </Column>
          </View>
          <Row gap="sm" wrap>
            <Type variant="bodyStrong">{value}</Type>
            {chips.map((c) => <StatusChip key={c} kind={c} />)}
          </Row>
        </Row>
      </Card>
    </Pressable>
  );
}
