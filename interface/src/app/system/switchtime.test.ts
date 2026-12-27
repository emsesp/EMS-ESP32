import { describe, expect, it } from 'vitest';

import { DeviceValueUOM } from '../main/types';
import type { SysItem } from './model';
import {
  type SwitchPoint,
  addPeriod,
  canAddPeriod,
  canStopAutoTemp,
  formatTime,
  removePeriod,
  slotsAscend,
  slotsOf,
  writeOrder
} from './switchtime';

const day = (...minutes: number[]): SwitchPoint[] =>
  minutes.map((m, no) => ({
    no,
    minutes: m,
    time: formatTime(m),
    mode: no % 2 ? 'eco' : 'comfort'
  }));

describe('fixed heating/setback pattern (CR50)', () => {
  it('removes a whole period and closes the gap', () => {
    expect(removePeriod(day(360, 480, 1020, 1320), 1)).toEqual(day(1020, 1320));
    expect(removePeriod(day(360, 480, 1020, 1320), 2)).toEqual(day(360, 480));
  });

  it('adds a period in the next free slots, three at most', () => {
    expect(addPeriod([])).toEqual(day(360, 1320));
    const two = addPeriod(day(360, 480));
    expect(two.map((p) => p.no)).toEqual([0, 1, 2, 3]);
    expect(slotsAscend(slotsOf(two))).toBe(true);
    expect(canAddPeriod(two)).toBe(true);
    expect(canAddPeriod(day(60, 120, 180, 240, 300, 360))).toBe(false);
  });

  it('keeps the times going up after every single write', () => {
    const days = [
      [],
      [270, 1080],
      [1095, 1200],
      [60, 120, 180, 240],
      [300, 420, 900, 1000, 1100, 1200],
      [30, 500, 950, 1050, 1300, 1400]
    ].map((m) => slotsOf(day(...m)));
    for (const prev of days) {
      for (const next of days) {
        const now = [...prev];
        for (const slot of writeOrder([0, 1, 2, 3, 4, 5], prev, next)) {
          now[slot] = next[slot];
          expect(slotsAscend(now)).toBe(true);
        }
        expect(now).toEqual(next);
      }
    }
  });
});

describe('temporary temperature of an RC300', () => {
  it('knows the minimum -1 °C, also in °F', () => {
    const { DEGREES, FAHRENHEIT } = DeviceValueUOM;
    const item = (m: number | undefined, u: number) =>
      ({ dv: { m, u } }) as unknown as SysItem;
    expect(canStopAutoTemp(item(-1, DEGREES))).toBe(true);
    expect(canStopAutoTemp(item(30, FAHRENHEIT))).toBe(true);
    expect(canStopAutoTemp(item(0, DEGREES))).toBe(false);
    expect(canStopAutoTemp(item(32, FAHRENHEIT))).toBe(false);
    expect(canStopAutoTemp(item(undefined, FAHRENHEIT))).toBe(false);
    expect(canStopAutoTemp(undefined)).toBe(false);
  });
});
