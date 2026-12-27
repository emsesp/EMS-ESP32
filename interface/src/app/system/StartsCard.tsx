import { type ReactNode, useContext, useMemo, useState } from 'react';

import { HISTORY_MONTHS, readEnergyHistory } from 'api/app';

import { useRequest } from 'alova/client';
import { Segmented } from 'components/ui';
import { AuthenticatedContext } from 'contexts/authentication';
import { useI18nContext } from 'i18n/i18n-react';
import { useInterval, usePersistState } from 'utils';

import { MAX_ROOMY_COLS } from './EnergyCard';
import { Tile, type TileDrag } from './Tiles';
import { findItem } from './model';
import type { SysItem } from './model';
import { type Bar, type Period, SOURCES, type Source, toBars } from './starts';
import { useBarCursor } from './useBarCursor';

// Run time and starts per day/month for the burner or the compressor (bars: ./starts).
// Many short runs (short cycling) wear the burner or compressor, so those bars get an
// amber top and amber starts.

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

const MIN_COLS = 7;
/** px above the tallest bar for the short-cycling cap */
const CAP = 4;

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
  const { cursor, setCursor, on } = useBarCursor();

  const { data: history, send: load } = useRequest(
    (p: Period = 'day') => readEnergyHistory(p, p === 'day' ? 14 : HISTORY_MONTHS),
    { immediate: true, force: true }
  );
  useInterval(() => void load(period), 300000);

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
  // the starts row, and the note that explains it, when there is a run time bar
  const showNums = hasMin;

  const hours = (min: number) => fmtMin(min / 60, locale);
  const startsText = (b: Bar) =>
    b.starts === null ? '–' : b.starts.toLocaleString(locale);
  // heating / hot water run minutes, as the hot water part of a bar is often only a few px
  const splitText = (b: Bar) => {
    if (!split || !b.min) return '';
    const heat = Math.round(b.min * b.heat);
    return `\n${LL.SYS_ENERGY_TAB_HEATING()}: ${heat.toLocaleString(locale)} min, ${LL.SYS_DHW()}: ${(b.min - heat).toLocaleString(locale)} min`;
  };
  const barTitle = (b: Bar) =>
    b.noData
      ? LL.SYS_STARTS_NO_DATA(b.title)
      : hasMin
        ? LL.SYS_STARTS_BAR(b.title, hours(b.min ?? 0), startsText(b)) + splitText(b)
        : `${b.title}: ${LL.SYS_STARTS_RANGE_COUNT(startsText(b))}`;

  // the values under the chart: of the chosen bar, else of the latest one
  const read = bars[cursor ?? n - 1] ?? bars[n - 1];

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
            setCursor(null);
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
              // short cycling: an amber cap above the bar, so it never hides the hot water part on top
              const total = b.frac * (h - CAP);
              const heat = split ? total * b.heat : 0;
              const base = active === 'burner' ? COLORS.dhw : COLORS.compressor;
              return (
                <g key={b.key} opacity={b.dim ? 0.55 : 1} {...on(i)}>
                  <rect
                    x={x - gap / 2}
                    y={0}
                    width={barW + gap}
                    height={h}
                    fill={cursor === i ? 'var(--fill)' : 'transparent'}
                  />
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
                  {b.short && total >= 0.5 && (
                    <rect
                      x={x}
                      y={h - total - CAP}
                      width={barW}
                      height={CAP - 1}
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
          {read && (
            // a burner has two lines, also on a day it didn't run, so the card keeps its height
            <p
              className="sys-bar-readout"
              style={split ? { minHeight: '3em' } : undefined}
            >
              {barTitle(read)}
            </p>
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
