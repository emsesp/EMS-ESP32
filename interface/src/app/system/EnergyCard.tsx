import { type ReactNode, useContext, useMemo, useState } from 'react';

import {
  type EnergyHistory,
  type EnergyHistoryPeriod,
  type EnergyHistoryPoint,
  HISTORY_MONTHS,
  readEnergyHistory,
  toggleEnergyDay
} from 'api/app';

import { useRequest } from 'alova/client';
import { ConfirmDialog, IconButton, Segmented, toast } from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';
import { useInterval } from 'utils';

import { Tile, type TileDrag } from './Tiles';
import { downloadEnergyHistory } from './energyExport';
import { numOf } from './heatcurve';
import { findItem } from './model';
import type { SysItem } from './model';
import { useBarCursor } from './useBarCursor';

// Heat-pump energy breakdown (MyBuderus-style donut): compressor, booster, environment
// and solar kWh, with COP in the centre (EER in the Cooling tab). Gas boilers (and hybrids) get a Gas tab with
// heating vs hot water. Values are the lifetime counters from the boiler.
// Below the donut: local day/month/year history bars from /rest/energyHistory.

type HpTab = 'total' | 'heating' | 'dhw' | 'cooling';
type Tab = HpTab | 'gas';
type HistPeriod = 'day' | 'month' | 'year';

/** Whole-kWh counters make daily CoP noisy - hide below this electricity use. */
const MIN_COP_KWH = 3;

const KEYS: Record<
  HpTab,
  { compressor: string; booster?: string; supplied: string }
> = {
  total: {
    compressor: 'boiler:nrgconscomptotal',
    booster: 'boiler:auxelecheatnrgconstotal',
    supplied: 'boiler:nrgsupptotal'
  },
  heating: {
    compressor: 'boiler:nrgconscompheating',
    booster: 'boiler:auxelecheatnrgconsheating',
    supplied: 'boiler:nrgsuppheating'
  },
  dhw: {
    compressor: 'boiler:dhw/nrgconscomp',
    booster: 'boiler:dhw/auxelecheatnrgcons',
    supplied: 'boiler:dhw/nrgsupp'
  },
  // no booster when cooling
  cooling: {
    compressor: 'boiler:nrgconscompcooling',
    supplied: 'boiler:nrgsuppcooling'
  }
};

// separate heat pump module (e.g. on a hybrid), used when the boiler has none of KEYS,
// like the firmware's history fallback; it has no booster counters
const HP_MODULE_KEYS: Partial<
  Record<HpTab, { compressor: string[]; supplied: string }>
> = {
  total: {
    compressor: ['heatpump:elheat', 'heatpump:dhw/eldhw'],
    supplied: 'heatpump:nrgtotal'
  },
  heating: { compressor: ['heatpump:elheat'], supplied: 'heatpump:nrgheat' },
  dhw: { compressor: ['heatpump:dhw/eldhw'], supplied: 'heatpump:dhw/nrg' }
};

/** Indices into point.v. In the Gas tab compressor = heating and booster = hot water. */
interface Slots {
  compressor: number;
  booster: number;
  supplied: number;
  solar: number;
}

// indices into EnergyHistory.counters / point.v (must match firmware SLOT_ID order)
const HIST_SLOTS: Record<HpTab, Slots> = {
  total: { compressor: 0, booster: 1, supplied: 2, solar: 9 },
  heating: { compressor: 3, booster: 4, supplied: 5, solar: -1 },
  dhw: { compressor: 6, booster: 7, supplied: 8, solar: -1 },
  cooling: { compressor: 18, booster: -1, supplied: 19, solar: -1 }
};

// Gas boiler counters in order of preference: gas used, calculated from burner
// modulation (needs nominal power), heat meter. On a heat pump boiler the last two
// short names are heat pump counters, so only the gas meter counts there.
const GAS_SOURCES = [
  {
    heat: 'boiler:gasmeterheat',
    dhw: 'boiler:dhw/gasmeter',
    slots: ['gas_heat', 'gas_dhw'],
    hp: true
  },
  {
    heat: 'boiler:nrgheat',
    dhw: 'boiler:dhw/nrg',
    slots: ['nrg_heat', 'nrg_dhw'],
    hp: false
  },
  {
    heat: 'boiler:meterheat',
    dhw: 'boiler:dhw/meter',
    slots: ['meter_heat', 'meter_dhw'],
    hp: false
  }
] as const;
type GasSource = (typeof GAS_SOURCES)[number];

const SOLAR_KEY = 'solar:energytotal';

// Heat pump defrost counter (0x04AE). Heat supplied is already net of defrosting, so it
// is shown below it in the Total and Heating tabs; the hot water bytes are unchecked.
const DEFROST_KEY = 'boiler:nrgdefrost';

const COLORS = {
  compressor: 'var(--primary)',
  booster: 'var(--warning)',
  environment: '#81c784',
  solar: '#ffd54f',
  gasHeat: '#ff8a65',
  gasDhw: '#4fc3f7',
  cooling: '#4dd0e1'
} as const;

/** Share as percent with one decimal, e.g. 3,6 %. */
const fmtPct = (share: number, locale: string): string =>
  share.toLocaleString(locale, {
    style: 'percent',
    minimumFractionDigits: 1,
    maximumFractionDigits: 1
  });

