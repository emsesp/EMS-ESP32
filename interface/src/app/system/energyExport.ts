import {
  type EnergyHistory,
  type EnergyHistoryPeriod,
  readEnergyHistory
} from 'api/app';

import { saveBlob } from 'utils';

const isoDate = (ymd?: number): string =>
  ymd
    ? `${Math.floor(ymd / 10000)}-${String(Math.floor(ymd / 100) % 100).padStart(2, '0')}-${String(ymd % 100).padStart(2, '0')}`
    : '';

const rows = (h: EnergyHistory, period: EnergyHistoryPeriod): string[] =>
  h.points
    .filter((p) => !p.t) // completed bars only, not Today or the running month
    .map((p) =>
      [
        period,
        isoDate(p.d),
        isoDate(p.p),
        p.x ? 1 : 0,
        ...h.counters.map((_, i) => p.v[i] ?? 0)
      ].join(',')
    );

/**
 * Save all day and month bars as CSV (kWh per bar), as a backup and for spreadsheets.
 * `date` is the last day of the bar, `previous` the sample before it.
 * Returns false and saves nothing while there is no completed day or month yet.
 */
export const downloadEnergyHistory = async (): Promise<boolean> => {
  const [days, months] = await Promise.all([
    readEnergyHistory('day', 366),
    readEnergyHistory('month', 60)
  ]);
  const body = [...rows(days, 'day'), ...rows(months, 'month')];
  if (body.length === 0) return false;
  const header = ['period', 'date', 'previous', 'excluded', ...days.counters];
  const csv = [header.join(','), ...body];
  saveBlob(
    new Blob([csv.join('\n') + '\n'], { type: 'text/csv' }),
    'emsesp_energy_history.csv'
  );
  return true;
};
