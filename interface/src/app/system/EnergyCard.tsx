import { type ReactNode, useMemo, useState } from 'react';

import {
  type EnergyHistory,
  type EnergyHistoryPeriod,
  readEnergyHistory
} from 'api/app';

import { useRequest } from 'alova/client';
import { Segmented } from 'components/ui';
import { useI18nContext } from 'i18n/i18n-react';

import { Tile, type TileDrag } from './Tiles';
import { findItem } from './model';
import type { SysItem } from './model';

// Heat-pump energy breakdown (MyBuderus-style donut): compressor, booster, environment
// and solar kWh, with COP in the centre. Values are the lifetime counters from the boiler.
// Below the donut: local day/month history bars from /rest/energyHistory.

type Tab = 'total' | 'heating' | 'dhw';
type HistPeriod = 'day' | 'month' | 'year';

const KEYS: Record<Tab, { compressor: string; booster: string; supplied: string }> =
  {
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
    }
  };

// indices into EnergyHistory.counters / point.v (must match firmware SLOT_ID order)
const HIST_SLOTS: Record<
  Tab,
  { compressor: number; booster: number; supplied: number; solar: number }
> = {
  total: { compressor: 0, booster: 1, supplied: 2, solar: 9 },
  heating: { compressor: 3, booster: 4, supplied: 5, solar: -1 },
  dhw: { compressor: 6, booster: 7, supplied: 8, solar: -1 }
};

const SOLAR_KEY = 'solar:energytotal';

const COLORS = {
  compressor: 'var(--primary)',
  booster: 'var(--warning)',
  environment: '#81c784',
  solar: '#ffd54f'
} as const;

const numOf = (item: SysItem | undefined): number | undefined => {
  if (!item) return undefined;
  const v = item.dv.v;
  if (typeof v === 'number' && Number.isFinite(v)) return v;
  if (typeof v === 'string') {
    const n = Number(v.replace(',', '.'));
    return Number.isFinite(n) ? n : undefined;
  }
  return undefined;
};

const fmtKwh = (n: number, locale: string): string =>
  `${n.toLocaleString(locale, { maximumFractionDigits: 0 })} kWh`;

const fmtCop = (n: number, locale: string): string =>
  n.toLocaleString(locale, { minimumFractionDigits: 1, maximumFractionDigits: 2 });

const valAt = (v: number[] | undefined, idx: number): number =>
  idx >= 0 && v && typeof v[idx] === 'number' && Number.isFinite(v[idx])
    ? (v[idx])
    : 0;

interface Slice {
  id: keyof typeof COLORS;
  label: string;
  value: number;
  color: string;
}

// true when the system reports at least one of the counters the donut needs
export const hasEnergyBreakdown = (items: readonly SysItem[]): boolean =>
  !!(
    findItem(items, KEYS.total.compressor) ??
    findItem(items, KEYS.total.supplied) ??
    findItem(items, KEYS.heating.compressor) ??
    findItem(items, KEYS.dhw.compressor)
  );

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
  let offset = 0;
  return (
    <div className="sys-donut">
      <svg viewBox={`0 0 ${size} ${size}`} width={size} height={size} aria-hidden>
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
            const el = (
              <circle
                key={s.id}
                cx={size / 2}
                cy={size / 2}
                r={r}
                fill="none"
                stroke={s.color}
                strokeWidth={stroke}
                strokeDasharray={`${len} ${c - len}`}
                strokeDashoffset={-offset}
                transform={`rotate(-90 ${size / 2} ${size / 2})`}
              />
            );
            offset += len;
            return el;
          })}
      </svg>
      <div className="sys-donut-centre">
        <strong>{centre}</strong>
        <span>{centreCap}</span>
      </div>
    </div>
  );
};

