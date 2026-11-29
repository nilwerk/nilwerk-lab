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

describe('hourly table cells (A-166)', () => {
  const gap: HourlyPoint = { hour: localIso(2026, 10, 28, 3), n: null, moistureAvg: null, moistureMin: null, moistureMax: null, tempAvg: null, rhAvg: null, luxAvg: null, vbatMinMv: null };
  const full: HourlyPoint = { hour: localIso(2026, 10, 29, 0), n: 4, moistureAvg: 75.075, moistureMin: 70, moistureMax: 80, tempAvg: 22.0325, rhAvg: 61.4, luxAvg: 101.65, vbatMinMv: null };

  test('a gap row says "no data" in the Soil cell and dashes elsewhere, never a bare dash row', () => {
    const cells = hourlyCells(gap);
    expect(cells).toEqual(['28 Nov 2026 03:00', 'no data', '—', '—', '—', '—']);
  });

  test('a row with data shows its values, and a dash only for the missing battery reading', () => {
    const cells = hourlyCells(full);
    expect(cells).toEqual(['29 Nov 2026 00:00', '75', '22.0', '61', '102', '—']);
  });
});