const fmtKwh = (n: number, locale: string): string =>
  `${n.toLocaleString(locale, { maximumFractionDigits: 0 })} kWh`;

const fmtCop = (n: number, locale: string): string =>
  n.toLocaleString(locale, { minimumFractionDigits: 1, maximumFractionDigits: 2 });

const valAt = (v: readonly (number | null)[] | undefined, idx: number): number =>
  idx >= 0 && v && typeof v[idx] === 'number' && Number.isFinite(v[idx])
    ? v[idx]
    : 0;

const reliableCop = (elec: number, heat: number): number | undefined =>
  elec >= MIN_COP_KWH ? heat / elec : undefined;

/** Format a YYYYMMDD from the history API for the chart axis. */
const fmtYmd = (ymd: number, period: HistPeriod, locale: string): string => {
  const y = Math.floor(ymd / 10000);
  const m = Math.floor((ymd % 10000) / 100);
  const day = ymd % 100;
  if (y < 2000 || m < 1 || m > 12) return String(ymd);
  const date = new Date(y, m - 1, day >= 1 ? day : 1);
  if (period === 'year') {
    return date.toLocaleDateString(locale, { year: 'numeric' });
  }
  if (period === 'month') {
    return date.toLocaleDateString(locale, { month: 'short', year: '2-digit' });
  }
  return date.toLocaleDateString(locale, { day: 'numeric', month: 'short' });
};

/**
 * Short axis label for a crowded chart: the day of the month, or the month
 * (with a 2-digit year on the first bar and in January).
 */
const shortYmd = (
  ymd: number,
  period: HistPeriod,
  locale: string,
  first: boolean,
  withYear = true
): string => {
  const y = Math.floor(ymd / 10000);
  const m = Math.floor((ymd % 10000) / 100);
  if (y < 2000 || m < 1 || m > 12) return String(ymd);
  if (period === 'day') return String(ymd % 100);
  if (period === 'month') {
    const mon = new Date(y, m - 1, 1)
      .toLocaleDateString(locale, { month: 'short' })
      .replace(/\.$/, '');
    return withYear && (first || m === 1)
      ? `${mon} ${String(y % 100).padStart(2, '0')}`
      : mon;
  }
  return String(y);
};

/** More bars than this (the day view: 14 days and Today) get the dense, smaller labels. */
export const MAX_ROOMY_COLS = 15;

/** More bars than this get the short axis labels. */
const MAX_LONG_LABELS = 6;

/** More bars than this show the COP under every second bar only. */
const MAX_COP_LABELS = 9;

/** Fewer bars than this keep the width of this many, so a single bar doesn't fill the card. */
const MIN_COLS = 7;

/** The calendar day after a YYYYMMDD. */
const nextYmd = (ymd: number): number => {
  const d = new Date(
    Math.floor(ymd / 10000),
    Math.floor((ymd % 10000) / 100) - 1,
    (ymd % 100) + 1
  );
  return d.getFullYear() * 10000 + (d.getMonth() + 1) * 100 + d.getDate();
};

interface Slice {
  id: keyof typeof COLORS;
  label: string;
  value: number;
  color: string;
  /** false: only part of the ring, no legend row */
  legend?: boolean;
}

interface HistBar {
  key: string;
  label: string;
  /** label for a crowded chart */
  short: string;
  /** label for a dense chart: the month without its year (that is in the tooltip) */
  tiny?: string;
  /** the running day (Today) or month */
  running?: boolean;
  compr: number;
  boost: number;
  env: number;
  solar: number;
  elec: number;
  heat: number;
  cop?: number | undefined;
  /** bar spans more than one calendar day (power cut / reboot across midnight) */
  gap?: boolean;
  /** full date range for the tooltip of a gap bar, or of a month recorded only in part */
  title?: string | undefined;
  /** stored day (not Today), so an admin can hide it */
  ymd?: number | undefined;
  /** hidden by an admin */
  excluded?: boolean;
  /** outdoor mean °C */
  tmean?: number | undefined;
  /** heating degree days */
  hdd?: number | undefined;
  /** heating energy for kWh per degree day: gas for heating, or heat pump electricity for heating */
  heatUse?: number | undefined;
}

/** Indices of the outdoor slots in point.v, -1 when the firmware has none. */
interface TempSlots {
  mean: number;
  hdd: number;
}

const NO_TEMPS: TempSlots = { mean: -1, hdd: -1 };

/** Less than this many degree days in the range says nothing about the house. */
const MIN_HDD = 1;

const hasHpCounters = (items: readonly SysItem[]): boolean =>
  !!(
    findItem(items, KEYS.total.compressor) ??
    findItem(items, KEYS.total.supplied) ??
    findItem(items, KEYS.heating.compressor) ??
    findItem(items, KEYS.dhw.compressor)
  );

interface HpValues {
  compressor: number;
  booster: number;
  supplied: number | undefined;
}

