import { type ReactNode, useMemo } from 'react';

import { useI18nContext } from 'i18n/i18n-react';

import { useOutdoorToday } from './HomeHeader';
import { CircuitSwitch, Tile, type TileDrag } from './Tiles';
import {
  CURVE_DIFF_NOTE,
  CURVE_FROM,
  CURVE_TO,
  curveFlow,
  curveItem,
  curveOutdoor,
  fromC,
  readHeatCurve,
  tempOf
} from './heatcurve';
import type { SysItem } from './model';
import { useBarCursor } from './useBarCursor';

export { hasHeatCurve } from './heatcurve';

// Read-only heat curve of a circuit: flow temperature against outdoor temperature from its
// settings, with the flow temperature the thermostat asks for right now as a dot.

const W = 300;
const H = 160;
const PAD_L = 26;
const PAD_B = 16;
const PAD_T = 18; // room for the y-axis title
const PAD_R = 6;

export const HeatCurveCard = ({
  items,
  tag,
  tags = [],
  onTag,
  to,
  pinned,
  drag
}: {
  items: readonly SysItem[];
  tag: string;
  // the circuits to switch between (Home has one card for all)
  tags?: readonly string[];
  onTag?: ((tag: string) => void) | undefined;
  to?: string | undefined;
  pinned?: ReactNode;
  drag?: TileDrag | undefined;
}) => {
  const { LL } = useI18nContext();
  const curve = useMemo(() => readHeatCurve(items, tag), [items, tag]);
  const outdoor = curveOutdoor(items, curve);
  const today = useOutdoorToday(outdoor, !!curve);
  const { cursor, on } = useBarCursor();
  if (!curve) return null;

  const fahrenheit = curve.fahrenheit;
  const target = tempOf(curveItem(items, curve, 'hc/targetflowtemp', tag));
  const roomInfl = tempOf(curveItem(items, curve, 'hc/curroominfl', tag), true) ?? 0;
  const heatTo = Math.min(CURVE_TO, curve.summer ?? CURVE_TO);

  const pts: [number, number][] = [];
  for (let t = CURVE_FROM; t <= heatTo; t += 0.5) {
    const flow = curveFlow(curve, t);
    if (flow !== null) pts.push([t, flow]);
  }
  if (pts.length < 2) return null;

  const flows = pts.map((p) => p[1]);
  if (target) flows.push(target);
  const yMin = Math.min(20, Math.floor(Math.min(...flows) / 10) * 10);
  const yMax = Math.ceil((Math.max(...flows) + 2) / 10) * 10;
  const inRange = (t: number) => Math.max(CURVE_FROM, Math.min(CURVE_TO, t));
  const x = (t: number) =>
    PAD_L +
    ((inRange(t) - CURVE_FROM) / (CURVE_TO - CURVE_FROM)) * (W - PAD_L - PAD_R);
  const y = (f: number) =>
    PAD_T + ((yMax - f) / (yMax - yMin)) * (H - PAD_T - PAD_B);
  const path = pts
    .map(([t, f], i) => `${i ? 'L' : 'M'}${x(t).toFixed(1)},${y(f).toFixed(1)}`)
    .join('');
  const yTicks: number[] = [];
  for (let v = yMin; v <= yMax; v += 10) yTicks.push(v);

  const deg = (c: number, diff = false) => Math.round(fromC(c, fahrenheit, diff));
  const live = target !== undefined && target > 0 && outdoor !== undefined;
  const expected = live ? curveFlow(curve, outdoor) : null;
  const diff = live && expected !== null ? target - (expected + roomInfl) : 0;
  const unit = fahrenheit ? '°F' : '°C';
  // under the chart: what the thermostat asks for now, also with the cursor on the dot, else the curve at the cursor
  const atDot =
    live &&
    (cursor === null || CURVE_FROM + cursor === inRange(Math.round(outdoor)));
  const at = atDot ? outdoor : Math.min(CURVE_FROM + (cursor ?? 0), heatTo);
  const flowAt = atDot ? target : cursor === null ? null : curveFlow(curve, at);
  const diffText = `${diff > 0 ? '+' : '−'}${Math.abs(deg(diff, true))} ${fahrenheit ? '°F' : 'K'}`;

  return (
    <Tile
      icon="monitoring"
      title={LL.SYS_CURVE()}
      link={to ? { to, label: LL.SYS_HC(tag.slice(2)) } : undefined}
      sub={LL.SYS_HC(tag.slice(2))}
      summary={live ? `${deg(target)}${unit}` : undefined}
      pinned={pinned}
      drag={drag}
    >
      {onTag && <CircuitSwitch tags={tags} value={tag} onChange={onTag} />}
      <div
        className="sys-curve"
        role="img"
        aria-label={`${LL.SYS_CURVE()} · ${LL.SYS_HC(tag.slice(2))}`}
      >
        <svg viewBox={`0 0 ${W} ${H}`} width="100%">
          <text className="sys-curve-label" x={2} y={10} textAnchor="start">
            {LL.SYS_FLOW()} {unit}
          </text>
          {yTicks.map((v) => (
            <g key={v}>
              <line
                className="sys-curve-grid"
                x1={PAD_L}
                x2={W - PAD_R}
                y1={y(v)}
                y2={y(v)}
              />
              <text
                className="sys-curve-label"
                x={PAD_L - 4}
                y={y(v) + 3}
                textAnchor="end"
              >
                {deg(v)}
              </text>
            </g>
          ))}
          {[-20, -10, 0, 10, 20].map((t) => (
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
          <g {...on(CURVE_TO - CURVE_FROM + 1)}>
            <rect
              x={PAD_L}
              y={PAD_T}
              width={W - PAD_L - PAD_R}
              height={H - PAD_T - PAD_B}
              fill="transparent"
            />
            {today && (
              <rect
                className="sys-curve-today"
                x={x(today.min)}
                y={PAD_T}
                width={Math.max(1, x(today.max) - x(today.min))}
                height={H - PAD_T - PAD_B}
              >
                <title>
                  {LL.SYS_OUTDOOR_TODAY({
                    min: deg(today.min),
                    max: deg(today.max)
                  })}
                </title>
              </rect>
            )}
            {curve.summer !== undefined && curve.summer < CURVE_TO && (
              <line
                className="sys-curve-summer"
                x1={x(curve.summer)}
                x2={x(curve.summer)}
                y1={PAD_T}
                y2={H - PAD_B}
              />
            )}
            <path
              className={curve.linear ? 'sys-curve-line' : 'sys-curve-line estimate'}
              d={path}
            />
            {live && (
              <circle className="sys-curve-dot" cx={x(outdoor)} cy={y(target)} r={4}>
                <title>
                  {LL.SYS_CURVE_NOW({
                    flow: `${deg(target)}${unit}`,
                    outdoor: `${deg(outdoor)}${unit}`
                  })}
                </title>
              </circle>
            )}
            {cursor !== null && (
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
      {/* also without a value, so the card keeps its height */}
      <p className="sys-bar-readout">
        {flowAt !== null &&
          LL.SYS_CURVE_NOW({
            flow: `${deg(flowAt)}${unit}`,
            outdoor: `${deg(at)}${unit}`
          })}
      </p>
      <p className="sys-starts-note">
        {curve.linear ? LL.SYS_CURVE_LINE() : LL.SYS_CURVE_ESTIMATE()}
      </p>
      {live &&
        outdoor < (curve.summer ?? CURVE_TO) &&
        Math.abs(diff) > CURVE_DIFF_NOTE && (
          <p className="sys-starts-note warn">{LL.SYS_CURVE_DIFF(diffText)}</p>
        )}
    </Tile>
  );
};
