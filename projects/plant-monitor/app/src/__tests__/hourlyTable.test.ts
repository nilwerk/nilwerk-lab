// Hourly table labels and gap reason (4.A11, owner finding 29 Nov on A-166).
// Requirements: FR-A06 (7-day hourly table; a missing hour is a gap, not zero), FR-D02 (one report per hour, 24 rows a day).
// Local-time expectations are built with the local Date constructor, so the test passes in any time zone.
import { fmtHour } from '../plants/format';
import { hourlyCells } from '../ui/HourlyTable';
import type { HourlyPoint } from '../plants/types';

const localIso = (y: number, mo: number, d: number, h: number) => new Date(y, mo, d, h, 0).toISOString();

describe('hourly table labels (A-166)', () => {
  test('fmtHour shows the full local date and the hour, not a cut-off mm-dd label', () => {
    expect(fmtHour(localIso(2026, 10, 29, 9))).toBe('29 Nov 2026 09:00');
    expect(fmtHour(localIso(2026, 10, 29, 0))).toBe('29 Nov 2026 00:00');
  });
});

describe('hourly table cells (A-166, 4.A12)', () => {
  const full: HourlyPoint = { hour: localIso(2026, 10, 29, 0), n: 4, moistureAvg: 75.075, moistureMin: 70, moistureMax: 80, tempAvg: 22.0325, rhAvg: 61.4, luxAvg: 101.65, vbatMinMv: null };

  test('a row with data shows its values, and a dash only for a missing battery reading', () => {
    expect(hourlyCells(full)).toEqual(['29 Nov 2026 00:00', '75', '22.0', '61', '102', '—']);
  });

  test('battery volts are shown from vbat_min_mv (mV to V, two decimals)', () => {
    expect(hourlyCells({ ...full, vbatMinMv: 3612 })[5]).toBe('3.61');
  });
});