/** Live heat pump counters of a tab, from the boiler or else a heat pump module. */
const hpValues = (items: readonly SysItem[], t: HpTab): HpValues | undefined => {
  const k = KEYS[t];
  const c = findItem(items, k.compressor);
  const b = k.booster ? findItem(items, k.booster) : undefined;
  const s = findItem(items, k.supplied);
  // cooling only on systems that have cooled; the counters are there on every heat pump
  if (t === 'cooling' && !((numOf(c) ?? 0) > 0 || (numOf(s) ?? 0) > 0)) {
    return undefined;
  }
  if (c ?? b ?? s) {
    return { compressor: numOf(c) ?? 0, booster: numOf(b) ?? 0, supplied: numOf(s) };
  }
  const m = HP_MODULE_KEYS[t];
  if (!m) return undefined;
  const mc = m.compressor.map((key) => findItem(items, key));
  const ms = findItem(items, m.supplied);
  if (!mc.some(Boolean) && !ms) return undefined;
  return {
    compressor: mc.reduce((sum, i) => sum + (numOf(i) ?? 0), 0),
    booster: 0,
    supplied: numOf(ms)
  };
};

/**
 * Like the firmware's history: some heat pumps (Nefit EnviLine) report only the booster's heat as
 * the total. It is then less than one of its parts, and their sum is used.
 */
export const suppliedTotal = (items: readonly SysItem[]): number | undefined => {
  const total = hpValues(items, 'total')?.supplied;
  const heating = hpValues(items, 'heating')?.supplied ?? 0;
  const dhw = hpValues(items, 'dhw')?.supplied ?? 0;
  if (total === undefined || total >= Math.max(heating, dhw)) return total;
  return heating + dhw + (hpValues(items, 'cooling')?.supplied ?? 0);
};

const positive = (item: SysItem | undefined): boolean => (numOf(item) ?? 0) > 0;

/** First gas counter pair with data, from the live values or the history's `present` list. */
const findGasSource = (
  items: readonly SysItem[],
  hp: boolean,
  present?: readonly string[]
): GasSource | undefined =>
  GAS_SOURCES.find(
    (s) =>
      (s.hp || !hp) &&
      (positive(findItem(items, s.heat)) ||
        positive(findItem(items, s.dhw)) ||
        s.slots.some((id) => present?.includes(id)))
  );

// true when the system reports at least one of the counters the donut needs
export const hasEnergyBreakdown = (items: readonly SysItem[]): boolean => {
  const hp = hasHpCounters(items);
  return (
    hp ||
    hpValues(items, 'total') !== undefined ||
    findGasSource(items, hp) !== undefined
  );
};

const Donut = ({
  slices,
  centre,
  centreCap
}: {
  slices: Slice[];
  centre: string;
  centreCap: string;
}) => {
  const size = 160;
  const stroke = 18;
  const r = (size - stroke) / 2;
  const c = 2 * Math.PI * r;
  const total = slices.reduce((s, x) => s + x.value, 0);
  // a gap between slices, else the anti-aliased ends blend into each other; none with a single slice
  const gap = slices.filter((s) => s.value > 0).length > 1 ? 2 : 0;
  let offset = 0;
  return (
    <div className="sys-donut">
      <svg viewBox={`0 0 ${size} ${size}`} width="100%" height="100%" aria-hidden>
        <circle
          cx={size / 2}
          cy={size / 2}
          r={r}
          fill="none"
          stroke="var(--fill)"
          strokeWidth={stroke}
        />
        {total > 0 &&
          slices.map((s) => {
            const len = (s.value / total) * c;
            const g = len > gap * 2 ? gap : 0; // a tiny slice keeps all of its length
            const el = (
              <circle
                key={s.id}
                cx={size / 2}
                cy={size / 2}
                r={r}
                fill="none"
                stroke={s.color}
                strokeWidth={stroke}
                strokeDasharray={`${len - g} ${c - len + g}`}
                strokeDashoffset={-(offset + g / 2)}
                transform={`rotate(-90 ${size / 2} ${size / 2})`}
              />
            );
            offset += len;
            return el;
          })}
      </svg>
      <div className="sys-donut-centre">
        <strong className={centre.length > 4 ? 'long' : undefined}>{centre}</strong>
        <span>{centreCap}</span>
      </div>
    </div>
  );
};

const pointToBar = (
  pt: EnergyHistoryPoint,
  idx: number,
  slots: Slots,
  gas: boolean,
  period: HistPeriod,
  locale: string,
  todayLabel: string,
  temps: TempSlots = NO_TEMPS
): HistBar => {
  const compr = valAt(pt.v, slots.compressor);
  const boost = valAt(pt.v, slots.booster);
  const supp = valAt(pt.v, slots.supplied);
  const solar = slots.solar >= 0 ? valAt(pt.v, slots.solar) : 0;
  const env = Math.max(0, supp - compr - boost);
  const elec = compr + boost;
  const heat = elec + env;
  const gap = !!pt.g;
  const base =
    pt.t === 'today'
      ? todayLabel
      : typeof pt.d === 'number'
        ? fmtYmd(pt.d, period, locale)
        : String(pt.i ?? idx + 1);
  const shortBase =
    typeof pt.d === 'number' ? shortYmd(pt.d, period, locale, idx === 0) : base;
  // multi-day bar: short "+" marker on the narrow axis, full range in the tooltip.
  // The bar starts the day after the previous sample (p) and ends on d.
  // A month recorded only in part (history started mid-month) shows its days.
  let title: string | undefined;
  if ((gap || pt.s) && typeof pt.p === 'number' && typeof pt.d === 'number') {
    const unit = pt.s ? 'day' : period;
    title = `${fmtYmd(nextYmd(pt.p), unit, locale)}–${fmtYmd(pt.d, unit, locale)}`;
  }
  return {
    key: pt.t === 'today' ? 'today' : String(pt.d ?? pt.i ?? idx),
    label: gap ? `${base}+` : base,
    short: gap ? `${shortBase}+` : shortBase,
    ...(period === 'month' && typeof pt.d === 'number'
      ? { tiny: shortYmd(pt.d, period, locale, false, false) + (gap ? '+' : '') }
      : {}),
    running: !!pt.t,
    compr,
    boost,
    env,
    solar,
    elec,
    heat,
    cop: gas ? undefined : reliableCop(elec, heat),
    gap,
    title,
    ymd: pt.t !== 'today' ? pt.d : undefined,
    excluded: !!pt.x,
    tmean: temps.mean >= 0 && !pt.x ? (pt.v?.[temps.mean] ?? undefined) : undefined,
    hdd: temps.hdd >= 0 ? valAt(pt.v, temps.hdd) : undefined,
    heatUse: gas
      ? compr
      : valAt(pt.v, HIST_SLOTS.heating.compressor) +
        valAt(pt.v, HIST_SLOTS.heating.booster)
  };
};