const HistoryChart = ({
  data,
  tab,
  period,
  locale,
  todayLabel
}: {
  data: EnergyHistory | undefined;
  tab: Tab;
  period: HistPeriod;
  locale: string;
  todayLabel: string;
}) => {
  const slots = HIST_SLOTS[tab];
  const points = data?.points ?? [];
  // day view: last 14 bars; month/year: all available
  const shown = period === 'day' && points.length > 14 ? points.slice(-14) : points;

  const bars = shown.map((pt, idx) => {
    const compr = valAt(pt.v, slots.compressor);
    const boost = valAt(pt.v, slots.booster);
    const supp = valAt(pt.v, slots.supplied);
    const solar = slots.solar >= 0 ? valAt(pt.v, slots.solar) : 0;
    const env = Math.max(0, supp - compr - boost);
    const elec = compr + boost;
    return {
      key: pt.t === 'today' ? 'today' : String(pt.i ?? idx),
      label: pt.t === 'today' ? todayLabel : String(pt.i ?? idx + 1),
      compr,
      boost,
      env,
      solar,
      elec,
      cop: pt.cop
    };
  });

  const max = Math.max(1, ...bars.map((b) => b.elec + b.env + b.solar));
  const h = 88;
  const gap = 3;
  const n = Math.max(1, bars.length);
  const barW = Math.max(4, Math.min(18, (280 - gap * (n - 1)) / n));
  const width = n * barW + (n - 1) * gap;

  return (
    <div className="sys-energy-hist-chart" role="img" aria-hidden>
      <svg
        viewBox={`0 0 ${width} ${h}`}
        width="100%"
        height={h}
        preserveAspectRatio="none"
      >
        {bars.map((b, i) => {
          const x = i * (barW + gap);
          let y = h;
          const stack: { h: number; color: string }[] = [
            { h: (b.compr / max) * h, color: COLORS.compressor },
            { h: (b.boost / max) * h, color: COLORS.booster },
            { h: (b.env / max) * h, color: COLORS.environment }
          ];
          if (b.solar > 0) {
            stack.push({ h: (b.solar / max) * h, color: COLORS.solar });
          }
          return (
            <g key={b.key}>
              {stack.map((s, si) => {
                y -= s.h;
                if (s.h < 0.5) return null;
                return (
                  <rect
                    key={si}
                    x={x}
                    y={y}
                    width={barW}
                    height={s.h}
                    fill={s.color}
                    rx={1}
                  />
                );
              })}
            </g>
          );
        })}
      </svg>
      <div className="sys-energy-hist-axis">
        {bars.map((b) => (
          <span key={b.key} style={{ width: barW, flex: `0 0 ${barW}px` }}>
            {b.label}
          </span>
        ))}
      </div>
      {bars.some((b) => b.cop !== undefined) && (
        <div className="sys-energy-hist-cops">
          {bars.map((b) => (
            <span
              key={b.key}
              title={b.cop !== undefined ? `COP ${fmtCop(b.cop, locale)}` : ''}
            >
              {b.cop !== undefined ? fmtCop(b.cop, locale) : ''}
            </span>
          ))}
        </div>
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
  const [tab, setTab] = useState<Tab>('total');
  const [histPeriod, setHistPeriod] = useState<HistPeriod>('day');

  const { data: history, send: loadHistory } = useRequest(
    (period: EnergyHistoryPeriod = 'day') => readEnergyHistory(period),
    {
      immediate: true,
      force: true
    }
  );

  const available = useMemo(() => {
    const tabs: Tab[] = [];
    (['total', 'heating', 'dhw'] as const).forEach((t) => {
      const k = KEYS[t];
      if (
        findItem(items, k.compressor) ??
        findItem(items, k.booster) ??
        findItem(items, k.supplied)
      ) {
        tabs.push(t);
      }
    });
    return tabs;
  }, [items]);

  const active: Tab = available.includes(tab) ? tab : (available[0] ?? 'total');
  const keys = KEYS[active];
  const compressor = numOf(findItem(items, keys.compressor)) ?? 0;
  const booster = numOf(findItem(items, keys.booster)) ?? 0;
  const supplied = numOf(findItem(items, keys.supplied));
  // environment heat ≈ heat delivered minus electricity in; clamp if the counter already includes the booster
  const environment =
    supplied !== undefined ? Math.max(0, supplied - compressor - booster) : 0;
  const solar = active === 'total' ? (numOf(findItem(items, SOLAR_KEY)) ?? 0) : 0;
  const consumed = compressor + booster;
  const cop =
    supplied !== undefined && consumed > 0 ? supplied / consumed : undefined;

  const slices = (
    [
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
    ] satisfies Slice[]
  ).filter((s) => s.value > 0);

  if (available.length === 0) return null;

  const tabLabel = (t: Tab): string =>
    t === 'total'
      ? LL.SYS_ENERGY_TAB_TOTAL()
      : t === 'heating'
        ? LL.SYS_ENERGY_TAB_HEATING()
        : LL.SYS_DHW();

  const histLabel = (p: HistPeriod): string =>
    p === 'day'
      ? LL.SYS_ENERGY_HISTORY_DAY()
      : p === 'month'
        ? LL.SYS_ENERGY_HISTORY_MONTH()
        : LL.SYS_ENERGY_HISTORY_YEAR();

  const hasHistory = (history?.points?.length ?? 0) > 0;

  return (
    <Tile
      icon="speed"
      title={LL.SYS_ENERGY_USE()}
      link={to ? { to, label: LL.SYS_ENERGY() } : undefined}
      pinned={pinned}
      drag={drag}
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
          centre={cop !== undefined ? fmtCop(cop, locale) : '–'}
          centreCap={LL.SYS_ENERGY_COP()}
        />
        <div className="sys-energy-legend">
          {slices.map((s) => (
            <div key={s.id} className="sys-energy-leg">
              <span className="swatch" style={{ background: s.color }} />
              <span className="grow">{s.label}</span>
              <span className="val">{fmtKwh(s.value, locale)}</span>
            </div>
          ))}
          {supplied !== undefined && (
            <div className="sys-energy-leg total">
              <span className="grow">{LL.SYS_ENERGY_SUPPLIED()}</span>
              <span className="val">{fmtKwh(supplied, locale)}</span>
            </div>
          )}
        </div>
      </div>
      <p className="sys-energy-note">{LL.SYS_ENERGY_CUMULATIVE()}</p>

      <div className="sys-energy-hist">
        <div className="sys-energy-hist-head">
          <strong>{LL.SYS_ENERGY_HISTORY()}</strong>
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
              void loadHistory(p);
            }}
          />
        </div>
        {hasHistory ? (
          <HistoryChart
            data={history}
            tab={active}
            period={histPeriod}
            locale={locale}
            todayLabel={LL.SYS_ENERGY_HISTORY_TODAY()}
          />
        ) : (
          <p className="sys-energy-hist-empty">{LL.SYS_ENERGY_HISTORY_EMPTY()}</p>
        )}
      </div>
    </Tile>
  );
};
