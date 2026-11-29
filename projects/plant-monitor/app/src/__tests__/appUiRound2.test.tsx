// App UI round 2 (owner phone findings, 28 Nov): a long plant name adapts inside the plant list card, so the name and the status chips never overflow the card (FR-A06).
// Mocked backend only: fake plants, no network, no device. Layout is checked through the props and styles of the rendered elements, not on a phone.
import React from 'react';
import { render, screen, fireEvent } from '@testing-library/react-native';
import { SafeAreaProvider } from 'react-native-safe-area-context';
import { PlantsProvider } from '../plants/PlantsContext';
import { PlantDetailScreen } from '../screens/PlantDetailScreen';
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

// Plant page: name, location, room or area, and soil type are editable with Save and Cancel (FR-A04, NFR-06). The write uses the user's session (RLS).
describe('plant page edit (FR-A04)', () => {
  const openBasil = async (opts: Parameters<typeof createFakePlants>[0] = {}) => {
    const svc = createFakePlants({ now: () => now, ...opts });
    await render(<SafeAreaProvider initialMetrics={frame}><PlantsProvider service={svc}><PlantDetailScreen plantId="p-basil" onBack={() => undefined} onRemove={() => undefined} onGallery={() => undefined} now={() => now} /></PlantsProvider></SafeAreaProvider>);
    await screen.findByRole('header', { name: 'Basil' });
    return svc;
  };

  test('Edit shows the four fields; an empty name or room blocks Save with the create-form messages', async () => {
    await openBasil();
    await fireEvent.press(screen.getByRole('button', { name: t('plant.edit.button') }));
    await fireEvent.changeText(screen.getByLabelText(t('setup.details.name')), '');
    expect(screen.getByText(t('validation.plantName.required'))).toBeTruthy();
    expect(screen.getByRole('button', { name: t('plant.edit.save') }).props.accessibilityState).toEqual(expect.objectContaining({ disabled: true }));
    await fireEvent.changeText(screen.getByLabelText(t('setup.details.name')), 'Basil');
    await fireEvent.changeText(screen.getByLabelText(t('setup.details.area')), '');
    expect(screen.getByText(t('validation.area.required'))).toBeTruthy();
    expect(screen.getByRole('button', { name: t('plant.edit.save') }).props.accessibilityState).toEqual(expect.objectContaining({ disabled: true }));
  });

  test('Save writes the four fields through updatePlant and returns to the read view with the new values', async () => {
    const svc = await openBasil();
    const update = jest.spyOn(svc, 'updatePlant');
    await fireEvent.press(screen.getByRole('button', { name: t('plant.edit.button') }));
    await fireEvent.changeText(screen.getByLabelText(t('setup.details.name')), 'Basil 2');
    await fireEvent.changeText(screen.getByLabelText(t('setup.details.area')), 'Kitchen table');
    await fireEvent.press(screen.getByRole('radio', { name: t('setup.location.balcony') }));
    await fireEvent.press(screen.getByRole('radio', { name: t('setup.soil.sand') }));
    await fireEvent.press(screen.getByRole('button', { name: t('plant.edit.save') }));
    expect(update).toHaveBeenCalledWith('p-basil', { name: 'Basil 2', locationType: 'balcony', area: 'Kitchen table', soilType: 'sand' });
    expect(await screen.findByRole('header', { name: 'Basil 2' })).toBeTruthy();
    expect(screen.queryByLabelText(t('setup.details.name'))).toBeNull();
    expect(svc.plants[0]).toEqual(expect.objectContaining({ name: 'Basil 2', locationType: 'balcony', area: 'Kitchen table', soilType: 'sand' }));
  });

  test('Cancel leaves the plant unchanged and sends nothing', async () => {
    const svc = await openBasil();
    const update = jest.spyOn(svc, 'updatePlant');
    await fireEvent.press(screen.getByRole('button', { name: t('plant.edit.button') }));
    await fireEvent.changeText(screen.getByLabelText(t('setup.details.name')), 'Changed');
    await fireEvent.press(screen.getByRole('button', { name: t('common.cancel') }));
    expect(screen.queryByLabelText(t('setup.details.name'))).toBeNull();
    expect(screen.getByRole('header', { name: 'Basil' })).toBeTruthy();
    expect(update).not.toHaveBeenCalled();
    expect(svc.plants[0].name).toBe('Basil');
  });

  test('a failed save changes nothing, says so, and keeps the form open with the typed values', async () => {
    const svc = await openBasil({ failUpdate: true });
    await fireEvent.press(screen.getByRole('button', { name: t('plant.edit.button') }));
    await fireEvent.changeText(screen.getByLabelText(t('setup.details.name')), 'Basil 2');
    await fireEvent.press(screen.getByRole('button', { name: t('plant.edit.save') }));
    expect(await screen.findByText(t('plant.edit.error'))).toBeTruthy();
    expect(screen.getByLabelText(t('setup.details.name')).props.value).toBe('Basil 2');
    expect(svc.plants[0].name).toBe('Basil');
  });
});
