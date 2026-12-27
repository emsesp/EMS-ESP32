import { useEffect, useMemo } from 'react';

import { readHeatDays } from 'api/app';

import { useRequest } from 'alova/client';
import { DeviceValueUOM } from 'app/main/types';
import { useI18nContext } from 'i18n/i18n-react';
import { useInterval } from 'utils';

import { Tile, type TileDrag } from './Tiles';
import { fromC, tempOf } from './heatcurve';
import { MIN_DAYS, MIN_SPAN, heatLoss, powerAt } from './heatloss';
import type { HeatLoss } from './heatloss';
import { findItem } from './model';
import type { SysItem } from './model';
import { useBarCursor } from './useBarCursor';

// How much heat the house loses, worked out from the stored days (see heatloss.ts): one dot per
// heating day and the line through them.

const W = 300;
const H = 160;
const PAD_L = 26;
const PAD_B = 16;
const PAD_T = 18; // room for the y-axis title
const PAD_R = 6;

export type HouseLoss = HeatLoss & { gas: boolean }; // gas: from the gas used

/** Undefined while loading, without a heat counter and on boards that keep no outdoor temperatures. */
export const useHeatLoss = (enabled = true): HouseLoss | undefined => {
  const { data, send } = useRequest(readHeatDays, { immediate: false, force: true });
  const load = () => {
    if (enabled) void send().catch(() => undefined); // no card then
  };
  // not load: useRequest returns a new send on every render, so this would request in a loop
  useEffect(load, [enabled]);
  useInterval(load, 300000);
  return useMemo(
    () =>
      data?.sources?.length
        ? { ...heatLoss(data), gas: data.sources.includes('gas_heat') }
        : undefined,
    [data]
  );
};

