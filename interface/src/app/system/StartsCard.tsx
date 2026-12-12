import { type ReactNode, useContext, useMemo, useState } from 'react';

import {
  type EnergyHistory,
  type EnergyHistoryPoint,
  readEnergyHistory
} from 'api/app';

import { useRequest } from 'alova/client';
import { Segmented } from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';
import { usePersistState } from 'utils';

import { Tile, type TileDrag } from './Tiles';
import { findItem } from './model';
import type { SysItem } from './model';

// Starts and average run length per day/month from the energy history, for the
// burner of a gas boiler and the compressor of a heat pump. Many short runs
// (short cycling) wear the burner or compressor, so those bars get an amber top and amber minutes.

type Source = 'burner' | 'compressor';
type Period = 'day' | 'month';

const SOURCES: Record<Source, { starts: string; min: string; heatStarts?: string }> =
  {
    burner: { starts: 'burn_starts', min: 'burn_min', heatStarts: 'heat_starts' },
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
  starts: number;
  heatStarts: number;
  /** average run in minutes, when run time is known */
  avg?: number | undefined;
  short: boolean;
  dim: boolean;
}

const at = (v: readonly (number | null)[], idx: number): number =>
  idx >= 0 && typeof v[idx] === 'number' && Number.isFinite(v[idx]) ? v[idx] : 0;

/** Day of the month or short month name; Today keeps its date so it fits a narrow column. */
const fmtLabel = (pt: EnergyHistoryPoint, period: Period, locale: string) => {
  const d = pt.d ?? 0;
  const y = Math.floor(d / 10000);
  const m = Math.floor((d % 10000) / 100);
  if (y < 2000 || m < 1 || m > 12) return String(pt.i ?? '');
  if (period === 'day') return String(d % 100);
  return new Date(y, m - 1, 1)
    .toLocaleDateString(locale, { month: 'short' })
    .replace(/\.$/, '');
};

/** Calendar days a point covers, for the per-day short-cycling threshold. */
const spanDays = (pt: EnergyHistoryPoint, period: Period): number => {
  if (period === 'day') return 1;
  if (pt.t || typeof pt.d !== 'number') return 30;
  return pt.d % 100;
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
  const iStarts = data.counters.indexOf(s.starts);
  const iMin = data.counters.indexOf(s.min);
  const iHeat = s.heatStarts ? data.counters.indexOf(s.heatStarts) : -1;
  if (iStarts < 0) return [];
  const hasMin = data.present?.includes(s.min) ?? false;
  return data.points.map((pt, idx) => {
    const starts = at(pt.v, iStarts);
    const min = at(pt.v, iMin);
    const avg = hasMin && starts > 0 ? min / starts : undefined;
    return {
      key: pt.t ?? String(pt.d ?? idx),
      label: fmtLabel(pt, period, locale),
      title: pt.t === 'today' ? todayLabel : fmtLabel(pt, period, locale),
      running: !!pt.t,
      starts,
      heatStarts: Math.min(starts, at(pt.v, iHeat)),
      avg,
      short:
        avg !== undefined &&
        avg < shortMin &&
        starts >= MIN_STARTS_PER_DAY * spanDays(pt, period),
      dim: !!pt.g || !!pt.x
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
    (p: Period = 'day') => readEnergyHistory(p, p === 'day' ? 14 : 24),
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

  const completed = bars.filter((b) => !b.running && !b.dim);
  const recent = period === 'day' ? completed.slice(-7) : completed;
  const sumStarts = recent.reduce((s, b) => s + b.starts, 0);
  const sumMin = recent.reduce((s, b) => s + (b.avg ?? 0) * b.starts, 0);
  const withMin = recent.some((b) => b.avg !== undefined);
  const today = bars.find((b) => b.running && period === 'day');
  const anyShort = bars.some((b) => b.short);
  const split = active === 'burner' && bars.some((b) => b.heatStarts > 0);

  const max = Math.max(1, ...bars.map((b) => b.starts));
  const h = 72;
  const gap = 3;
  const n = Math.max(1, bars.length);
  const cols = Math.max(MIN_COLS, n);
  const barW = Math.max(4, Math.min(18, (280 - gap * (cols - 1)) / cols));
  const width = cols * barW + (cols - 1) * gap;
  const x0 = (cols - n) * (barW + gap);
  const colW = `${(barW / (width - x0)) * 100}%`;
  const rowPad = x0 > 0 ? { paddingLeft: `${(x0 / width) * 100}%` } : undefined;

  const summaryText =
    recent.length === 0
      ? undefined
      : withMin && sumStarts > 0
        ? (period === 'day' ? LL.SYS_STARTS_WEEK : LL.SYS_STARTS_RANGE)(
            sumStarts.toLocaleString(locale),
            fmtMin(sumMin / sumStarts, locale)
          )
        : (period === 'day' ? LL.SYS_STARTS_WEEK_COUNT : LL.SYS_STARTS_RANGE_COUNT)(
            sumStarts.toLocaleString(locale)
          );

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
        today ? LL.SYS_STARTS_TODAY(today.starts.toLocaleString(locale)) : undefined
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
              const total = (b.starts / max) * h;
              const heat = split ? (b.heatStarts / max) * h : 0;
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
          <div className="sys-energy-hist-axis" style={rowPad}>
            {bars.map((b) => (
              <span
                key={b.key}
                className={b.running ? 'running' : undefined}
                style={{ flex: `0 1 ${colW}` }}
                title={LL.SYS_STARTS_BAR(b.title, b.starts.toLocaleString(locale))}
              >
                {b.label}
              </span>
            ))}
          </div>
          {withMin && (
            <div className="sys-energy-hist-cops" style={rowPad}>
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
                  {b.avg !== undefined ? fmtMin(b.avg, locale) : ''}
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
          {withMin && (
            <p className={anyShort ? 'sys-starts-note warn' : 'sys-starts-note'}>
              {LL.SYS_STARTS_SHORT(String(shortMin))}
            </p>
          )}
        </div>
      )}
    </Tile>
  );
};
