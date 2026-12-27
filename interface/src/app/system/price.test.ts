import { describe, expect, it } from 'vitest';

import {
  currentHour,
  levelOfRank,
  msToNextHour,
  priceBars,
  priceNum,
  priceWarnings,
  ranksOf,
  trendOf
} from './price';

describe('priceNum', () => {
  it('reads numbers and numeric strings', () => {
    expect(priceNum(0.42)).toBe(0.42);
    expect(priceNum('0.4200')).toBe(0.42);
    expect(priceNum('-0.0150')).toBe(-0.015);
  });

  it('gives null for null, empty and junk', () => {
    expect(priceNum(null)).toBeNull();
    expect(priceNum(undefined)).toBeNull();
    expect(priceNum('')).toBeNull();
    expect(priceNum('nan')).toBeNull();
    expect(priceNum(Number.NaN)).toBeNull();
  });
});

describe('levelOfRank', () => {
  it('splits at the rank edges', () => {
    expect(levelOfRank(1)).toBe('cheap');
    expect(levelOfRank(6)).toBe('cheap');
    expect(levelOfRank(7)).toBe('normal');
    expect(levelOfRank(18)).toBe('normal');
    expect(levelOfRank(19)).toBe('expensive');
    expect(levelOfRank(24)).toBe('expensive');
  });

  it('is normal without a rank', () => {
    expect(levelOfRank(null)).toBe('normal');
    expect(levelOfRank(undefined)).toBe('normal');
    expect(levelOfRank(0)).toBe('normal');
  });
});

describe('ranksOf', () => {
  it('ranks like the firmware, ties to the earlier hour', () => {
    expect(ranksOf([0.3, 0.1, 0.2, 0.1])).toEqual([4, 1, 3, 2]);
  });
});

describe('priceBars', () => {
  it('is empty without hours', () => {
    expect(priceBars(undefined)).toEqual([]);
    expect(priceBars([])).toEqual([]);
    expect(priceBars([null, 'x'])).toEqual([]);
  });

  it('scales between min and max, negative prices included', () => {
    const hours: (number | string)[] = Array.from({ length: 24 }, (_, h) =>
      h === 13 ? -0.02 : 0.2
    );
    hours[18] = '0.55';
    const bars = priceBars(hours);
    expect(bars).toHaveLength(24);
    expect(bars[13]?.price).toBe(-0.02);
    expect(bars[13]?.level).toBe('cheap');
    expect(bars[13]?.height).toBeCloseTo(0.15);
    expect(bars[18]?.price).toBe(0.55);
    expect(bars[18]?.height).toBe(1);
    expect(bars[18]?.level).toBe('expensive');
    expect(bars.every((b) => b.height > 0 && b.height <= 1)).toBe(true);
  });

  it('gives all hours half height when min = max', () => {
    const bars = priceBars(Array(24).fill('0.30'));
    expect(bars.every((b) => b.height === 0.5)).toBe(true);
  });

  it('keeps a missing hour as an empty bar', () => {
    const bars = priceBars([0.1, null, 0.3]);
    expect(bars[1]).toMatchObject({ price: null, height: 0, level: 'normal' });
  });
});

describe('trendOf', () => {
  it('compares the next hour with now', () => {
    expect(trendOf('0.30', 0.4)).toBe('up');
    expect(trendOf(0.3, '0.20')).toBe('down');
    expect(trendOf(0.3, 0.3001)).toBe('flat');
    expect(trendOf(-0.02, 0.01)).toBe('up');
  });

  it('is null when a price is missing', () => {
    expect(trendOf(0.3, null)).toBeNull();
    expect(trendOf(undefined, 0.3)).toBeNull();
  });
});

describe('hours', () => {
  it('takes the local hour and the time to the next one', () => {
    const d = new Date(2026, 11, 18, 14, 59, 30);
    expect(currentHour(d)).toBe(14);
    expect(msToNextHour(d)).toBe(35000);
  });
});

describe('priceWarnings', () => {
  const LL = {
    PRICE_STALE: () => 'Prices out of date',
    PRICE_FETCH_FAILED: () => 'Fetch failed'
  } as Parameters<typeof priceWarnings>[1];
  const error = 'HTTP 503 Service Unavailable (api.energy-charts.info)';

  it('is empty when the prices are fine', () => {
    expect(priceWarnings({ status: 'ok' }, LL)).toEqual([]);
  });

  it("gives the server's answer, also next to out of date prices", () => {
    expect(priceWarnings({ status: 'stale', error }, LL)).toEqual([
      'Prices out of date',
      `Fetch failed: ${error}`
    ]);
    expect(priceWarnings({ status: 'error', error }, LL)).toEqual([
      `Fetch failed: ${error}`
    ]);
  });

  it('waits for the first fetch, but keeps the reason during a retry', () => {
    const first = { fetching: true, fetched_at: 0 };
    expect(priceWarnings({ ...first, status: 'stale' }, LL)).toEqual([]);
    expect(priceWarnings({ ...first, status: 'error' }, LL)).toEqual([]);
    expect(priceWarnings({ ...first, status: 'error', error }, LL)).toEqual([
      `Fetch failed: ${error}`
    ]);
    expect(
      priceWarnings({ status: 'stale', fetching: true, fetched_at: 1 }, LL)
    ).toEqual(['Prices out of date']);
  });

  it('works without a reason', () => {
    expect(priceWarnings({ status: 'stale' }, LL)).toEqual(['Prices out of date']);
    expect(priceWarnings({ status: 'error' }, LL)).toEqual(['Fetch failed']);
  });
});
