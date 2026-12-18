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
        isoDate(p.c),
        p.x ? 1 : 0,
        ...h.counters.map((_, i) => p.v[i] ?? '') // empty, not 0 °C or 0 kWh
      ].join(',')
    );

/** Slot id with its unit, e.g. `comp_total_kWh`, `t_mean_C`; starts and `*_min` already say what they count. */
const column = (slot: string): string => {
  if (slot === 'hdd') return 'hdd_Kday';
  if (slot.startsWith('t_')) return `${slot}_C`;
  if (slot.endsWith('_starts') || slot.endsWith('_min')) return slot;
  return `${slot}_kWh`;
};

/**
 * Save all day and month bars as CSV, as a backup and for spreadsheets. Values without a reading are empty cells.
 * `date` is the last day of the bar, `previous` the sample before it, `starts_from` the day its starts and run time
 * count from when an update added them during that month.
 * Returns false and saves nothing while there is no completed day or month yet.
 */
export const downloadEnergyHistory = async (): Promise<boolean> => {
  const [days, months] = await Promise.all([
    readEnergyHistory('day', 366),
    readEnergyHistory('month', 60)
  ]);
  const body = [...rows(days, 'day'), ...rows(months, 'month')];
  if (body.length === 0) return false;
  const header = [
    'period',
    'date',
    'previous',
    'starts_from',
    'excluded',
    ...days.counters.map(column)
  ];
  const csv = [header.join(','), ...body];
  saveBlob(
    new Blob([csv.join('\n') + '\n'], { type: 'text/csv' }),
    'emsesp_energy_history.csv'
  );
  return true;
};
