import type { EnergyHistory, EnergyHistoryPoint } from 'api/app';

// Bars of the Starts & Run Time card, from the energy history: run time per day or month for
// the burner of a gas boiler or the compressor of a heat pump. A full bar means it ran the whole
// period, so a heat pump that runs through shows up; the starts are a number below the bar.
// Without a run time counter the bar falls back to the starts, scaled to the most starts.

export type Source = 'burner' | 'compressor';
export type Period = 'day' | 'month';

export const SOURCES: Record<
  Source,
  { starts: string; min: string; heatStarts?: string; heatMin?: string }
> = {
  burner: {
    starts: 'burn_starts',
    min: 'burn_min',
    heatStarts: 'heat_starts',
    heatMin: 'heat_min'
  },
  compressor: { starts: 'comp_starts', min: 'comp_min' }
};

/** A few short runs a day (e.g. a hot water top-up) aren't short cycling. */
const MIN_STARTS_PER_DAY = 3;

export interface Bar {
  key: string;
  label: string;
  /** under the chart: Today, the date, or from when to when */
  title: string;
  running: boolean;
  /** null: not recorded (e.g. before the firmware had the counter), not 0 */
  starts: number | null;
  /** run minutes, null when not recorded */
  min: number | null;
  /** bar height, 0..1: share of the period's minutes with run time, or of the most starts */
  frac: number;
  /** heating share of the bar (burner), 0..1; the rest is hot water */
  heat: number;
  /** average run in minutes, when run time and starts are known */
  avg?: number | undefined;
  short: boolean;
  dim: boolean;
  noData: boolean;
}

const val = (v: readonly (number | null)[], idx: number): number | null => {
  const x = idx >= 0 ? v[idx] : null;
  return typeof x === 'number' && Number.isFinite(x) ? x : null;
};

const ymdDate = (ymd: number | undefined): Date | undefined => {
  if (!ymd) return undefined;
  const y = Math.floor(ymd / 10000);
  const m = Math.floor((ymd % 10000) / 100);
  if (y < 2000 || m < 1 || m > 12) return undefined;
  return new Date(y, m - 1, ymd % 100, 12);
};

/** Day of the month or short month name; Today keeps its date so it fits a narrow column. */
const fmtLabel = (pt: EnergyHistoryPoint, period: Period, locale: string) => {
  const date = ymdDate(pt.d);
  if (!date) return String(pt.i ?? '');
  if (period === 'day') return String(date.getDate());
  return new Date(date.getFullYear(), date.getMonth(), 1)
    .toLocaleDateString(locale, { month: 'short' })
    .replace(/\.$/, '');
};

/** Today or the date in full, e.g. 22 Dec or Dec 2026. A bar that covers more than one day or month, or
 * only a part of a month, shows from when to when, like on the Energy Use card. */
const fmtTitle = (
  pt: EnergyHistoryPoint,
  period: Period,
  locale: string,
  todayLabel: string
): string => {
  const part = pt.s || pt.c;
  const fmt = (d: Date) =>
    d.toLocaleDateString(
      locale,
      period === 'day' || part
        ? { day: 'numeric', month: 'short' }
        : { month: 'short', year: 'numeric' }
    );
  const from = ymdDate(pt.c ?? pt.p);
  const to = ymdDate(pt.d);
  if (from && to && (pt.g || part)) {
    from.setDate(from.getDate() + 1); // the day after the previous sample
    if (from < to) return `${fmt(from)}–${fmt(to)}`;
  }
  if (pt.t === 'today') return todayLabel;
  return to ? fmt(to) : fmtLabel(pt, period, locale);
};

/** Calendar days the starts and run time of a point cover: from the previous sample to its own date
 * (a gap of several days, a month so far, a month that starts mid-month). */
export const spanDays = (pt: EnergyHistoryPoint, period: Period): number => {
  const from = ymdDate(pt.c ?? pt.p);
  const to = ymdDate(pt.d);
  if (from && to) {
    const days = Math.round((to.getTime() - from.getTime()) / 86400000);
    if (days > 0) return days;
  }
  if (period === 'day') return 1;
  return pt.d ? pt.d % 100 || 30 : 30;
};

export const toBars = (
  data: EnergyHistory | undefined,
  src: Source,
  shortMin: number,
  period: Period,
  locale: string,
  todayLabel: string
): Bar[] => {
  if (!data) return [];
  const s = SOURCES[src];
  const idx = (id: string | undefined) => (id ? data.counters.indexOf(id) : -1);
  const iStarts = idx(s.starts);
  const iMin = idx(s.min);
  const iHeatStarts = idx(s.heatStarts);
  const iHeatMin = idx(s.heatMin);
  if (iStarts < 0) return [];
  const hasMin = iMin >= 0 && (data.present?.includes(s.min) ?? false);
  const rows = data.points.map((pt) => {
    const starts = val(pt.v, iStarts);
    const min = hasMin ? val(pt.v, iMin) : null;
    return { pt, starts, min, span: spanDays(pt, period) };
  });
  const maxStarts = Math.max(1, ...rows.map((r) => r.starts ?? 0));
  return rows.map(({ pt, starts, min, span }, i) => {
    const avg =
      min !== null && starts !== null && starts > 0 ? min / starts : undefined;
    const noData = hasMin ? min === null : starts === null;
    const frac = noData
      ? 0
      : hasMin
        ? Math.min(1, (min ?? 0) / (span * 1440))
        : (starts ?? 0) / maxStarts;
    // burner: heating part of the run time (or of the starts without run time)
    const heatPart = hasMin
      ? val(pt.v, iHeatMin) !== null && min
        ? (val(pt.v, iHeatMin) ?? 0) / min
        : 0
      : val(pt.v, iHeatStarts) !== null && starts
        ? (val(pt.v, iHeatStarts) ?? 0) / starts
        : 0;
    return {
      key: pt.t ?? String(pt.d ?? i),
      label: fmtLabel(pt, period, locale),
      title: fmtTitle(pt, period, locale, todayLabel),
      running: !!pt.t,
      starts,
      min,
      frac,
      heat: Math.max(0, Math.min(1, heatPart)),
      avg,
      short:
        avg !== undefined &&
        avg < shortMin &&
        (starts ?? 0) >= MIN_STARTS_PER_DAY * span,
      dim: !!pt.g || !!pt.x,
      noData
    };
  });
};
