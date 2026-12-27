// Pure helpers of the Spot Price card on the Dashboard Home and the Spot Price page (no React).
import type { PriceStatusPayload } from 'app/main/types';
import type { TranslationFunctions } from 'i18n/i18n-types';

/** Rank of the hour among the 24 (1 = cheapest): up to CHEAP_RANK is cheap, from EXPENSIVE_RANK expensive. */
export const CHEAP_RANK = 6;
export const EXPENSIVE_RANK = 19;

export type PriceLevel = 'cheap' | 'normal' | 'expensive';
export type Trend = 'up' | 'down' | 'flat';

/** A price from the payload: the firmware sends numbers, or strings like "0.4200"; null or junk is null. */
export const priceNum = (v: unknown): number | null => {
  if (typeof v === 'number') return Number.isFinite(v) ? v : null;
  if (typeof v !== 'string' || v.trim() === '') return null;
  const n = Number(v);
  return Number.isFinite(n) ? n : null;
};

export const levelOfRank = (rank: number | null | undefined): PriceLevel => {
  if (typeof rank !== 'number' || rank < 1) return 'normal';
  if (rank <= CHEAP_RANK) return 'cheap';
  if (rank >= EXPENSIVE_RANK) return 'expensive';
  return 'normal';
};

/** Rank of each hour like the firmware (1 = cheapest, a tie goes to the earlier hour); 0 without a price. */
export const ranksOf = (prices: readonly (number | null)[]): number[] =>
  prices.map((p, h) => {
    if (p === null) return 0;
    let rank = 1;
    prices.forEach((q, i) => {
      if (i !== h && q !== null && (q < p || (q === p && i < h))) rank++;
    });
    return rank;
  });

export interface PriceBar {
  hour: number;
  price: number | null;
  /** 0..1 of the strip height */
  height: number;
  level: PriceLevel;
}

/** Lowest bar, so the cheapest hour still shows. */
const MIN_HEIGHT = 0.15;

/** 24 bars scaled between the day's min and max; all equal → all half height. */
export const priceBars = (hours: readonly unknown[] | undefined): PriceBar[] => {
  if (!Array.isArray(hours) || hours.length === 0) return [];
  const prices = hours.slice(0, 24).map(priceNum);
  const known = prices.filter((p): p is number => p !== null);
  if (known.length === 0) return [];
  const min = Math.min(...known);
  const max = Math.max(...known);
  const ranks = ranksOf(prices);
  return prices.map((price, hour) => ({
    hour,
    price,
    height:
      price === null
        ? 0
        : max === min
          ? 0.5
          : MIN_HEIGHT + ((price - min) / (max - min)) * (1 - MIN_HEIGHT),
    level: price === null ? 'normal' : levelOfRank(ranks[hour])
  }));
};

/** Next hour against now; a change under half a percent of the price (or 0.0005) counts as flat. */
export const trendOf = (now: unknown, next: unknown): Trend | null => {
  const a = priceNum(now);
  const b = priceNum(next);
  if (a === null || b === null) return null;
  const eps = Math.max(0.0005, Math.abs(a) * 0.005);
  if (b - a > eps) return 'up';
  if (a - b > eps) return 'down';
  return 'flat';
};

/** The hour of the day in this browser. shortcut: assumes the browser and the gateway share a time zone. */
export const currentHour = (d: Date = new Date()): number => d.getHours();

/** Milliseconds until the next full hour, plus a few seconds for the gateway to roll over. */
export const msToNextHour = (d: Date = new Date()): number =>
  (60 - d.getMinutes()) * 60000 - d.getSeconds() * 1000 - d.getMilliseconds() + 5000;

/** "0.4200" → "0.42", with up to 4 decimals and at least 2, in the user's locale. */
export const fmtPrice = (n: number, locale: string): string =>
  n.toLocaleString(locale, { minimumFractionDigits: 2, maximumFractionDigits: 4 });

/** What is wrong with the prices: out of date, and why the last fetch failed as the server answered it. */
export const priceWarnings = (
  {
    status,
    error,
    fetching,
    fetched_at
  }: Partial<
    Pick<PriceStatusPayload, 'status' | 'error' | 'fetching' | 'fetched_at'>
  >,
  LL: Pick<TranslationFunctions, 'PRICE_STALE' | 'PRICE_FETCH_FAILED'>
): string[] => {
  // the first fetch for this region still runs: nothing is out of date or failed yet
  if (fetching && !fetched_at && !error) return [];
  const warnings: string[] = [];
  if (status === 'stale') warnings.push(LL.PRICE_STALE());
  if (error) warnings.push(`${LL.PRICE_FETCH_FAILED()}: ${error}`);
  else if (status === 'error') warnings.push(LL.PRICE_FETCH_FAILED());
  return warnings;
};