/** Sum month points into one bar per calendar year. */
const yearBarsFromMonths = (
  points: EnergyHistoryPoint[],
  slots: Slots,
  gas: boolean
): HistBar[] => {
  type Acc = {
    y: number;
    compr: number;
    boost: number;
    env: number;
    solar: number;
  };
  const byYear = new Map<number, Acc>();
  for (const pt of points) {
    if (pt.t === 'today' || typeof pt.d !== 'number') continue;
    const y = Math.floor(pt.d / 10000);
    if (y < 2000) continue;
    const compr = valAt(pt.v, slots.compressor);
    const boost = valAt(pt.v, slots.booster);
    const supp = valAt(pt.v, slots.supplied);
    const solar = slots.solar >= 0 ? valAt(pt.v, slots.solar) : 0;
    const env = Math.max(0, supp - compr - boost);
    const acc = byYear.get(y) ?? { y, compr: 0, boost: 0, env: 0, solar: 0 };
    acc.compr += compr;
    acc.boost += boost;
    acc.env += env;
    acc.solar += solar;
    byYear.set(y, acc);
  }
  return [...byYear.values()]
    .sort((a, b) => a.y - b.y)
    .map((a) => {
      const elec = a.compr + a.boost;
      const heat = elec + a.env;
      return {
        key: String(a.y),
        label: String(a.y),
        short: String(a.y),
        compr: a.compr,
        boost: a.boost,
        env: a.env,
        solar: a.solar,
        elec,
        heat,
        cop: gas ? undefined : reliableCop(elec, heat)
      };
    });
};

