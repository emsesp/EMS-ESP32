import { type ReactNode, useContext, useMemo, useState } from 'react';

import {
  type EnergyHistory,
  type EnergyHistoryPoint,
  HISTORY_MONTHS,
  readEnergyHistory
} from 'api/app';

import { useRequest } from 'alova/client';
import { Segmented } from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';
import { usePersistState } from 'utils';

import { MAX_ROOMY_COLS } from './EnergyCard';
import { Tile, type TileDrag } from './Tiles';
import { findItem } from './model';
import type { SysItem } from './model';

// Run time and starts per day/month from the energy history, for the burner of a
// gas boiler and the compressor of a heat pump. The bar is the run time (full = ran
// the whole period), so a heat pump that runs through shows up; the row below has the
// starts. Many short runs (short cycling) wear the burner or compressor, so those bars
// get an amber top and amber starts.

type Source = 'burner' | 'compressor';
type Period = 'day' | 'month';

const SOURCES: Record<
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

/** Average run (minutes) below which a bar counts as short cycling. */
export type ShortLimits = Record<Source, number>;

const DEFAULT_LIMITS: ShortLimits = { burner: 5, compressor: 10 };

export const SHORT_LIMIT_OPTIONS = [2, 3, 4, 5, 6, 8, 10, 12, 15, 20] as const;

const validLimit = (v: unknown, fallback: number): number =>
  typeof v === 'number' && v > 0 && v <= 60 ? v : fallback;

/** Short-cycling limits of the signed-in user, kept in this browser like the card order. */
export const useShortLimits = (): [ShortLimits, (l: ShortLimits) => void] => {
  const { me } = useContext(AuthenticatedContext);
  const [stored, setStored] = usePersistState<Partial<ShortLimits>>(
    {},
    `starts-limits:${me.username}`
  );
  const limits = useMemo(
    () => ({
      burner: validLimit(stored.burner, DEFAULT_LIMITS.burner),
      compressor: validLimit(stored.compressor, DEFAULT_LIMITS.compressor)
    }),
    [stored]
  );
  return [limits, setStored];
};

/** A few short runs a day (e.g. a hot water top-up) aren't short cycling. */
const MIN_STARTS_PER_DAY = 3;

const MIN_COLS = 7;

/** Narrowest column (viewBox units) that still fits a start count under the bar;
 * a narrower chart has the starts in the tooltip and the summary only. */
const MIN_NUM_W = 12;

const COLORS = {
  heat: '#ff8a65',
  dhw: '#4fc3f7',
  compressor: 'var(--primary)',
  short: 'var(--warning)'
} as const;

const positive = (item: SysItem | undefined): boolean => {
  const v = item?.dv.v;
  return typeof v === 'number' ? v > 0 : Number(v) > 0;
};

/** Sources with live start counters. A heat pump boiler has no burner. */
const liveSources = (items: readonly SysItem[]): Source[] => {
  const comp =
    positive(findItem(items, 'boiler:totalcompstarts')) ||
    positive(findItem(items, 'heatpump:heatingstarts'));
  const burner =
    !findItem(items, 'boiler:totalcompstarts') &&
    positive(findItem(items, 'boiler:burnstarts'));
  return [
    ...(burner ? (['burner'] as const) : []),
    ...(comp ? (['compressor'] as const) : [])
  ];
};

export const hasStarts = (items: readonly SysItem[]): boolean =>
  liveSources(items).length > 0;