export const HeatLossCard = ({
  items,
  result,
  to,
  drag
}: {
  items: readonly SysItem[];
  result: HouseLoss | undefined;
  to?: string | undefined;
  drag?: TileDrag | undefined;
}) => {
  const { LL, locale } = useI18nContext();
  const { cursor, on } = useBarCursor();
  if (!result) return null;

  const { days, span, coldest, mildest, fit, scattered, gas } = result;
  const fahrenheit = items.some((i) => i.dv.u === DeviceValueUOM.FAHRENHEIT);
  const deg = (c: number) => Math.round(fromC(c, fahrenheit));
  const unit = fahrenheit ? '°F' : '°C';
  const kw = (watt: number) =>
    `${(watt / 1000).toLocaleString(locale, { minimumFractionDigits: 1, maximumFractionDigits: 1 })} kW`;

  // the design outdoor temperature set in the thermostat, else the coldest day so far
  const design = tempOf(findItem(items, 'thermostat:minexttemp')) ?? coldest;
  const summer = findItem(items, 'thermostat:hc/summertemp');
  const summerC = tempOf(summer);

  const tMin = Math.floor(Math.min(coldest, design) / 5) * 5;
  const tMax = Math.max(20, Math.ceil((fit?.limit ?? 0) / 5) * 5);
  // under the chart: the heating power at the cursor, without a cursor at the design temperature
  const at = cursor === null ? design : tMin + cursor;
  const top = Math.max(...days.map((d) => d.w), fit ? powerAt(fit, tMin) : 0);
  const step = [500, 1000, 2000, 5000, 10000].find((s) => top / s <= 5) ?? 20000;
  const yMax = Math.ceil(top / step) * step;
  const x = (t: number) =>
    PAD_L + ((t - tMin) / (tMax - tMin)) * (W - PAD_L - PAD_R);
  const y = (w: number) => PAD_T + (1 - w / yMax) * (H - PAD_T - PAD_B);
  const line = (a: number, b: number) =>
    fit && `M${x(a)},${y(powerAt(fit, a))}L${x(b)},${y(powerAt(fit, b))}`;
  const ticks = (first: number, last: number, by: number) =>
    Array.from(
      { length: Math.floor((last - first) / by) + 1 },
      (_, i) => first + i * by
    );

  return (
    <Tile
      icon="monitoring"
      title={LL.SYS_LOSS()}
      link={to ? { to, label: LL.SYS_ENERGY() } : undefined}
      drag={drag}
      summary={fit ? `${Math.round(fit.loss)} W/K` : undefined}
    >
      {fit && (
        <div className="sys-kv">
          <span>{LL.SYS_LOSS_RATE()}</span>
          <span>{Math.round(fit.loss)} W/K</span>
          <span>{LL.SYS_LOSS_LIMIT()}</span>
          <span>
            {deg(fit.limit)} {unit}
          </span>
          {summer && summerC !== undefined && (
            <>
              <span>{summer.label}</span>
              <span>
                {deg(summerC)} {unit}
              </span>
            </>
          )}
        </div>
      )}
      {days.length > 0 && (
        <div className="sys-curve" role="img" aria-label={LL.SYS_LOSS()}>
          <svg viewBox={`0 0 ${W} ${H}`} width="100%">
            <text className="sys-curve-label" x={2} y={10}>
              kW
            </text>
            {ticks(0, yMax, step).map((w) => (
              <g key={w}>
                <line
                  className="sys-curve-grid"
                  x1={PAD_L}
                  x2={W - PAD_R}
                  y1={y(w)}
                  y2={y(w)}
                />
                <text
                  className="sys-curve-label"
                  x={PAD_L - 4}
                  y={y(w) + 3}
                  textAnchor="end"
                >
                  {(w / 1000).toLocaleString(locale)}
                </text>
              </g>
            ))}
            {ticks(tMin, tMax, 5).map((t) => (
              <text
                key={t}
                className="sys-curve-label"
                x={x(t)}
                y={H - 3}
                textAnchor="middle"
              >
                {deg(t)}
              </text>
            ))}
            {/* the plot area, so that the columns of the cursor are degrees */}
            <g {...on(tMax - tMin + 1)}>
              <rect
                x={PAD_L}
                y={PAD_T}
                width={W - PAD_L - PAD_R}
                height={H - PAD_T - PAD_B}
                fill="transparent"
              />
              {days.map((d, i) => (
                <circle
                  key={i}
                  className="sys-loss-day"
                  cx={x(d.t)}
                  cy={y(d.w)}
                  r={2}
                />
              ))}
              {fit && (
                <>
                  {/* dashed where no day was measured */}
                  <path
                    className="sys-curve-line estimate"
                    d={line(tMin, coldest)}
                  />
                  <path className="sys-curve-line" d={line(coldest, mildest)} />
                  {fit.limit > mildest && (
                    <path
                      className="sys-curve-line estimate"
                      d={line(mildest, fit.limit)}
                    />
                  )}
                </>
              )}
              {fit && cursor !== null && (
                <line
                  x1={x(at)}
                  x2={x(at)}
                  y1={PAD_T}
                  y2={H - PAD_B}
                  stroke="var(--text-3)"
                />
              )}
            </g>
          </svg>
          <div className="sys-curve-axis">
            <span>
              {LL.SYS_OUTDOOR()} {unit}
            </span>
          </div>
        </div>
      )}
      {fit && (
        <p className="sys-bar-readout">
          {LL.SYS_LOSS_POWER(`${deg(at)} ${unit}`)}: {kw(powerAt(fit, at))}
        </p>
      )}
      <p className="sys-starts-note">
        {fit
          ? LL.SYS_LOSS_NOTE()
          : scattered
            ? LL.SYS_LOSS_SCATTER()
            : LL.SYS_LOSS_WAIT({
                days: days.length,
                minDays: MIN_DAYS,
                span: Math.floor(span),
                minSpan: MIN_SPAN
              })}
        {fit && gas && ` ${LL.SYS_LOSS_GAS()}`}
      </p>
    </Tile>
  );
};

/** The card on the Energy page, which also says what is missing while there is no result yet. */
export const HeatLossSection = ({ items }: { items: readonly SysItem[] }) => (
  <HeatLossCard items={items} result={useHeatLoss()} />
);