const HistoryChart = ({
  data,
  slots,
  gas,
  period,
  locale,
  todayLabel,
  hiddenLabel,
  weekCopLabel,
  perHddLabel,
  hddHint,
  outdoorLabel,
  showTemps,
  metric,
  envColor,
  cooling,
  partLabels,
  onBar
}: {
  data: EnergyHistory | undefined;
  slots: Slots;
  gas: boolean;
  period: HistPeriod;
  locale: string;
  todayLabel: string;
  hiddenLabel: string;
  weekCopLabel: (cop: string) => string;
  perHddLabel: (kwh: string) => string;
  hddHint: string;
  outdoorLabel: string;
  /** outdoor row and kWh per degree day (not for hot water) */
  showTemps: boolean;
  /** COP or EER */
  metric: string;
  /** upper part of a bar: environment heat, or the cooling share */
  envColor: string;
  cooling: boolean;
  /** names of the parts of a bar, from the bottom up */
  partLabels: readonly string[];
  /** tap on a stored day (admin, day view) */
  onBar?: ((b: HistBar) => void) | undefined;
}) => {
  const { cursor, on, isFirstTap } = useBarCursor();
  const points = data?.points ?? [];
  const counters = data?.counters;
  const temps: TempSlots = useMemo(
    () =>
      showTemps && period !== 'year' && counters
        ? { mean: counters.indexOf('t_mean'), hdd: counters.indexOf('hdd') }
        : NO_TEMPS,
    [showTemps, period, counters]
  );

  const bars: HistBar[] = useMemo(() => {
    if (period === 'year') {
      return yearBarsFromMonths(points, slots, gas);
    }
    const mapped = points.map((pt, idx) =>
      pointToBar(pt, idx, slots, gas, period, locale, todayLabel, temps)
    );
    // day view already limited by API n=; keep a soft cap
    if (period === 'day' && mapped.length > 15) {
      return mapped.slice(-15);
    }
    return mapped;
  }, [points, slots, gas, period, locale, todayLabel, temps]);

  // rolling CoP over completed days when viewing days, else over completed months (not Today or the running month)
  const periodCop = useMemo(() => {
    if (gas) return undefined;
    const completed =
      period === 'year'
        ? points
            .filter((pt) => !pt.t)
            .map((pt, idx) =>
              pointToBar(pt, idx, slots, gas, 'month', locale, todayLabel)
            )
        : bars.filter((b) => !b.running);
    if (period === 'day') {
      const week = completed.slice(-7);
      const elec = week.reduce((s, b) => s + b.elec, 0);
      const heat = week.reduce((s, b) => s + b.heat, 0);
      return reliableCop(elec, heat);
    }
    if (completed.length > 0) {
      const elec = completed.reduce((s, b) => s + b.elec, 0);
      const heat = completed.reduce((s, b) => s + b.heat, 0);
      return reliableCop(elec, heat);
    }
    return undefined;
  }, [bars, points, slots, period, gas, locale, todayLabel]);

  // heating energy per degree day over the same completed days (last 7) or months as the CoP
  const perHdd = useMemo(() => {
    if (temps.hdd < 0) return undefined;
    // a day with too few readings has no mean and no degree days, so its energy would count against nothing
    const done = bars.filter(
      (b) => !b.running && !b.excluded && b.tmean !== undefined
    );
    const range = period === 'day' ? done.slice(-7) : done;
    const hdd = range.reduce((s, b) => s + (b.hdd ?? 0), 0);
    const use = range.reduce((s, b) => s + (b.heatUse ?? 0), 0);
    return hdd >= MIN_HDD && use > 0 ? use / hdd : undefined;
  }, [bars, period, temps]);

  const max = Math.max(1, ...bars.map((b) => b.elec + b.env + b.solar));
  const h = 88;
  const gap = 3;
  const n = Math.max(1, bars.length);
  // the chart is stretched to the card width, so a few bars are laid out in MIN_COLS columns, right-aligned
  const cols = Math.max(MIN_COLS, n);
  const barW = Math.max(4, Math.min(18, (280 - gap * (cols - 1)) / cols));
  const width = cols * barW + (cols - 1) * gap;
  const x0 = (cols - n) * (barW + gap);
  const showCops = bars.some((b) => b.cop !== undefined);
  const showTempRow = bars.some((b) => b.tmean !== undefined);
  // each label is as wide as its bar; the row's left padding is outside the width a % flex-basis refers to
  const colW = `${(barW / (width - x0)) * 100}%`;
  const rowPad = x0 > 0 ? { paddingLeft: `${(x0 / width) * 100}%` } : undefined;
  const compact = bars.length > MAX_LONG_LABELS;
  // the month view: smaller labels that may reach into the gap next to them
  const dense = bars.length > MAX_ROOMY_COLS;
  const denseCls = dense ? ' dense' : '';
  const thinCops = n > MAX_COP_LABELS;
  // the values under the chart: of the chosen bar, else of the latest one
  const read = bars[cursor ?? n - 1] ?? bars[n - 1];
  const parts = (
    [
      ['compr', gas ? COLORS.gasHeat : COLORS.compressor],
      ['boost', gas ? COLORS.gasDhw : COLORS.booster],
      // cooling: all of the cooling supplied, like below the donut
      [cooling ? 'heat' : 'env', envColor],
      ['solar', COLORS.solar]
    ] as const
  )
    .map(([id, color], i) => ({ id, color, label: partLabels[i] }))
    .filter(({ id }) => bars.some((b) => b[id] > 0));

  return (
    <div className="sys-energy-hist-chart" role="img" aria-hidden>
      <svg
        viewBox={`0 0 ${width} ${h}`}
        width="100%"
        height={h}
        preserveAspectRatio="none"
      >
        {bars.map((b, i) => {
          const x = x0 + i * (barW + gap);
          let y = h;
          const stack: { h: number; color: string }[] = [
            {
              h: (b.compr / max) * h,
              color: gas ? COLORS.gasHeat : COLORS.compressor
            },
            {
              h: (b.boost / max) * h,
              color: gas ? COLORS.gasDhw : COLORS.booster
            },
            { h: (b.env / max) * h, color: envColor }
          ];
          if (b.solar > 0) {
            stack.push({ h: (b.solar / max) * h, color: COLORS.solar });
          }
          const segs = stack
            .map((s) => ({ ...s, y: (y -= s.h) }))
            .filter((s) => s.h >= 0.5);
          // a 1 px line between the parts, like the cap on the Starts card; cut from the taller one so thin parts stay
          for (let si = 1; si < segs.length; si++) {
            const lo = segs[si - 1]!;
            const up = segs[si]!;
            if (Math.max(lo.h, up.h) < 1.5) continue;
            if (up.h >= lo.h) up.h -= 1;
            else {
              lo.y += 1;
              lo.h -= 1;
            }
          }
          const tappable = onBar && b.ymd !== undefined;
          return (
            <g
              key={b.key}
              opacity={b.gap || b.excluded ? 0.55 : 1}
              style={tappable ? { cursor: 'pointer' } : undefined}
              onClick={tappable ? () => !isFirstTap() && onBar(b) : undefined}
              {...on(i)}
            >
              <rect
                x={x - gap / 2}
                y={0}
                width={barW + gap}
                height={h}
                fill={cursor === i ? 'var(--fill)' : 'transparent'}
              />
              {b.excluded && (
                <rect
                  x={x + 0.5}
                  y={h - 6.5}
                  width={barW - 1}
                  height={6}
                  fill="none"
                  stroke="var(--text-3)"
                  strokeDasharray="2 2"
                  rx={1}
                />
              )}
              {segs.map((s, si) => (
                <rect
                  key={si}
                  x={x}
                  y={s.y}
                  width={barW}
                  height={s.h}
                  fill={s.color}
                  rx={1}
                  stroke={b.gap ? 'var(--text-3)' : undefined}
                  strokeWidth={b.gap ? 1 : undefined}
                  strokeDasharray={b.gap ? '2 2' : undefined}
                />
              ))}
            </g>
          );
        })}
      </svg>
      <div className={`sys-energy-hist-axis${denseCls}`} style={rowPad}>
        {bars.map((b) => (
          <span
            key={b.key}
            className={compact && b.running ? 'running' : undefined}
            style={{ flex: `0 1 ${colW}` }}
            title={
              b.excluded
                ? `${b.label}: ${hiddenLabel}`
                : (b.title ?? (compact ? b.label : undefined))
            }
          >
            {compact ? (dense && b.tiny ? b.tiny : b.short) : b.label}
          </span>
        ))}
      </div>
      {showCops && (
        <div className={`sys-energy-hist-cops${denseCls}`} style={rowPad}>
          {bars.map((b, i) => (
            <span
              key={b.key}
              style={{ flex: `0 1 ${colW}` }}
              title={b.cop !== undefined ? `${metric} ${fmtCop(b.cop, locale)}` : ''}
            >
              {/* too narrow for "3.2" under every bar: every second one, counted from the latest */}
              {b.cop !== undefined && (!thinCops || (n - 1 - i) % 2 === 0)
                ? fmtCop(b.cop, locale)
                : ''}
            </span>
          ))}
        </div>
      )}
      {showTempRow && (
        <div className={`sys-energy-hist-cops temps${denseCls}`} style={rowPad}>
          {bars.map((b) => (
            <span
              key={b.key}
              style={{ flex: `0 1 ${colW}` }}
              title={
                b.tmean !== undefined
                  ? `${outdoorLabel} ${b.tmean.toLocaleString(locale, { maximumFractionDigits: 1 })} °C`
                  : ''
              }
            >
              {b.tmean !== undefined
                ? `${Math.round(b.tmean)}${bars.length > 15 ? '' : '°'}`
                : ''}
            </span>
          ))}
        </div>
      )}
      {read && (
        <p className="sys-bar-readout">
          <b>{read.title ?? read.label}</b>
          {read.excluded ? (
            <span>{hiddenLabel}</span>
          ) : (
            <>
              {read.tmean !== undefined && (
                <span>
                  {read.tmean.toLocaleString(locale, { maximumFractionDigits: 1 })}{' '}
                  °C
                </span>
              )}
              {read.cop !== undefined && (
                <span>
                  {metric} {fmtCop(read.cop, locale)}
                </span>
              )}
            </>
          )}
        </p>
      )}
      {read && (
        <div className="sys-bar-parts">
          {parts.map((p) => (
            <span key={p.id}>
              <i style={{ background: p.color }} />
              <span className="grow">{p.label}</span>
              {read.excluded ? '–' : fmtKwh(read[p.id], locale)}
            </span>
          ))}
        </div>
      )}
      {perHdd !== undefined && (
        <p className="sys-energy-hist-summary" title={hddHint}>
          {perHddLabel(
            perHdd.toLocaleString(locale, {
              minimumFractionDigits: 1,
              maximumFractionDigits: 1
            })
          )}
        </p>
      )}
      {periodCop !== undefined && (
        <p className="sys-energy-hist-summary">
          {weekCopLabel(fmtCop(periodCop, locale))}
        </p>
      )}
    </div>
  );
};