interface Bar {
  key: string;
  label: string;
  /** tooltip: Today, or the label */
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

/** Calendar days a point covers: from the previous sample to its own date
 * (a gap of several days, a month so far, a month that starts mid-month). */
const spanDays = (pt: EnergyHistoryPoint, period: Period): number => {
  const from = ymdDate(pt.p);
  const to = ymdDate(pt.d);
  if (from && to) {
    const days = Math.round((to.getTime() - from.getTime()) / 86400000);
    if (days > 0) return days;
  }
  if (period === 'day') return 1;
  return pt.d ? pt.d % 100 || 30 : 30;
};

const toBars = (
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
      title: pt.t === 'today' ? todayLabel : fmtLabel(pt, period, locale),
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

const fmtMin = (n: number, locale: string): string =>
  n.toLocaleString(locale, { maximumFractionDigits: n < 10 ? 1 : 0 });

export const StartsCard = ({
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
  const [source, setSource] = useState<Source>();
  const [period, setPeriod] = useState<Period>('day');
  const [limits] = useShortLimits();

  const { data: history, send: load } = useRequest(
    (p: Period = 'day') => readEnergyHistory(p, p === 'day' ? 14 : HISTORY_MONTHS),
    { immediate: true, force: true }
  );

  // live counters, plus anything the history has recorded (e.g. a module that went offline)
  const sources = useMemo(() => {
    const live = liveSources(items);
    const present = history?.present ?? [];
    return (['burner', 'compressor'] as const).filter(
      (s) => live.includes(s) || present.includes(SOURCES[s].starts)
    );
  }, [items, history?.present]);

  const active: Source | undefined =
    source && sources.includes(source) ? source : sources[0];

  const shortMin = active ? limits[active] : 0;
  const bars = useMemo(
    () =>
      active
        ? toBars(
            history,
            active,
            shortMin,
            period,
            locale,
            LL.SYS_ENERGY_HISTORY_TODAY()
          )
        : [],
    [history, active, shortMin, period, locale, LL]
  );

  if (!active) return null;

  const hasMin = bars.some((b) => b.min !== null);
  const completed = bars.filter((b) => !b.running && !b.dim);
  // the last 7 calendar days, of those only the ones with data
  const recent = (period === 'day' ? completed.slice(-7) : completed).filter(
    (b) => !b.noData && b.starts !== null
  );
  const sumStarts = recent.reduce((s, b) => s + (b.starts ?? 0), 0);
  const sumMin = recent.reduce((s, b) => s + (b.min ?? 0), 0);
  const today = bars.find((b) => b.running && period === 'day');
  const anyShort = bars.some((b) => b.short);
  const split = active === 'burner' && bars.some((b) => b.heat > 0);

  const h = 72;
  const gap = 3;
  const n = Math.max(1, bars.length);
  const cols = Math.max(MIN_COLS, n);
  const barW = Math.max(4, Math.min(18, (280 - gap * (cols - 1)) / cols));
  const width = cols * barW + (cols - 1) * gap;
  const x0 = (cols - n) * (barW + gap);
  const colW = `${(barW / (width - x0)) * 100}%`;
  const rowPad = x0 > 0 ? { paddingLeft: `${(x0 / width) * 100}%` } : undefined;
  const denseCls = bars.length > MAX_ROOMY_COLS ? ' dense' : '';
  // the starts row, and the note that explains it, when the columns are wide enough
  const showNums = hasMin && barW >= MIN_NUM_W;

  const hours = (min: number) => fmtMin(min / 60, locale);
  const startsText = (b: Bar) =>
    b.starts === null ? '–' : b.starts.toLocaleString(locale);
  const barTitle = (b: Bar) =>
    b.noData
      ? LL.SYS_STARTS_NO_DATA(b.title)
      : hasMin
        ? LL.SYS_STARTS_BAR(b.title, hours(b.min ?? 0), startsText(b))
        : `${b.title}: ${LL.SYS_STARTS_RANGE_COUNT(startsText(b))}`;

  const avgAll = sumStarts > 0 ? fmtMin(sumMin / sumStarts, locale) : '';
  const startsAll = sumStarts.toLocaleString(locale);
  const summaryText =
    recent.length === 0
      ? undefined
      : !hasMin
        ? (period === 'day' ? LL.SYS_STARTS_WEEK_COUNT : LL.SYS_STARTS_RANGE_COUNT)(
            startsAll
          )
        : period === 'day'
          ? sumStarts > 0
            ? LL.SYS_STARTS_RUN_DAYS_AVG(
                recent.length,
                hours(sumMin),
                startsAll,
                avgAll
              )
            : LL.SYS_STARTS_RUN_DAYS(recent.length, hours(sumMin), startsAll)
          : sumStarts > 0
            ? LL.SYS_STARTS_RUN_AVG(hours(sumMin), startsAll, avgAll)
            : LL.SYS_STARTS_RUN(hours(sumMin), startsAll);

  return (
    <Tile
      icon="restart_alt"
      title={LL.SYS_STARTS()}
      link={
        to
          ? {
              to,
              label:
                items.find((i) => i.menu === 'boiler')?.typeName ??
                LL.SYS_GROUP_HEATING()
            }
          : undefined
      }
      pinned={pinned}
      drag={drag}
      summary={
        today && today.starts !== null
          ? LL.SYS_STARTS_TODAY(today.starts.toLocaleString(locale))
          : undefined
      }
    >
      <div className="sys-energy-hist-head">
        {sources.length > 1 ? (
          <Segmented
            hideLabel
            label={LL.SYS_STARTS()}
            options={sources.map((s) => ({
              value: s,
              label:
                s === 'burner' ? LL.SYS_STARTS_BURNER() : LL.SYS_ENERGY_COMPRESSOR()
            }))}
            value={active}
            onChange={(v) => setSource(v as Source)}
          />
        ) : (
          <strong>
            {active === 'burner'
              ? LL.SYS_STARTS_BURNER()
              : LL.SYS_ENERGY_COMPRESSOR()}
          </strong>
        )}
        <Segmented
          hideLabel
          label={LL.SYS_ENERGY_HISTORY()}
          options={[
            { value: 'day', label: LL.SYS_ENERGY_HISTORY_DAY() },
            { value: 'month', label: LL.SYS_ENERGY_HISTORY_MONTH() }
          ]}
          value={period}
          onChange={(v) => {
            setPeriod(v as Period);
            void load(v as Period);
          }}
        />
      </div>
      {bars.length === 0 ? (
        <p className="sys-energy-hist-empty">{LL.SYS_STARTS_EMPTY()}</p>
      ) : (
        <div className="sys-energy-hist-chart" role="img" aria-hidden>
          <svg
            viewBox={`0 0 ${width} ${h}`}
            width="100%"
            height={h}
            preserveAspectRatio="none"
          >
            {bars.map((b, i) => {
              const x = x0 + i * (barW + gap);
              const total = b.frac * h;
              const heat = split ? total * b.heat : 0;
              const base = active === 'burner' ? COLORS.dhw : COLORS.compressor;
              return (
                <g key={b.key} opacity={b.dim ? 0.55 : 1}>
                  {total >= 0.5 && (
                    <rect
                      x={x}
                      y={h - total}
                      width={barW}
                      height={total}
                      fill={base}
                      rx={1}
                    />
                  )}
                  {heat >= 0.5 && (
                    <rect
                      x={x}
                      y={h - heat}
                      width={barW}
                      height={heat}
                      fill={COLORS.heat}
                      rx={1}
                    />
                  )}
                  {/* short cycling: an amber cap, so the heating / hot water split stays visible */}
                  {b.short && total >= 0.5 && (
                    <rect
                      x={x}
                      y={h - total}
                      width={barW}
                      height={Math.min(total, 4)}
                      fill={COLORS.short}
                      rx={1}
                    />
                  )}
                </g>
              );
            })}
          </svg>
          <div className={`sys-energy-hist-axis${denseCls}`} style={rowPad}>
            {bars.map((b) => (
              <span
                key={b.key}
                className={b.running ? 'running' : undefined}
                style={{ flex: `0 1 ${colW}` }}
                title={barTitle(b)}
              >
                {b.label}
              </span>
            ))}
          </div>
          {showNums && (
            <div className={`sys-energy-hist-cops${denseCls}`} style={rowPad}>
              {bars.map((b) => (
                <span
                  key={b.key}
                  className={b.short ? 'short' : undefined}
                  style={{ flex: `0 1 ${colW}` }}
                  title={
                    b.avg !== undefined
                      ? LL.SYS_STARTS_AVG(fmtMin(b.avg, locale))
                      : ''
                  }
                >
                  {startsText(b)}
                </span>
              ))}
            </div>
          )}
          {split && (
            <div className="sys-starts-legend">
              <span>
                <i style={{ background: COLORS.heat }} />
                {LL.SYS_ENERGY_TAB_HEATING()}
              </span>
              <span>
                <i style={{ background: COLORS.dhw }} />
                {LL.SYS_DHW()}
              </span>
            </div>
          )}
          {summaryText && <p className="sys-energy-hist-summary">{summaryText}</p>}
          {showNums && (
            <p className={anyShort ? 'sys-starts-note warn' : 'sys-starts-note'}>
              {LL.SYS_STARTS_SHORT(String(shortMin))}
            </p>
          )}
        </div>
      )}
    </Tile>
  );
};
