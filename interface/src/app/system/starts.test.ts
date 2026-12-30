import type { EnergyHistory, EnergyHistoryPoint } from 'api/app';

import { describe, expect, it } from 'vitest';

import { spanDays, toBars } from './starts';

const history = (
  points: EnergyHistoryPoint[],
  period = 'day',
  counters = ['comp_starts', 'comp_min']
): EnergyHistory => ({
  counters,
  present: counters,
  period,
  unit: 'kWh',
  points
});

const bars = (h: EnergyHistory, period: 'day' | 'month' = 'day') =>
  toBars(h, 'compressor', 10, period, 'en', 'Today');

describe('spanDays', () => {
  it('counts the days since the previous sample', () => {
    expect(spanDays({ d: 20261212, p: 20261210, v: [] }, 'day')).toBe(2);
    expect(spanDays({ d: 20261214, p: 20261130, v: [] }, 'month')).toBe(14);
  });

  it('falls back to one day, or the day of the month for a month', () => {
    expect(spanDays({ d: 20261212, v: [] }, 'day')).toBe(1);
    expect(spanDays({ d: 20261214, v: [] }, 'month')).toBe(14);
  });
});

describe('toBars', () => {
  it('draws the run time as share of the day', () => {
    const [b] = bars(history([{ d: 20261210, p: 20261209, v: [24, 720] }]));
    expect(b?.frac).toBe(0.5);
    expect(b?.short).toBe(false);
    expect(b?.noData).toBe(false);
  });

  it('spreads a gap of two days over both days', () => {
    const [b] = bars(history([{ d: 20261212, p: 20261210, g: true, v: [4, 1440] }]));
    expect(b?.frac).toBe(0.5);
    expect(b?.dim).toBe(true);
  });

  it('names all the days of a bar', () => {
    const title = (pt: Omit<EnergyHistoryPoint, 'v'>, period: 'day' | 'month') =>
      bars(history([{ ...pt, v: [4, 1440] }], period), period)[0]?.title;
    expect(title({ d: 20261212, p: 20261211 }, 'day')).toBe('Dec 12');
    expect(title({ d: 20261212, p: 20261210, g: true }, 'day')).toBe(
      'Dec 11–Dec 12'
    );
    expect(title({ d: 20270102, p: 20261230, g: true }, 'day')).toBe('Dec 31–Jan 2');
    expect(title({ t: 'today', d: 20261212, p: 20261211 }, 'day')).toBe('Today');
    expect(title({ t: 'today', d: 20261212, p: 20261210, g: true }, 'day')).toBe(
      'Dec 11–Dec 12'
    );
    expect(title({ d: 20261130, p: 20261031 }, 'month')).toBe('Nov 2026');
    expect(title({ d: 20261130, p: 20260930, g: true }, 'month')).toBe(
      'Oct 2026–Nov 2026'
    );
    expect(title({ d: 20261130, p: 20261114, s: true }, 'month')).toBe(
      'Nov 15–Nov 30'
    );
    expect(title({ d: 20261217, p: 20261130, c: 20261212 }, 'month')).toBe(
      'Dec 13–Dec 17'
    );
  });

  it('marks many short runs as short cycling', () => {
    const [b] = bars(history([{ d: 20261213, p: 20261212, v: [30, 150] }]));
    expect(b?.short).toBe(true);
  });

  it('shows a day without recorded counters as no data, not 0', () => {
    const [b] = bars(history([{ d: 20261214, p: 20261213, v: [null, null] }]));
    expect(b?.noData).toBe(true);
    expect(b?.frac).toBe(0);
    expect(b?.starts).toBeNull();
    expect(b?.short).toBe(false);
  });

  it('measures the running month up to today', () => {
    const [b] = bars(
      history([{ t: 'month', d: 20261214, p: 20261130, v: [10, 10080] }], 'month'),
      'month'
    );
    expect(b?.frac).toBe(0.5);
    expect(b?.running).toBe(true);
    expect(b?.key).toBe('month');
  });

  it('measures a month from the day the counters were added', () => {
    const [b] = bars(
      history(
        [{ t: 'month', d: 20261217, p: 20261130, c: 20261212, v: [3, 7200] }],
        'month'
      ),
      'month'
    );
    expect(b?.frac).toBe(1);
    expect(b?.noData).toBe(false);
  });

  it('splits the burner bar by heating run time', () => {
    const h = history([{ d: 20261210, p: 20261209, v: [6, 120, 2, 90] }], 'day', [
      'burn_starts',
      'burn_min',
      'heat_starts',
      'heat_min'
    ]);
    const [b] = toBars(h, 'burner', 5, 'day', 'en', 'Today');
    expect(b?.heat).toBe(0.75);
  });

  it('returns no bars when counters or points are missing', () => {
    expect(bars({ days: 0, months: 0, period: 'day' } as unknown as EnergyHistory)).toEqual(
      []
    );
    expect(
      bars({
        counters: ['comp_starts', 'comp_min'],
        period: 'day',
        unit: 'kWh'
      } as unknown as EnergyHistory)
    ).toEqual([]);
    expect(
      bars({
        period: 'day',
        unit: 'kWh',
        points: []
      } as unknown as EnergyHistory)
    ).toEqual([]);
  });
});
