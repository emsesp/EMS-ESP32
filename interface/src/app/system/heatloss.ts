import type { HeatDays } from 'api/app';

// Heat loss of the house from the stored days: the heating power of each day against its outdoor
// mean follows a line. Its slope is the heat loss, and it reaches zero where the heating stops.

export const MIN_DAYS = 21;
export const MIN_SPAN = 8; // K between the coldest and the mildest heating day
const MIN_R2 = 0.7; // the days must follow one line
const MAX_MEAN = 14; // °C, and
const MIN_HEAT = 0.5; // kWh: milder days and days without heating say nothing about the house

export interface HeatDay {
  t: number; // outdoor mean, °C
  w: number; // mean heating power, W
}

export interface HeatLoss {
  days: HeatDay[];
  span: number; // K
  coldest: number;
  mildest: number;
  /** undefined while the days are too few, too alike or too scattered */
  fit?: { loss: number; limit: number } | undefined; // W/K, °C
  scattered: boolean; // enough days, but they don't follow one line
}

/** Heating power in W at an outdoor temperature. */
export const powerAt = (fit: { loss: number; limit: number }, t: number): number =>
  Math.max(0, fit.loss * (fit.limit - t));

export const heatLoss = (data: Pick<HeatDays, 'heat' | 't_mean'>): HeatLoss => {
  const days = data.heat
    .map((kwh, i) => ({ t: data.t_mean[i] ?? NaN, w: (kwh * 1000) / 24, kwh }))
    .filter((d) => d.t < MAX_MEAN && d.kwh >= MIN_HEAT)
    .map(({ t, w }) => ({ t, w }));
  const n = days.length;
  const coldest = Math.min(...days.map((d) => d.t));
  const mildest = Math.max(...days.map((d) => d.t));
  const span = n ? mildest - coldest : 0;
  const result = { days, span, coldest, mildest, scattered: false };
  if (n < MIN_DAYS || span < MIN_SPAN) return result;

  const mt = days.reduce((s, d) => s + d.t, 0) / n;
  const mw = days.reduce((s, d) => s + d.w, 0) / n;
  const stt = days.reduce((s, d) => s + (d.t - mt) ** 2, 0);
  const sww = days.reduce((s, d) => s + (d.w - mw) ** 2, 0);
  const stw = days.reduce((s, d) => s + (d.t - mt) * (d.w - mw), 0);
  const loss = -stw / stt;
  const r2 = sww > 0 ? stw ** 2 / (stt * sww) : 0;
  if (loss <= 0 || r2 < MIN_R2) return { ...result, scattered: true };
  return { ...result, fit: { loss, limit: mt + mw / loss } };
};