export const EnergyCard = ({
  items,
  to,
  pinned,
  drag
}: {
  items: readonly SysItem[];
  to?: string | undefined;
  pinned?: ReactNode;
  drag?: TileDrag | undefined;
}) => {
  const { LL, locale } = useI18nContext();
  const { me } = useContext(AuthenticatedContext);
  const [tab, setTab] = useState<Tab>('total');
  const [histPeriod, setHistPeriod] = useState<HistPeriod>('day');
  const [dayBar, setDayBar] = useState<HistBar>();

  const { data: history, send: loadHistory } = useRequest(
    (period: EnergyHistoryPeriod = 'day') => {
      // year view is aggregated from months in the browser
      if (period === 'year') return readEnergyHistory('month', 60);
      return readEnergyHistory(period, period === 'day' ? 14 : HISTORY_MONTHS);
    },
    {
      immediate: true,
      force: true
    }
  );
  useInterval(() => void loadHistory(histPeriod), 300000);

  const present = history?.present;
  const gasSrc = useMemo(
    () => findGasSource(items, hasHpCounters(items), present),
    [items, present]
  );

  const available = useMemo(() => {
    const tabs: Tab[] = [];
    (['total', 'heating', 'dhw', 'cooling'] as const).forEach((t) => {
      if (hpValues(items, t)) tabs.push(t);
    });
    if (gasSrc) tabs.push('gas');
    return tabs;
  }, [items, gasSrc]);

  const active: Tab = available.includes(tab) ? tab : (available[0] ?? 'total');
  const isGas = active === 'gas';
  const isCooling = active === 'cooling';
  const hpTab: HpTab = active === 'gas' ? 'total' : active;
  const gasHeat = gasSrc ? (numOf(findItem(items, gasSrc.heat)) ?? 0) : 0;
  const gasDhw = gasSrc ? (numOf(findItem(items, gasSrc.dhw)) ?? 0) : 0;

  const counterIds = history?.counters;
  const histSlots: Slots = useMemo(() => {
    if (!isGas || !gasSrc) return HIST_SLOTS[hpTab];
    const ids = counterIds ?? [];
    return {
      compressor: ids.indexOf(gasSrc.slots[0]),
      booster: ids.indexOf(gasSrc.slots[1]),
      supplied: -1,
      solar: -1
    };
  }, [isGas, gasSrc, hpTab, counterIds]);
  const { compressor = 0, booster = 0 } = hpValues(items, hpTab) ?? {};
  const supplied =
    hpTab === 'total' ? suppliedTotal(items) : hpValues(items, hpTab)?.supplied;
  // environment heat ≈ heat delivered minus electricity in; clamp if the counter already includes the booster
  const environment =
    supplied !== undefined ? Math.max(0, supplied - compressor - booster) : 0;
  const solar = active === 'total' ? (numOf(findItem(items, SOLAR_KEY)) ?? 0) : 0;
  const defrost =
    active === 'total' || active === 'heating'
      ? (numOf(findItem(items, DEFROST_KEY)) ?? 0)
      : 0;
  const showDefrost = supplied !== undefined && supplied > 0 && defrost > 0;
  const consumed = compressor + booster;
  const cop =
    supplied !== undefined && consumed > 0 ? supplied / consumed : undefined;

  const gasSlices: Slice[] = [
    {
      id: 'gasHeat',
      label: LL.SYS_ENERGY_TAB_HEATING(),
      value: gasHeat,
      color: COLORS.gasHeat
    },
    { id: 'gasDhw', label: LL.SYS_DHW(), value: gasDhw, color: COLORS.gasDhw }
  ];

  // cooling: the ring is the cooling supplied, the compressor share is 1/EER (like 1/COP when heating)
  const coolSlices: Slice[] = [
    {
      id: 'compressor',
      label: LL.SYS_ENERGY_COMPRESSOR(),
      value: compressor,
      color: COLORS.compressor
    },
    {
      id: 'cooling',
      label: LL.SYS_ENERGY_SUPPLIED_COOL(),
      value: environment,
      color: COLORS.cooling,
      legend: false
    }
  ];

  const hpSlices: Slice[] = [
    {
      id: 'compressor',
      label: LL.SYS_ENERGY_COMPRESSOR(),
      value: compressor,
      color: COLORS.compressor
    },
    {
      id: 'booster',
      label: LL.SYS_ENERGY_BOOSTER(),
      value: booster,
      color: COLORS.booster
    },
    {
      id: 'environment',
      label: LL.SYS_ENERGY_ENV(),
      value: environment,
      color: COLORS.environment
    },
    {
      id: 'solar',
      label: LL.SYS_ENERGY_SOLAR(),
      value: solar,
      color: COLORS.solar
    }
  ];
  const slices = (isGas ? gasSlices : isCooling ? coolSlices : hpSlices).filter(
    (s) => s.value > 0
  );
  const metric = isCooling ? LL.SYS_ENERGY_EER() : LL.SYS_ENERGY_COP();
  const suppliedLabel =
    active === 'total'
      ? LL.SYS_ENERGY_SUPPLIED()
      : isCooling
        ? LL.SYS_ENERGY_SUPPLIED_COOL()
        : LL.SYS_ENERGY_SUPPLIED_HEAT();

  if (available.length === 0) return null;

  const tabLabel = (t: Tab): string =>
    t === 'total'
      ? LL.SYS_ENERGY_TAB_TOTAL()
      : t === 'heating'
        ? LL.SYS_ENERGY_TAB_HEATING()
        : t === 'gas'
          ? LL.SYS_ENERGY_TAB_GAS()
          : t === 'cooling'
            ? LL.SYS_ENERGY_TAB_COOLING()
            : LL.SYS_DHW();

  const histLabel = (p: HistPeriod): string =>
    p === 'day'
      ? LL.SYS_ENERGY_HISTORY_DAY()
      : p === 'month'
        ? LL.SYS_ENERGY_HISTORY_MONTH()
        : LL.SYS_ENERGY_HISTORY_YEAR();

  const hasHistory = (history?.points?.length ?? 0) > 0;

  const download = () =>
    downloadEnergyHistory()
      .then((saved) => {
        if (!saved) toast.info(LL.SYS_ENERGY_DOWNLOAD_EMPTY());
      })
      .catch((e: unknown) =>
        toast.error(e instanceof Error ? e.message : String(e))
      );

  const dayDate =
    dayBar?.ymd !== undefined
      ? new Date(
          Math.floor(dayBar.ymd / 10000),
          (Math.floor(dayBar.ymd / 100) % 100) - 1,
          dayBar.ymd % 100
        ).toLocaleDateString(locale, {
          day: 'numeric',
          month: 'long',
          year: 'numeric'
        })
      : '';

  const toggleDay = async () => {
    if (dayBar?.ymd === undefined) return;
    await toggleEnergyDay(dayBar.ymd)
      .then(() => {
        setDayBar(undefined);
        void loadHistory(histPeriod);
      })
      .catch((e: unknown) =>
        toast.error(e instanceof Error ? e.message : String(e))
      );
  };

  return (
    <Tile
      icon="speed"
      title={LL.SYS_ENERGY_USE()}
      link={to ? { to, label: LL.SYS_ENERGY() } : undefined}
      pinned={pinned}
      drag={drag}
      summary={
        isGas
          ? fmtKwh(gasHeat + gasDhw, locale)
          : cop !== undefined
            ? `${metric} ${fmtCop(cop, locale)}`
            : undefined
      }
    >
      {available.length > 1 && (
        <div className="sys-energy-tabs">
          <Segmented
            hideLabel
            fullWidth
            label={LL.SYS_ENERGY_USE()}
            options={available.map((t) => ({ value: t, label: tabLabel(t) }))}
            value={active}
            onChange={(v) => setTab(v as Tab)}
          />
        </div>
      )}
      <div className="sys-energy-body">
        <Donut
          slices={slices}
          centre={
            isGas
              ? (gasHeat + gasDhw).toLocaleString(locale, {
                  maximumFractionDigits: 0
                })
              : cop !== undefined
                ? fmtCop(cop, locale)
                : '–'
          }
          centreCap={isGas ? `${LL.SYS_ENERGY_TAB_TOTAL()} kWh` : metric}
        />
        <div className="sys-energy-legend">
          {slices
            .filter((s) => s.legend !== false)
            .map((s) => (
              <div key={s.id} className="sys-energy-leg">
                <span className="swatch" style={{ background: s.color }} />
                <span className="grow" title={s.label}>
                  {s.label}
                </span>
                <span className="val">{fmtKwh(s.value, locale)}</span>
              </div>
            ))}
          {!isGas && supplied !== undefined && (
            <div className="sys-energy-leg total">
              <span className="grow" title={suppliedLabel}>
                {suppliedLabel}
              </span>
              <span className="val">{fmtKwh(supplied, locale)}</span>
            </div>
          )}
          {!isGas && showDefrost && (
            // already contained in the net value above, so no sum and no sign
            <div className="sys-energy-leg sub">
              <span className="grow">
                {LL.SYS_ENERGY_DEFROST()} ({fmtPct(defrost / supplied, locale)})
              </span>
              <span className="val">{fmtKwh(defrost, locale)}</span>
            </div>
          )}
        </div>
      </div>
      <p className="sys-energy-note">
        {LL.SYS_ENERGY_CUMULATIVE()}
        {showDefrost && ` ${LL.SYS_ENERGY_DEFROST_NOTE()}`}
      </p>

      <div className="sys-energy-hist">
        <div className="sys-energy-hist-head">
          <strong>{LL.SYS_ENERGY_HISTORY()}</strong>
          {hasHistory && (
            <IconButton
              icon="download"
              label={LL.SYS_ENERGY_DOWNLOAD()}
              plain
              onClick={() => void download()}
            />
          )}
          <Segmented
            hideLabel
            label={LL.SYS_ENERGY_HISTORY()}
            options={(['day', 'month', 'year'] as const).map((p) => ({
              value: p,
              label: histLabel(p)
            }))}
            value={histPeriod}
            onChange={(v) => {
              const p = v as HistPeriod;
              setHistPeriod(p);
              void loadHistory(p === 'year' ? 'year' : p);
            }}
          />
        </div>
        {hasHistory ? (
          <HistoryChart
            key={histPeriod}
            data={history}
            slots={histSlots}
            gas={isGas}
            period={histPeriod}
            locale={locale}
            todayLabel={LL.SYS_ENERGY_HISTORY_TODAY()}
            hiddenLabel={LL.SYS_ENERGY_DAY_HIDDEN()}
            onBar={me.admin && histPeriod === 'day' ? setDayBar : undefined}
            metric={metric}
            envColor={isCooling ? COLORS.cooling : COLORS.environment}
            cooling={isCooling}
            partLabels={
              isGas
                ? [LL.SYS_ENERGY_TAB_HEATING(), LL.SYS_DHW()]
                : [
                    LL.SYS_ENERGY_COMPRESSOR(),
                    LL.SYS_ENERGY_BOOSTER(),
                    isCooling ? LL.SYS_ENERGY_SUPPLIED_COOL() : LL.SYS_ENERGY_ENV(),
                    LL.SYS_ENERGY_SOLAR()
                  ]
            }
            weekCopLabel={(c) =>
              isCooling
                ? histPeriod === 'day'
                  ? LL.SYS_ENERGY_EER_WEEK(c)
                  : LL.SYS_ENERGY_EER_RANGE(c)
                : histPeriod === 'day'
                  ? LL.SYS_ENERGY_COP_WEEK(c)
                  : LL.SYS_ENERGY_COP_RANGE(c)
            }
            perHddLabel={(k) => LL.SYS_ENERGY_PER_HDD(k)}
            hddHint={LL.SYS_ENERGY_HDD_HINT()}
            outdoorLabel={LL.SYS_OUTDOOR()}
            showTemps={active !== 'dhw' && !isCooling}
          />
        ) : (
          <p className="sys-energy-hist-empty">{LL.SYS_ENERGY_HISTORY_EMPTY()}</p>
        )}
      </div>
      <ConfirmDialog
        open={dayBar !== undefined}
        title={
          dayBar?.excluded ? LL.SYS_ENERGY_SHOW_DAY() : LL.SYS_ENERGY_HIDE_DAY()
        }
        label={
          dayBar?.excluded ? LL.SYS_ENERGY_SHOW_DAY() : LL.SYS_ENERGY_HIDE_DAY()
        }
        icon={dayBar?.excluded ? 'visibility' : 'visibility_off'}
        onConfirm={toggleDay}
        onClose={() => setDayBar(undefined)}
      >
        {dayBar?.excluded
          ? LL.SYS_ENERGY_SHOW_DAY_TEXT(dayDate)
          : LL.SYS_ENERGY_HIDE_DAY_TEXT(dayDate)}
      </ConfirmDialog>
    </Tile>
  );
};
