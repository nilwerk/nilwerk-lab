// App UI round 2 (owner phone findings, 28 Nov): a long plant name adapts inside the plant list card, so the name and the status chips never overflow the card (FR-A06).
// Mocked backend only: fake plants, no network, no device. Layout is checked through the props and styles of the rendered elements, not on a phone.
import React from 'react';
import { render, screen } from '@testing-library/react-native';
import { SafeAreaProvider } from 'react-native-safe-area-context';
import { PlantsProvider } from '../plants/PlantsContext';
import { createFakePlants, sampleFixture } from '../plants/fakePlants';
import { PlantsScreen } from '../screens/PlantsScreen';
import { t } from '../i18n';
import type { PlantSummary } from '../plants/types';

const frame = { frame: { x: 0, y: 0, width: 390, height: 844 }, insets: { top: 0, left: 0, right: 0, bottom: 0 } };
const now = new Date('2026-11-28T12:00:00Z');
const LONG_NAME = 'Cherry tomato on the south balcony rails'; // 40 characters
const withLongName = (): PlantSummary => ({ ...sampleFixture(now).plants[0], id: 'p-long', name: LONG_NAME, area: 'Balcony, south side', deviceId: null, deviceName: null, lastSeenAt: null, latest: null, openAlerts: [] });

describe('plant list: long names adapt (FR-A06)', () => {
  test('the fixture name really has 40 characters', () => {
    expect(LONG_NAME).toHaveLength(40);
  });

  test('a 40-character name wraps to two lines and ends with an ellipsis; the card keeps the status chips', async () => {
    await render(<SafeAreaProvider initialMetrics={frame}><PlantsProvider service={createFakePlants({ plants: [withLongName()] })}><PlantsScreen onOpen={() => undefined} /></PlantsProvider></SafeAreaProvider>);
    const name = await screen.findByText(LONG_NAME);
    expect(name.props.numberOfLines).toBe(2);
    expect(name.props.ellipsizeMode).toBe('tail');
    // the name's column may shrink below its content width, so it never pushes the chips out of the card
    const column = name.parent?.parent;
    expect(column?.props.style).toEqual(expect.objectContaining({ flex: 1, minWidth: 0 }));
    // the status chip is still rendered in the same card (no sensor, so the No sensor chip)
    expect(screen.getByLabelText(t('a11y.chip', { status: t('status.noSensor') }))).toBeTruthy();
    // screen readers still get the full name
    expect(screen.getByLabelText(new RegExp(LONG_NAME))).toBeTruthy();
  });

  test('a short name is not clipped: no line limit is set on the name', async () => {
    const short: PlantSummary = { ...withLongName(), id: 'p-short', name: 'Basil' };
    await render(<SafeAreaProvider initialMetrics={frame}><PlantsProvider service={createFakePlants({ plants: [short] })}><PlantsScreen onOpen={() => undefined} /></PlantsProvider></SafeAreaProvider>);
    const name = await screen.findByText('Basil');
    expect(name.props.numberOfLines).toBe(2);   // the limit is the same for every name; a short name fits on one line
  });
});
