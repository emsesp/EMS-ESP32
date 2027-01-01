import { useEffect, useRef, useState } from 'react';
import type { CSSProperties, KeyboardEvent, ReactNode } from 'react';
import { useNavigate } from 'react-router';

import { useI18nContext } from 'i18n/i18n-react';
import type { TranslationFunctions } from 'i18n/i18n-types';

import { clamp01, hasHpSchematic, hpStatus } from './HpSchematic';
import type { PlacedSensor } from './PlantSensors';
import { heatingCircuits } from './Tiles';
import { useFormat } from './ValueRow';
import { ventEfficiency } from './VentCard';
import { meanTemp, tempOf } from './heatcurve';
import {
  cap1,
  compSpdItem,
  dhwNo,
  dhwTempItem,
  dhwUpperItem,
  findItem,
  hasMixingValve,
  isOn,
  str
} from './model';
import type { SysItem } from './model';

// Picture of the whole plant: heat source, heating circuits with pumps and mixing valves, hot
// water, solar and ventilation, each only if the devices report it. Own artwork.

const MARGIN = 12;
const COLUMN = 264; // width of a heating circuit in the wide picture
const CYCLE_H = 122; // added to the box of a heat pump that reports its inside
const ROW_H = 96;
const WARM = 'var(--hp-warm)';
const COLD = 'var(--hp-cold)';
const SUN = 'var(--hp-pv)';
const MM10 = 69; // product id

const numVal = (item: SysItem | undefined): number | undefined => {
  const v = item?.dv.v;
  return typeof v === 'number' && Number.isFinite(v) ? v : undefined;
};

// sensor names are chosen by the user and may be long
const clip = (s: string, n: number): string =>
  s.length > n ? `${s.slice(0, n - 1)}\u2026` : s;

const deg = (v: number | undefined): string =>
  v === undefined ? '–' : `${Math.round(v * 10) / 10}°`;

export interface PlantCircuit {
  tag: string;
  room: number | undefined;
  target: number | undefined; // undefined while set back, the thermostat reports 0 then
  setback: boolean;
  on: boolean; // water is circulating
  flow: number | undefined;
  valve: number | undefined; // mixing valve in percent, undefined without one
  hasPump: boolean;
  cooling: boolean;
  page?: string; // of the extension module, for heating on an external controller
}

export const circuitName = (LL: TranslationFunctions, c: PlantCircuit): string =>
  c.page ? LL.SYS_EXTERNAL_HEATING() : LL.SYS_HC(c.tag.slice(2));

/**
 * Heating on an external controller, which asks the boiler for heat with 0-10 V at an extension module (EM100).
 * That is all the devices know of it (#3674).
 */
const externalCircuit = (items: readonly SysItem[]): PlantCircuit[] => {
  const input = findItem(items, 'extension:input');
  const volt = numVal(input);
  // its coding switch: 1-3 the input sets the flow temperature, 4 the burner power, otherwise it asks for no heat
  const mode = numVal(findItem(items, 'extension:mode'));
  if (!input || volt === undefined || !mode || mode > 4) return [];
  const on = volt > (numVal(findItem(items, 'extension:minv')) ?? 0);
  return [
    {
      tag: 'ext',
      room: undefined,
      target:
        on && mode < 4 ? numVal(findItem(items, 'extension:setpoint')) : undefined,
      setback: false,
      on,
      flow: undefined,
      valve: undefined,
      hasPump: false,
      cooling: false,
      page: input.menu
    }
  ];
};

export const plantCircuits = (items: readonly SysItem[]): PlantCircuit[] =>
  heatingCircuits(items).map((tag) => {
    const get = (key: string) => findItem(items, key, tag);
    const seltemp = get('thermostat:hc/seltemp');
    const setback = tempOf(seltemp) === 0; // in °C, 0 is shown as 32 °F
    const pump = get('mixer:hc/pumpstatus');
    const position = get('mixer:hc/valvestatus');
    const mixed = hasMixingValve(get('mixer:hc/activated'));
    // the MM10 reports -100..100, that is not how far the valve is open
    const valve = !mixed || position?.prod === MM10 ? undefined : numVal(position);
    const demand = tempOf(get('thermostat:hc/targetflowtemp'));
    // indoor units of a heat pump report PC1, the pump of the first circuit; heatingpump is PC0 there
    const pc1 =
      tag === 'hc1' && !pump
        ? ['boiler:pc1on', 'boiler:pc1rate']
            .map((key) => findItem(items, key))
            .find((i) => i && str(i.dv.v) !== '')
        : undefined;
    const pc1Rate = numVal(pc1);
    return {
      tag,
      room: numVal(get('thermostat:hc/currtemp')),
      target: setback ? undefined : numVal(seltemp),
      setback,
      // without a mixer module only the demand tells; some thermostats (RC10, RC20, ...) send
      // none, then the boiler has to tell
      on: pump
        ? isOn(pump)
        : pc1
          ? isOn(pc1) || (pc1Rate ?? 0) > 0
          : demand !== undefined
            ? demand > 0
            : !setback && isOn(findItem(items, 'boiler:heatingactive')),
      flow: mixed ? numVal(get('mixer:hc/flowtemphc')) : undefined,
      valve,
      hasPump: !!(pump ?? pc1),
      // the circuit may still cool while the compressor pauses or makes hot water; not every
      // thermostat sends coolingon, then the heat pump has to tell
      cooling:
        isOn(get('thermostat:hc/coolingon')) || hpStatus(items).kind === 'cooling'
    };
  });

export const dhwCircuits = (items: readonly SysItem[]) => {
  const numbers = [
    ...new Set(
      items
        .filter(
          (i) =>
            i.key === 'boiler:dhw/curtemp' ||
            i.key === 'water:dhw/temp' ||
            i.key === 'thermostat:dhw/mode'
        )
        .map((i) => dhwNo(i.tag))
    )
  ].sort((a, b) => a - b);
  const circuits = numbers.map((no) => {
    const get = (key: string) =>
      items.find((i) => i.key === key && dhwNo(i.tag) === no);
    const station = no >= 3 && !!get('water:dhw/temp');
    const flow = station ? get('water:dhw/flow') : undefined;
    const cur = get('boiler:dhw/curtemp');
    const temp =
      (cur && no === 1 ? dhwTempItem(items) : cur) ??
      get('water:dhw/temp') ??
      // a tank without a sensor of its own: the station measures the buffer it draws from
      findItem(items, 'water:dhw/storagetemp1');
    const upper = cur && no === 1 ? dhwUpperItem(items) : undefined;
    return {
      no,
      // charged through the valve in front of the low loss header, not by a pump behind it
      threeWay: get('boiler:dhw/chargetype')?.dv.n === 1,
      station, // heats the water as it is drawn, with heat from the buffer tank
      flow,
      pumpMod: station ? get('water:dhw/pumpmod') : undefined, // of the pump that brings the heat
      // the return valve (VS5), reported as 0 without one fitted, the sensor in the return tells (#3675)
      retValve:
        station && numVal(get('water:dhw/rettemp')) !== undefined
          ? get('water:dhw/valvereturn')
          : undefined,
      temp: numVal(temp),
      upper: numVal(upper), // the upper sensor, temp is then the lower one
      // of a buffer tank with solar, see below
      middle: undefined as number | undefined,
      bottom: undefined as number | undefined,
      celsius: meanTemp(temp, upper), // fill and colour, whatever unit is shown
      set:
        numVal(get('thermostat:dhw/settemp')) ??
        numVal(get('boiler:dhw/seltemp')) ??
        numVal(get('water:dhw/settemp')) ??
        numVal(get('water:dhw/seltemp')),
      charging:
        isOn(get('boiler:dhw/charging')) ||
        (!station && isOn(get('water:dhw/pump'))) ||
        (numVal(flow) ?? 0) > 0 ||
        (no === 1 && isOn(findItem(items, 'boiler:tapwateractive'))),
      // the pump of a station is its circulation pump (PS13), only dhw3 reports it (#3674)
      circ: station
        ? get('water:dhw/circmode') &&
          (get('water:dhw/pump') ?? get('water:dhw/circmode'))
        : (get('boiler:dhw/circ') ?? get('water:dhw/circ'))
    };
  });
  const tanks = circuits.filter((w) => !w.station);
  const stations = circuits.filter((w) => w.station);
  // the boiler reports a circulation too, but the loop to the taps is at the station
  const buffer = tanks[tanks.length - 1];
  if (buffer && stations.some((w) => w.circ)) buffer.circ = undefined;
  // the solar module measures the buffer tank further down
  const middle =
    findItem(items, 'solar:cylmiddletemp') ?? findItem(items, 'solar:ts3');
  const bottom = findItem(items, 'solar:cylbottomtemp');
  if (buffer && stations.length) {
    buffer.middle = numVal(middle);
    buffer.bottom = numVal(bottom);
    const temps = [buffer.celsius, tempOf(middle), tempOf(bottom)].filter(
      (t) => t !== undefined
    );
    if (temps.length) {
      buffer.celsius = temps.reduce((sum, t) => sum + t, 0) / temps.length;
    }
  }
  // the stations next to the tank that feeds them
  return [...tanks, ...stations];
};

type Water = ReturnType<typeof dhwCircuits>[number];

/** The buffer tank the fresh water stations draw from, the tank next to them. */
const bufferOf = (waters: readonly Water[]): Water | undefined =>
  waters.some((w) => w.station) ? waters.filter((w) => !w.station).pop() : undefined;

export const waterName = (
  LL: TranslationFunctions,
  waters: readonly Water[],
  water: Water
): string => {
  if (water === bufferOf(waters)) return LL.SYS_BUFFER_TANK();
  const alike = waters.filter(
    (w) => w.station === water.station && w !== bufferOf(waters)
  );
  const name = water.station ? LL.SYS_FRESH_WATER() : LL.SYS_DHW();
  return alike.length > 1 ? `${name} ${water.no}` : name;
};

export const hasPlantView = (items: readonly SysItem[]): boolean =>
  !!findItem(items, 'boiler:curflowtemp') || heatingCircuits(items).length > 0;

/** A pipe: thin and grey when idle, with dots moving from the first to the last point. */
const Pipe = ({
  d,
  color,
  active,
  width = 4
}: {
  d: string;
  color: string;
  active: boolean;
  width?: number;
}) => (
  <g fill="none" strokeLinecap="round" strokeLinejoin="round">
    <path
      d={d}
      stroke={active ? color : 'var(--border)'}
      strokeWidth={width}
      strokeOpacity={active ? 0.45 : 1}
    />
    {active && (
      <path
        d={d}
        className="sys-hp-flow"
        stroke={color}
        strokeWidth={Math.max(2.5, width - 1.5)}
      />
    )}
  </g>
);

const Pump = ({ x, y, on }: { x: number; y: number; on: boolean }) => {
  const color = on ? 'var(--success)' : 'var(--text-3)';
  return (
    <g transform={`translate(${x},${y})`}>
      <circle r="10" fill="var(--paper)" stroke={color} strokeWidth="1.5" />
      <g className={on ? 'sys-hp-spin' : undefined}>
        <circle r="7" fill="none" />
        <path d="M-3 -5.5 L6.5 0 L-3 5.5 Z" fill={color} />
      </g>
    </g>
  );
};

/** Three-way valve: supply from the left, return from below, the blend leaves to the right. */
const Mixer = ({
  x,
  y,
  share,
  on
}: {
  x: number;
  y: number;
  share: number;
  on: boolean;
}) => {
  const way = (points: string, color: string, open: number) => (
    <>
      <polygon points={points} fill="var(--paper)" />
      <polygon points={points} fill={color} fillOpacity={on ? open : open * 0.3} />
      <polygon
        points={points}
        fill="none"
        stroke={on ? 'var(--text-2)' : 'var(--text-3)'}
        strokeWidth="1"
        strokeLinejoin="round"
      />
    </>
  );
  return (
    <g transform={`translate(${x},${y})`}>
      {way('0,0 -10,-8 -10,8', WARM, share)}
      {way('0,0 -8,11 8,11', COLD, 1 - share)}
      {way('0,0 10,-8 10,8', WARM, 1)}
      <text x="-13" y="23" textAnchor="middle" className="sys-hp-lbl sys-hp-val">
        {Math.round(share * 100)} %
      </text>
    </g>
  );
};

/** A part of the picture that opens its page. */
const Part = ({
  label,
  onOpen,
  children
}: {
  label: string;
  onOpen: () => void;
  children: ReactNode;
}) => (
  <g
    className="sys-plant-part"
    role="link"
    tabIndex={0}
    aria-label={label}
    onClick={onOpen}
    onKeyDown={(e: KeyboardEvent) => {
      if (e.key === 'Enter' || e.key === ' ') {
        e.preventDefault();
        onOpen();
      }
    }}
  >
    <title>{label}</title>
    {children}
  </g>
);

const Box = ({
  x,
  y,
  w,
  h,
  active
}: {
  x: number;
  y: number;
  w: number;
  h: number;
  active: boolean;
}) => (
  <rect
    className="sys-plant-box"
    x={x}
    y={y}
    width={w}
    height={h}
    rx="10"
    fill="var(--paper-2)"
    stroke={active ? WARM : 'var(--border)'}
    strokeWidth={active ? 1.5 : 1}
  />
);

const Chip = ({
  x,
  y,
  value,
  color
}: {
  x: number;
  y: number;
  value: string;
  color: string;
}) => (
  <g>
    <rect
      x={x - 19}
      y={y - 9}
      width="38"
      height="18"
      rx="9"
      fill="var(--paper)"
      stroke={color}
    />
    <text x={x} y={y + 3.5} textAnchor="middle" className="sys-hp-lbl sys-hp-val">
      {value}
    </text>
  </g>
);

/** A chip with the value of a sensor; its name shows on pointing at it. */
const SensorChip = ({
  sensor,
  ...at
}: {
  x: number;
  y: number;
  color: string;
  sensor: PlacedSensor;
}) => (
  <g>
    <title>{sensor.name}</title>
    <Chip {...at} value={sensor.value} />
  </g>
);

/** A fan of radius r that turns while it runs. */
const Fan = ({
  x,
  y,
  r,
  turning,
  ring = 'var(--text-3)',
  blades = 'var(--text-2)'
}: {
  x: number;
  y: number;
  r: number;
  turning: boolean;
  ring?: string;
  blades?: string;
}) => (
  <g transform={`translate(${x},${y}) scale(${r / 17})`}>
    <circle
      r="17"
      fill="var(--paper)"
      stroke={ring}
      vectorEffect="non-scaling-stroke"
    />
    <g className={turning ? 'sys-hp-spin' : undefined}>
      <circle r="15" fill="none" />
      {[0, 120, 240].map((a) => (
        <path
          key={a}
          d="M0 0 C1 -8 9 -13 12 -8 C10 -3 5 0 0 0 Z"
          transform={`rotate(${a})`}
          fill={blades}
        />
      ))}
    </g>
  </g>
);

/** Label and value pairs, four to a row. */
const StatGrid = ({
  stats,
  left,
  column,
  top
}: {
  stats: [string, string][];
  left: number;
  column: number;
  top: number;
}) =>
  stats.map(([label, stat], i) => {
    const at = left + (i % 4) * column + column / 2;
    const y = top + Math.floor(i / 4) * 28;
    return (
      <g key={label} textAnchor="middle">
        <text x={at} y={y} className="sys-hp-lbl sys-hp-small">
          {label}
        </text>
        <text x={at} y={y + 13} className="sys-hp-lbl sys-hp-val">
          {stat}
        </text>
      </g>
    );
  });

/**
 * Heat recovery unit: inside on the left, outside on the right, the two air streams cross in the
 * heat exchanger.
 */
const Ventilation = ({
  y,
  title,
  get,
  efficiency
}: {
  y: number;
  title: string;
  get: (name: string) => SysItem | undefined;
  efficiency: number | undefined;
}) => {
  const { LL } = useI18nContext();
  const format = useFormat();
  const mode = get('ventmode');
  const mid = y + 100;
  const upper = mid - 34;
  const lower = mid + 34;
  const inSpeed = numVal(get('ventinspeed'));
  const outSpeed = numVal(get('ventoutspeed'));
  const value = (
    name: string,
    x: number,
    at: number,
    color: string,
    right = false
  ) => {
    const item = get(name);
    const humidity = numVal(get(`${name}humidity`));
    const anchor = right ? 'end' : 'start';
    return (
      item && (
        <g textAnchor={anchor}>
          <text x={x} y={at - 2} className="sys-plant-air" style={{ fill: color }}>
            {deg(numVal(item))}
          </text>
          <text x={x} y={at + 11} className="sys-hp-lbl sys-hp-small">
            {item.label}
          </text>
          {humidity !== undefined && (
            <text x={x} y={at + 21} className="sys-hp-lbl sys-hp-small">
              {humidity} %
            </text>
          )}
        </g>
      )
    );
  };
  return (
    <>
      <Box x={8} y={y} w={344} h={168} active={false} />
      <text x="22" y={y + 18} className="sys-plant-title">
        {title}
      </text>
      {mode && (
        <text x="338" y={y + 18} textAnchor="end" className="sys-hp-lbl">
          {cap1(format(mode.dv.v, mode.dv.u))}
        </text>
      )}
      <text x="22" y={y + 32} className="sys-hp-lbl sys-hp-small">
        {LL.SYS_INSIDE()}
      </text>
      <text x="338" y={y + 32} textAnchor="end" className="sys-hp-lbl sys-hp-small">
        {LL.SYS_OUTSIDE()}
      </text>
      <path
        d={`M180 ${mid - 50} L222 ${mid - 26} V${mid + 26} L180 ${mid + 50} L138 ${mid + 26} V${mid - 26} Z`}
        fill="var(--fill)"
        stroke="var(--border)"
        strokeWidth="1.5"
      />
      {/* used air from inside, out at the bottom right */}
      <Pipe
        d={`M86 ${upper} H138 L222 ${lower}`}
        color="var(--vent-extract)"
        active
        width={5}
      />
      <Pipe d={`M222 ${lower} H274`} color="var(--vent-exhaust)" active width={5} />
      {/* fresh air from outside, in at the bottom left */}
      <Pipe
        d={`M274 ${upper} H222 L138 ${lower}`}
        color="var(--vent-outdoor)"
        active
        width={5}
      />
      <Pipe d={`M138 ${lower} H86`} color="var(--vent-supply)" active width={5} />
      {inSpeed !== undefined && (
        <Fan x={112} y={lower} r={11} turning={inSpeed > 0} />
      )}
      {outSpeed !== undefined && (
        <Fan x={248} y={lower} r={11} turning={outSpeed > 0} />
      )}
      {inSpeed !== undefined && (
        <text x="112" y={lower + 24} textAnchor="middle" className="sys-hp-lbl">
          {inSpeed} %
        </text>
      )}
      {outSpeed !== undefined && (
        <text x="248" y={lower + 24} textAnchor="middle" className="sys-hp-lbl">
          {outSpeed} %
        </text>
      )}
      {value('inexhaust', 22, upper, 'var(--vent-extract)')}
      {value('infresh', 22, lower, 'var(--vent-supply)')}
      {value('outfresh', 338, upper, 'var(--vent-outdoor)', true)}
      {value('outexhaust', 338, lower, 'var(--vent-exhaust)', true)}
      {efficiency !== undefined && (
        <g>
          <title>{LL.SYS_VENT_EFFICIENCY()}</title>
          <rect
            x="154"
            y={mid - 13}
            width="52"
            height="26"
            rx="13"
            fill="var(--paper)"
            stroke="var(--border)"
          />
          <text x="180" y={mid + 5} textAnchor="middle" className="sys-vent-eff">
            {Math.round(efficiency * 100)} %
          </text>
        </g>
      )}
    </>
  );
};

const CYCLE_VALUES = ['hptl2', 'hpbrinein', 'hptr5', 'hptr6', 'hptc0', 'hptc1'];

/**
 * Inside of a heat pump: the heat comes from the air or the ground (left), the compressor lifts it
 * (middle) and the heating water takes it away (right). Only what the unit reports is written.
 */
const HeatPumpCycle = ({
  y,
  on,
  get
}: {
  y: number;
  on: boolean;
  get: (name: string) => SysItem | undefined;
}) => {
  const { LL } = useI18nContext();
  const format = useFormat();
  const air = !!get('hptl2') || !get('hpbrinein');
  const fan = get('fanspd');
  const pump = get('hpcircspd');
  const flow = get('pc0flow') ?? get('pc0lpm') ?? get('hppumpflow');
  const brinePump = numVal(get('hpbrinepumpspd'));
  const mid = y + 70;
  const temp = (
    name: string,
    x: number,
    at: number,
    anchor: 'start' | 'middle' | 'end'
  ) => {
    const item = get(name);
    return (
      item && (
        <text x={x} y={at} textAnchor={anchor} className="sys-hp-lbl sys-hp-small">
          <title>{item.label}</title>
          {name.replace(/^hp(brine)?/, '').toUpperCase()}{' '}
          <tspan className="sys-hp-val">{deg(numVal(item))}</tspan>
        </text>
      )
    );
  };
  return (
    <>
      <path d={`M42 ${y} H318`} stroke="var(--border)" />
      {/* refrigerant circle: hot gas on top, cold liquid back below */}
      <Pipe d={`M118 ${mid - 30} H242`} color={WARM} active={on} />
      <Pipe d={`M242 ${mid + 30} H118`} color={COLD} active={on} />
      <Pipe d={`M118 ${mid + 30} V${mid - 30}`} color={COLD} active={on} />
      <Pipe d={`M242 ${mid - 30} V${mid + 30}`} color={WARM} active={on} />
      <g transform={`translate(180,${mid - 30})`}>
        <circle
          r="13"
          fill="var(--paper)"
          stroke="var(--text-2)"
          strokeWidth="1.5"
        />
        <path d="M-9 -8 L11 -3 M-9 8 L11 3" stroke="var(--text-2)" fill="none" />
        <title>{get('hpcompspd')?.label ?? ''}</title>
      </g>
      {/* expansion valve */}
      <path
        d={`M172 ${mid + 24} L188 ${mid + 36} V${mid + 24} L172 ${mid + 36} Z`}
        fill="var(--paper)"
        stroke="var(--text-2)"
      />
      {temp('hptr6', 214, mid - 36, 'middle')}
      {temp('hptr5', 146, mid - 36, 'middle')}
      {temp('hptr3', 214, mid + 44, 'middle')}
      {temp('hptr4', 146, mid + 44, 'middle')}
      {temp('hptr1', 180, mid - 2, 'middle')}
      {temp('hptr7', 214, mid + 10, 'middle')}

      {/* left: where the heat comes from */}
      <text x="48" y={y + 16} className="sys-plant-title">
        {air ? LL.SYS_HP_AIR() : LL.SYS_HP_BRINE()}
      </text>
      {air ? (
        <>
          <Fan x={78} y={mid - 6} r={18} turning={on} />
          {temp('hptl2', 48, mid + 28, 'start')}
          {fan && (
            <text x="48" y={mid + 40} className="sys-hp-lbl sys-hp-small">
              {format(fan.dv.v, fan.dv.u)}
            </text>
          )}
        </>
      ) : (
        <>
          {/* probe in the ground */}
          <path
            d={`M60 ${mid - 22} V${mid + 6} a10 10 0 0 0 20 0 V${mid - 22}`}
            fill="none"
            stroke="var(--success)"
            strokeWidth="3"
          />
          {temp('hpbrinein', 48, mid + 28, 'start')}
          {temp('hpbrineout', 48, mid + 39, 'start')}
          {brinePump !== undefined && (
            <Pump x={100} y={mid - 8} on={brinePump > 0} />
          )}
        </>
      )}

      {/* right: the heating water that takes the heat away */}
      <text x="312" y={y + 16} textAnchor="end" className="sys-plant-title">
        {LL.SYS_GROUP_HEATING()}
      </text>
      {temp('hptc1', 312, mid - 24, 'end')}
      {temp('hptc3', 312, mid - 12, 'end')}
      {pump && <Pump x={282} y={mid + 4} on={(numVal(pump) ?? 0) > 0} />}
      {pump && (
        <text
          x="312"
          y={mid + 8}
          textAnchor="end"
          className="sys-hp-lbl sys-hp-small"
        >
          {format(pump.dv.v, pump.dv.u)}
        </text>
      )}
      {temp('hptc0', 312, mid + 28, 'end')}
      {flow && (
        <text
          x="312"
          y={mid + 40}
          textAnchor="end"
          className="sys-hp-lbl sys-hp-small"
        >
          {format(flow.dv.v, flow.dv.u)}
        </text>
      )}
    </>
  );
};

/** The box of a heat source with its picture, what it does right now and a bar or details. */
const Source = ({
  x,
  width,
  title,
  active,
  value,
  level,
  details,
  y,
  height = 100,
  stats,
  gauge,
  children
}: {
  x: number;
  width: number;
  title: string;
  active: boolean;
  value: string;
  level?: number;
  details?: string[];
  y: number;
  height?: number;
  stats?: [string, string][];
  gauge?: { value: number; color: string } | undefined;
  children?: ReactNode;
}) => {
  const left = x + (children ? 76 : 14);
  const bar = Math.min(130, width - 76 - (gauge ? 90 : 16));
  return (
    <>
      <Box x={x} y={y} w={width} h={height} active={active} />
      {children && (
        <>
          <rect
            x={x + 10}
            y={y + 12}
            width="56"
            height="76"
            rx="6"
            fill="var(--paper)"
            stroke="var(--border)"
          />
          <g transform={`translate(${x + 38},${y + 50})`}>{children}</g>
        </>
      )}
      <text x={left} y={y + 26} className="sys-plant-title">
        {title}
      </text>
      <text x={left} y={y + 60} className="sys-plant-big">
        {value}
      </text>
      {level !== undefined && (
        <>
          <rect
            x={left}
            y={y + 72}
            width={bar}
            height="6"
            rx="3"
            fill="var(--border)"
          />
          {level > 0 && (
            <rect
              x={left}
              y={y + 72}
              width={(bar * Math.min(100, level)) / 100}
              height="6"
              rx="3"
              fill="#ff8a65"
            />
          )}
        </>
      )}
      {stats && (
        <StatGrid
          stats={stats}
          left={x + 10}
          column={(width - 20) / 4}
          top={y + 104}
        />
      )}
      {details?.map((line, i) => (
        <text
          key={line}
          x={left}
          y={y + (level === undefined ? 76 : 90) + i * 11} // below the bar
          className="sys-hp-lbl sys-hp-small"
        >
          {line}
        </text>
      ))}
      {gauge && (
        <g transform={`translate(${x + width - 46},${y + 50})`}>
          <circle r="28" fill="var(--paper)" stroke={gauge.color} strokeWidth="3" />
          <text y="3" textAnchor="middle" className="sys-hp-room">
            {gauge.value}
          </text>
          <text y="15" textAnchor="middle" className="sys-hp-lbl">
            bar
          </text>
        </g>
      )}
    </>
  );
};

const Flame = ({ burning }: { burning: boolean }) => (
  <path
    d="M0 -26 C3 -16 15 -12 15 2 C15 12 8 18 0 18 C-8 18 -15 12 -15 2 C-15 -6 -10 -9 -8 -14 C-6 -9 -3 -9 -3 -12 C-2 -17 -3 -20 0 -26 Z"
    className={burning ? 'sys-plant-flame' : undefined}
    fill={burning ? '#ff8a65' : 'var(--border)'}
  />
);

/** The outdoor unit of a heat pump with its fan, or the probe of a ground source unit. */
const OutdoorUnit = ({ on, ground }: { on: boolean; ground: boolean }) => {
  const color = on ? 'var(--text-2)' : 'var(--text-3)';
  if (ground) {
    return (
      <g fill="none" stroke={on ? 'var(--success)' : color} strokeWidth="3">
        <path d="M-22 -8 h44" stroke={color} />
        <path d="M-9 -24 V14 a9 9 0 0 0 18 0 V-24" />
      </g>
    );
  }
  return (
    <g>
      <rect
        x="-24"
        y="-24"
        width="48"
        height="44"
        rx="4"
        fill="var(--fill)"
        stroke={color}
      />
      <path d="M-18 20 v5 M18 20 v5" stroke={color} strokeWidth="3" />
      <Fan x={0} y={-2} r={17} turning={on} ring={color} blades={color} />
      <circle cy="-2" r="2.5" fill="var(--text)" />
    </g>
  );
};

const HotWater = ({
  x,
  y,
  water,
  name,
  onOpen,
  sensor
}: {
  x: number;
  y: number;
  water: Water;
  name: string;
  onOpen: () => void;
  sensor?: PlacedSensor | undefined;
}) => {
  const { LL } = useI18nContext();
  const { no, station, flow, temp, upper, middle, bottom, celsius, set } = water;
  const { charging, circ, pumpMod, retValve } = water;
  // the temperatures in the tank, from top to bottom, when it has more than one sensor
  const layers = [
    [36, upper ?? temp],
    [67, middle],
    [98, bottom ?? (upper === undefined ? undefined : temp)]
  ] as const;
  const layered = [upper, middle, bottom].some((t) => t !== undefined);
  const format = useFormat();
  const round = station ? 4 : 20;
  const drawn = station && charging && flow;
  const clip = `sys-plant-tank-${no}`;
  // warm water collects at the top: none at 10 °C, all of it at 60 °C
  const warm =
    station || celsius === undefined ? undefined : 94 * clamp01((celsius - 10) / 50);
  return (
    <Part label={name} onOpen={onOpen}>
      <g transform={`translate(${x - 122},-6)`}>
        <Box x={122} y={y + 6} w={198} h={114} active={charging} />
        <clipPath id={clip}>
          <rect x="134" y={y + 16} width="48" height="94" rx={round} />
        </clipPath>
        <rect
          x="134"
          y={y + 16}
          width="48"
          height="94"
          rx={round}
          fill="var(--paper)"
        />
        {warm !== undefined && (
          <g clipPath={`url(#${clip})`} fillOpacity="0.55">
            <rect x="134" y={y + 16} width="48" height={warm} fill={WARM} />
            <rect
              x="134"
              y={y + 16 + warm}
              width="48"
              height={94 - warm}
              fill={COLD}
            />
          </g>
        )}
        <rect
          x="134"
          y={y + 16}
          width="48"
          height="94"
          rx={round}
          fill="none"
          stroke="var(--text-3)"
          strokeWidth="1.5"
        />
        {layered && (
          <g textAnchor="middle" className="sys-hp-lbl">
            {layers.map(
              ([dy, t]) =>
                t !== undefined && (
                  <text key={dy} x="158" y={y + dy} className="sys-hp-val">
                    {deg(t)}
                  </text>
                )
            )}
          </g>
        )}
        {station &&
          // the plates of the heat exchanger, heating water and fresh water in turn
          [142, 148.4, 154.8, 161.2, 167.6, 174].map((plate, i) => (
            <path
              key={plate}
              d={`M${plate} ${y + 24} v78`}
              stroke={i % 2 ? COLD : WARM}
              strokeWidth="3"
              strokeOpacity={charging ? 0.9 : 0.35}
            />
          ))}
        <text x="196" y={y + 28} className="sys-plant-title">
          {name}
        </text>
        {retValve && (
          // named as on the boiler's display; no way is marked open, which one 100 % means is not known
          <g>
            <title>{retValve.label}</title>
            <path
              d={`M266 ${y + 37} l-6 -4 v8 Z l6 -4 v8 Z l-4 5 h8 Z`}
              fill="var(--paper)"
              stroke="var(--text-3)"
              strokeLinejoin="round"
            />
            <text
              x="314"
              y={y + 40}
              textAnchor="end"
              className="sys-hp-lbl sys-hp-small"
            >
              VS5 {format(retValve.dv.v, retValve.dv.u)}
            </text>
          </g>
        )}
        {sensor && (
          <SensorChip x={292} y={y + 55} sensor={sensor} color="var(--text-3)" />
        )}
        <text x="196" y={y + 62} className="sys-plant-big">
          {deg(temp)}
        </text>
        <text x="196" y={y + 78} className="sys-hp-lbl">
          {drawn
            ? [drawn, pumpMod]
                .flatMap((i) => (i ? format(i.dv.v, i.dv.u) : []))
                .join(' · ')
            : charging && !station
              ? `${LL.SYS_CHARGING()}${set === undefined ? '' : ` → ${deg(set)}`}`
              : set !== undefined
                ? `→ ${deg(set)}`
                : ''}
        </text>
        {circ && (
          // the loop that keeps warm water at the taps, with its pump
          <>
            <Pipe
              d={`M182 ${y + 90} H296 V${y + 112} H182`}
              color={WARM}
              active={isOn(circ)}
              width={3}
            />
            <Pump x={296} y={y + 101} on={isOn(circ)} />
            <text x="196" y={y + 104} className="sys-hp-lbl sys-hp-small">
              {LL.SYS_SCHEDULE_CIRC()}{' '}
              {circ.key === 'water:dhw/circmode'
                ? format(circ.dv.v, circ.dv.u)
                : isOn(circ)
                  ? LL.SYS_HP_ACTIVE()
                  : LL.SYS_HP_OFF()}
            </text>
          </>
        )}
      </g>
    </Part>
  );
};

const takesHeat = (c: PlantCircuit) => c.on && c.valve !== 0;

/** A heating circuit with its pipes from the two risers, at x = 20 and returnX. */
const Circuit = ({
  c,
  y,
  width,
  returnX,
  onOpen,
  cutOff,
  systemFlow,
  flowSensor,
  returnSensor
}: {
  c: PlantCircuit;
  y: number;
  width: number;
  returnX: number;
  onOpen: () => void;
  cutOff: boolean; // no water from the source, its pump may still run
  systemFlow: number | undefined;
  flowSensor?: PlacedSensor | undefined;
  returnSensor?: PlacedSensor | undefined;
}) => {
  const { LL } = useI18nContext();
  const share = c.valve === undefined ? 1 : Math.max(0, Math.min(1, c.valve / 100));
  const heat = takesHeat(c);
  const flows = c.on && !cutOff;
  const color = `color-mix(in srgb, ${WARM} ${Math.round(share * 100)}%, ${COLD})`;
  const name = circuitName(LL, c);
  // a sensor the user placed here wins over the system's flow
  const flow =
    c.flow ?? (c.valve === undefined && !flowSensor ? systemFlow : undefined);
  return (
    <Part label={name} onOpen={onOpen}>
      {c.valve === undefined ? (
        <Pipe d={`M20 ${y} H126`} color={WARM} active={flows} />
      ) : (
        <>
          {/* the thicker a way into the valve, the more water takes it */}
          <Pipe
            d={`M20 ${y} H80`}
            color={WARM}
            active={heat && !cutOff}
            width={2 + 5 * share}
          />
          <Pipe
            d={`M126 ${y + 28} H90 V${y + 10}`}
            color={COLD}
            active={flows && share < 1}
            width={2 + 5 * (1 - share)}
          />
          <Pipe d={`M100 ${y} H126`} color={color} active={flows} width={6} />
        </>
      )}
      <Pipe d={`M${118 + width} ${y} H${returnX}`} color={COLD} active={flows} />
      {c.hasPump && <Pump x={c.valve === undefined ? 74 : 52} y={y} on={c.on} />}
      {c.valve !== undefined && <Mixer x={90} y={y} share={share} on={c.on} />}
      {flow !== undefined && (
        <Chip x={84} y={y - 24} value={deg(flow)} color={color} />
      )}
      {c.flow === undefined && flowSensor && (
        <SensorChip x={84} y={y - 24} sensor={flowSensor} color={WARM} />
      )}
      <Box x={122} y={y - 38} w={width} h={76} active={heat} />
      {/* a heating curve for an external controller, what it heats is not known; otherwise a radiator, with
          warmth rising while it heats */}
      {c.page ? (
        <g fill="none" strokeLinecap="round" strokeLinejoin="round">
          <path
            d={`M136 ${y - 4} V${y + 28} H168`}
            stroke="var(--text-3)"
            strokeWidth="1.5"
          />
          <path
            d={`M140 ${y + 22} C148 ${y + 20} 160 ${y + 12} 166 ${y}`}
            stroke={heat ? WARM : 'var(--text-3)'}
            strokeWidth="3"
          />
        </g>
      ) : (
        [0, 7, 14, 21, 28].map((x) => (
          <rect
            key={x}
            x={134 + x}
            y={y - 2}
            width="5"
            height="30"
            rx="2.5"
            fill={heat ? WARM : 'var(--border)'}
          />
        ))
      )}
      {heat &&
        !c.page &&
        !c.cooling &&
        [0, 1, 2].map((n) => (
          <path
            key={n}
            className="sys-plant-wisp"
            style={{ animationDelay: `${n * 0.6}s` }}
            d={`M${139 + n * 11} ${y - 6} c-4 -4 4 -7 0 -12`}
            fill="none"
            stroke={WARM}
            strokeWidth="1.5"
            strokeLinecap="round"
          />
        ))}
      <text x="134" y={y - 22} className="sys-plant-title">
        {name}
      </text>
      {returnSensor && (
        // on the lower edge of the box, clear of its texts in every language
        <SensorChip x={96 + width} y={y + 38} sensor={returnSensor} color={COLD} />
      )}
      <text x="180" y={y + 12} className="sys-plant-big">
        {c.page ? (c.on ? LL.ON() : LL.OFF()) : deg(c.room)}
      </text>
      <text x="180" y={y + 28} className="sys-hp-lbl">
        {c.setback
          ? LL.SYS_SETBACK()
          : c.target !== undefined
            ? `→ ${deg(c.target)}`
            : ''}
      </text>
    </Part>
  );
};

const solarHeight = (stats: [string, string][]) =>
  76 + Math.ceil(stats.length / 4) * 28;

const Solar = ({
  x,
  y,
  title,
  collector,
  pump,
  on,
  stats,
  onOpen
}: {
  x: number;
  y: number;
  title: string;
  collector: number | undefined;
  pump: boolean;
  on: boolean;
  stats: [string, string][];
  onOpen: () => void;
}) => (
  <g transform={`translate(${x - 8},${y - 8})`}>
    <Part label={title} onOpen={onOpen}>
      <Box x={8} y={8} w={344} h={solarHeight(stats)} active={on} />
      <circle cx="38" cy={34} r="10" fill="var(--hp-pv)" />
      <path
        d={`M64 ${22} h64 l-12 48 h-64 z`}
        fill="var(--secondary-soft, var(--fill))"
        stroke={COLD}
        strokeWidth="1.5"
      />
      <path
        d={`M84 ${22} l-12 48 M104 ${22} l-12 48 M58 ${46} h64`}
        stroke={COLD}
        fill="none"
        strokeWidth="0.8"
      />
      <text x="142" y={28} className="sys-plant-title">
        {title}
      </text>
      <text x="142" y={62} className="sys-plant-big">
        {deg(collector)}
      </text>
      {pump && <Pump x={322} y={46} on={on} />}
      <StatGrid stats={stats} left={18} column={81} top={88} />
    </Part>
  </g>
);

/** The room for the picture; the height only counts where the picture has to fit the screen. */
const useRoom = () => {
  const ref = useRef<HTMLDivElement>(null);
  const [roomW, setRoomW] = useState(() => window.innerWidth - 80);
  const [roomH, setRoomH] = useState<number>();
  useEffect(() => {
    const el = ref.current;
    if (!el) return;
    const observer = new ResizeObserver(([entry]) => {
      if (!entry) return;
      setRoomW(entry.contentRect.width);
      setRoomH(
        el.closest('.sys-plant:fullscreen, .sys-kiosk')
          ? entry.contentRect.height
          : undefined
      );
    });
    observer.observe(el);
    return () => observer.disconnect();
  }, []);
  return [ref, roomW, roomH] as const;
};

export interface Tap {
  at: number; // position along the main pipe
  source: boolean;
  active: boolean;
}

/**
 * The stretches of a supply pipe between its connections, with the direction the water takes:
 * 1 towards larger positions, -1 towards smaller ones, 0 standing.
 */
export const trunk = (taps: Tap[]) => {
  const sorted = [...taps].sort((a, b) => a.at - b.at);
  return sorted.slice(1).map((next, i) => {
    const has = (part: Tap[], source: boolean) =>
      part.some((t) => t.source === source && t.active);
    const before = sorted.slice(0, i + 1);
    const after = sorted.slice(i + 1);
    const direction =
      has(before, true) && has(after, false)
        ? 1
        : has(after, true) && has(before, false)
          ? -1
          : 0;
    return { from: sorted[i]!.at, to: next.at, direction };
  });
};

/** One of the two main pipes, horizontal ('H') or vertical ('V'). */
const Main = ({
  taps,
  way,
  at,
  color,
  back
}: {
  taps: Tap[];
  way: 'H' | 'V';
  at: number;
  color: string;
  back?: boolean; // the return pipe: the water goes the other way
}) => (
  <>
    {trunk(taps).map(({ from, to, direction }, i) => {
      const forward = back ? direction === -1 : direction >= 0;
      const [a, b] = forward ? [from, to] : [to, from];
      return (
        <Pipe
          key={i}
          d={way === 'H' ? `M${a} ${at} H${b}` : `M${at} ${a} V${b}`}
          color={color}
          active={direction !== 0}
        />
      );
    })}
  </>
);

// from the valve of the solar heating support to where the water comes back from the tank
const ASSIST_WIDE = 46;
const ASSIST_NARROW = 30;
const HEADER_H = 62;
const HEADER_W = 100; // its place in the cellar, with its name
// where the pipes go into the low loss header, below its top: the circuits above, the sources below
const HEADER_SUPPLY = 8;
const HEADER_FEED = 40;
const PIPE_GAP = 14; // from a supply pipe to its return

/** The low loss header between the heat sources and what they heat. */
const Header = ({
  x,
  y,
  narrow,
  temp,
  onOpen
}: {
  x: number;
  y: number;
  narrow: boolean;
  temp: number;
  onOpen: () => void;
}) => {
  const { LL } = useI18nContext();
  return (
    <Part label={LL.SYS_HEADER()} onOpen={onOpen}>
      <rect
        x={x - 8}
        y={y}
        width="16"
        height={HEADER_H}
        rx="8"
        fill="var(--paper)"
      />
      <rect
        x={x - 8}
        y={y}
        width="16"
        height={HEADER_H}
        rx="8"
        fill={WARM}
        fillOpacity="0.25"
        stroke="var(--text-3)"
        strokeWidth="1.5"
      />
      {/* narrow: between its two supply pipes, wide: below it */}
      <Chip
        x={narrow ? 56 : x}
        y={narrow ? y + 24 : y + HEADER_H + 12}
        value={deg(temp)}
        color={WARM}
      />
      <text
        x={narrow ? 82 : x}
        y={narrow ? y + 27 : y + HEADER_H + 34}
        textAnchor={narrow ? 'start' : 'middle'}
        className="sys-hp-lbl"
      >
        {LL.SYS_HEADER()}
      </text>
    </Part>
  );
};

/**
 * The 3-way valve in the heating return, at x and y. It lets the water pass, or sends it through the tank, from
 * where it comes back into the same pipe further on. The tank gives back the water that charges it there too.
 */
const HeatAssist = ({
  x,
  y,
  tank,
  narrow,
  temp,
  label,
  on,
  charging,
  onOpen
}: {
  x: number;
  y: number;
  tank: number; // the edge of the tank: its top in the wide picture, its right side in the narrow one
  narrow: boolean;
  temp: string;
  label: string;
  on: boolean;
  charging: boolean; // the tank, by the boiler
  onOpen: () => void;
}) => {
  // where the water comes back
  const back = narrow ? y + ASSIST_NARROW : x - ASSIST_WIDE;
  const color = on ? 'var(--success)' : 'var(--text-3)';
  const way = (points: string, open: boolean) => (
    <polygon
      points={points}
      fill={open ? color : 'var(--paper)'}
      stroke={color}
      strokeWidth="1.5"
      strokeLinejoin="round"
    />
  );
  return (
    <Part label={label} onOpen={onOpen}>
      {on && (
        // no water in the return between the two
        <>
          <path
            d={narrow ? `M${x} ${y} V${back}` : `M${x} ${y} H${back}`}
            stroke="var(--paper)"
            strokeWidth="5"
          />
          <Pipe
            d={narrow ? `M${x} ${y} V${back}` : `M${x} ${y} H${back}`}
            color={COLD}
            active={false}
          />
        </>
      )}
      <Pipe
        d={narrow ? `M${x} ${y} H${tank}` : `M${x} ${y} V${tank}`}
        color={COLD}
        active={on}
      />
      <Pipe
        d={narrow ? `M${tank} ${back} H${x}` : `M${back} ${tank} V${y}`}
        color={on ? WARM : COLD}
        active={on || charging}
      />
      {/* from the heating on the right, on to the left or down to the tank; narrow: from above */}
      <g transform={narrow ? `matrix(0 -1 -1 0 ${x} ${y})` : `translate(${x},${y})`}>
        {way('0,0 10,-7 10,7', true)}
        {way('0,0 -10,-7 -10,7', !on)}
        {way('0,0 -7,10 7,10', on)}
      </g>
      {/* measured in the return before the valve */}
      <text
        x={narrow ? x - 30 : x + 14}
        y={narrow ? y - 8 : y + 17}
        textAnchor={narrow ? 'middle' : 'start'}
        className="sys-hp-lbl sys-hp-val"
      >
        {temp}
      </text>
      {/* its terminal at the solar module, not to be taken for the valve of a fresh water station (#3675) */}
      <text
        x={narrow ? x - 30 : x + 14}
        y={narrow ? y - 19 : y + 27}
        textAnchor={narrow ? 'middle' : 'start'}
        className="sys-hp-lbl sys-hp-small"
      >
        VS1/M1
      </text>
    </Part>
  );
};

/** What the picture shows, read from the values. Where things go is up to PlantView. */
export const plantData = (items: readonly SysItem[]) => {
  const get = (key: string) => findItem(items, key);
  // heat pump values come from the boiler, or from a separate heat pump module (hybrid)
  const hp = (name: string) => get(`boiler:${name}`) ?? get(`heatpump:${name}`);
  const burnGas = get('boiler:burngas');
  const burner = burnGas ?? get('boiler:curburnpow');
  const power = numVal(get('boiler:curburnpow')) ?? 0;
  const hasHeatPump = hasHpSchematic(items);
  // no boiler box for a plant that has none, e.g. only a thermostat and a mixer module.
  // Heat pumps report a burner power too, only a real burner (hybrid) sends burngas.
  const hasBoiler =
    items.some((i) => i.devType === 'boiler') && (!hasHeatPump || !!burnGas);
  // a heat pump's curflowtemp can be behind the buffer, TC1 is what leaves the heat pump
  const tc1 = hasBoiler ? undefined : numVal(hp('hptc1'));
  const curFlow = numVal(get('boiler:curflowtemp'));
  // 0 °C without a sensor, and heat pumps without a header repeat their flow temperature here
  const headerItem = hasBoiler ? get('boiler:headertemp') : undefined;
  const header = (tempOf(headerItem) ?? 0) > 0 ? numVal(headerItem) : undefined;
  // behind a header the boiler repeats the header's temperature as its flow, the heat block is its own
  const blockItem = header === undefined ? undefined : get('boiler:heatblock');
  const heatBlock = (tempOf(blockItem) ?? 0) > 0 ? numVal(blockItem) : undefined;
  const hpState = hpStatus(items);
  const collector = get('solar:collectortemp');
  const solarPump = get('solar:solarpump');
  const vent = (name: string) => get(`ventilation:${name}`);
  const circuits = plantCircuits(items);

  return {
    flowTemp: tc1 ?? heatBlock ?? curFlow,
    header,
    // what the circuits without a mixing valve get, behind a header or when the main pipe shows TC1
    systemFlow: header ?? (tc1 === undefined ? undefined : curFlow),
    // the valve of a heat pump sends its water to the tank only; a boiler may still heat
    circuitsCutOff: !hasBoiler && hpState.kind === 'hot_water',
    retTemp: numVal(get('boiler:rettemp')),
    pressure: numVal(get('boiler:syspress')),
    outdoor: numVal(get('boiler:outdoortemp')),
    hasBoiler,
    burner,
    power,
    // not every burner reports the flame itself, its output then has to do
    burning: burnGas ? isOn(burnGas) : power > 0,
    hasHeatPump,
    hp,
    speed: numVal(compSpdItem(items)),
    hpState,
    hpPage: get('heatpump:hpcompon') ?? get('heatpump:hpactivity'),
    circuits: circuits.length ? circuits : externalCircuit(items),
    waters: dhwCircuits(items),
    hasSolar: !!collector || !!solarPump,
    collector: numVal(collector),
    solarPump,
    // solar heating support: the valve that sends the heating return through the tank, with its sensor
    assistValve:
      numVal(get('solar:retheatassist')) === undefined
        ? undefined
        : get('solar:heatassistvalve'),
    assistTemp: numVal(get('solar:retheatassist')),
    // the valve is VS1, or the mixer M1 (#3674)
    assistOn: isOn(get('solar:vs1status')) || isOn(get('solar:heatassistvalve')),
    hasVent: !!vent('outfresh') && !!vent('infresh'),
    efficiency: ventEfficiency(
      numVal(vent('outfresh')),
      numVal(vent('infresh')),
      numVal(vent('inexhaust'))
    )
  };
};

const NO_SENSORS: readonly PlacedSensor[] = [];
// the slot of the line at the top, which takes any number of sensors
export const TOP = 'top';
const TOP_W = 176; // of one sensor in the line at the top

export const PlantView = ({
  items,
  sensors = NO_SENSORS
}: {
  items: readonly SysItem[];
  sensors?: readonly PlacedSensor[];
}) => {
  const { LL } = useI18nContext();
  const format = useFormat();
  const navigate = useNavigate();
  const [ref, roomW, roomH] = useRoom();
  const open = (page: string) => () => void navigate(`/dashboard/${page}`);
  const at = (slot: string) => sensors.find((s) => s.slot === slot);
  const get = (key: string) => findItem(items, key);
  const typeName = (devType: string): string =>
    items.find((i) => i.devType === devType)?.typeName ?? '';
  const {
    flowTemp,
    header,
    systemFlow,
    circuitsCutOff,
    retTemp,
    pressure,
    outdoor,
    hasBoiler,
    burner,
    power,
    burning,
    hasHeatPump,
    hp,
    speed,
    hpState,
    hpPage,
    circuits,
    waters,
    hasSolar,
    collector,
    solarPump,
    assistValve,
    assistTemp,
    assistOn,
    hasVent,
    efficiency
  } = plantData(items);
  const { compressorOn: hpOn, boosterOn, cop } = hpState;
  const cooling = hpState.kind === 'cooling';
  const buffer = bufferOf(waters);
  // a station draws from the buffer tank, not from the main pipes
  const onMain = (w: Water) => !(buffer && w.station);
  // the tanks before this one are fed in front of the low loss header, with their stations
  const firstBehind = waters.findIndex((w) => onMain(w) && !w.threeWay);
  const front =
    header === undefined ? 0 : firstBehind < 0 ? waters.length : firstBehind;
  // the pipe the circuits share with the hot water: warm while a tank is charging
  const supply =
    (cooling || circuits.some((c) => c.cooling)) &&
    !waters.some((w) => onMain(w) && w.charging)
      ? COLD
      : WARM;

  const input = hp('hpcurrpower');
  // two short lines, the box of the hybrid is narrow
  const hpDetails = [
    [
      hpOn && input ? format(input.dv.v, input.dv.u) : '',
      cop ? `${cooling ? LL.SYS_ENERGY_EER() : LL.SYS_ENERGY_COP()} ${cop}` : ''
    ]
      .filter(Boolean)
      .join(' · '),
    boosterOn ? LL.SYS_ENERGY_BOOSTER() : ''
  ].filter(Boolean);

  const setFlow = numVal(get('boiler:selflowtemp'));
  const pumpMod = numVal(get('boiler:heatingpumpmod'));
  const starts = numVal(get('boiler:burnstarts'));
  const runtime = numVal(get('boiler:burnworkmin'));
  const boilerStats: [string, string][] = !burner
    ? []
    : (
        [
          [LL.SYS_STAT_SETFLOW(), setFlow === undefined ? '' : deg(setFlow)],
          [LL.SYS_STAT_PUMP(), pumpMod === undefined ? '' : `${pumpMod} %`],
          [LL.SYS_STAT_STARTS(), starts === undefined ? '' : String(starts)],
          [
            LL.SYS_STAT_RUNTIME(),
            runtime === undefined ? '' : `${Math.round(runtime / 60)} h`
          ]
        ] as [string, string][]
      ).filter(([, value]) => value !== '');
  // 0 without a sensor, and on some boilers while the burner is off. Not in the stats: the box would
  // change its height with every burner start
  const exhaust = get('boiler:exhausttemp');
  const boilerDetails =
    (tempOf(exhaust) ?? 0) > 0
      ? [`${LL.SYS_STAT_EXHAUST()} ${deg(numVal(exhaust))}`]
      : [];
  const boilerSensor = at('boiler');
  if (boilerSensor) {
    boilerStats.push([clip(boilerSensor.name, 12), boilerSensor.value]);
  }
  // with its inside drawn, the heat pump's box grows
  const hasCycle = hasHeatPump && CYCLE_VALUES.some((name) => !!hp(name));
  const boilerH = 100 + Math.ceil(boilerStats.length / 4) * 28;
  const hpH = hasCycle ? 100 + CYCLE_H : 100;
  const gauge =
    pressure === undefined
      ? undefined
      : {
          value: pressure,
          color:
            pressure >= 1 && pressure <= 2.5 ? 'var(--success)' : 'var(--warning)'
        };
  const solarStat = (
    label: string,
    name: string,
    text = (item: SysItem) => format(item.dv.v, item.dv.u)
  ): [string, string][] => {
    const item = get(`solar:${name}`);
    return item && numVal(item) !== undefined ? [[label, text(item)]] : [];
  };
  const solarStats = [
    ...solarStat(LL.SYS_STAT_PUMP(), 'solarpumpmod'),
    ...solarStat(LL.SYS_STAT_CYLBOTTOM(), 'cylbottomtemp', (i) => deg(numVal(i))),
    ...solarStat(LL.SYS_POWER(), 'solarpower'),
    ...solarStat(LL.SYS_ENERGY_HISTORY_TODAY(), 'energytoday'),
    ...solarStat(LL.SYS_ENERGY_TAB_TOTAL(), 'energytotal'),
    ...solarStat(
      LL.SYS_STAT_RUNTIME(),
      'pumpworktime',
      (i) => `${Math.round(numVal(i)! / 60)} h`
    )
  ];
  // how much room the collector takes above the circuits
  const solarSpace = hasSolar ? solarHeight(solarStats) + 16 : 0;
  const vent = (name: string) => get(`ventilation:${name}`);
  // the heat sources, the first one feeds the circuits when none of them is busy
  const sources = [
    ...(hasHeatPump ? [{ id: 'hp' as const, on: hpOn, h: hpH }] : []),
    ...(hasBoiler ? [{ id: 'boiler' as const, on: burning, h: boilerH }] : [])
  ];
  const drawsHeat = (c: PlantCircuit) => !circuitsCutOff && takesHeat(c);
  const needed =
    circuits.some(drawsHeat) || waters.some((w) => onMain(w) && w.charging);
  const idle = needed && !sources.some((x) => x.on);
  const fed = (x: (typeof sources)[number]) =>
    x.on || (idle && x.id === (hasBoiler ? 'boiler' : 'hp'));

  // ---- where everything goes: a house cut open, or one part below the other
  const layout = (narrow: boolean) => {
    const columns = Math.max(1, Math.min(3, circuits.length));
    const rows = narrow ? circuits.length : Math.ceil(circuits.length / columns);
    const sourceW = (id: 'hp' | 'boiler') =>
      narrow ? 288 : id === 'hp' ? 300 : 250;
    const cellar = [
      ...sources.map((x) => sourceW(x.id)),
      ...waters.map(() => 198),
      ...(header === undefined ? [] : [HEADER_W])
    ];
    const cellarW = cellar.reduce((sum, w) => sum + w + 16, -16);
    const circuitsW = columns * COLUMN + 16;
    // wide: from the start of the cellar to the middle of the low loss header, and on to the circuits, which
    // are fed from its far side
    const toHeader =
      sources.reduce((sum, x) => sum + sourceW(x.id) + 16, 0) +
      front * 214 +
      HEADER_W / 2;
    const toCircuits = header === undefined || !circuits.length ? 0 : toHeader + 4;
    const width = narrow
      ? 360
      : Math.max(760, cellarW + 2 * MARGIN, toCircuits + circuitsW + 2 * MARGIN);
    const cellarLeft = Math.min(
      (width - cellarW) / 2,
      toCircuits ? width - MARGIN - circuitsW - toCircuits : Infinity
    );

    // the line at the top: the outdoor temperature, then the sensors, on as many lines as needed
    const top0 = sensors.filter((s) => s.slot === TOP);
    const first = outdoor === undefined ? 4 : 124;
    const fit = (left: number) => Math.max(0, Math.floor((width - left) / TOP_W));
    const topPos = top0.map((s, i) => {
      const n = i - fit(first);
      const perRow = fit(4);
      return {
        s,
        x: n < 0 ? first + i * TOP_W : 4 + (n % perRow) * TOP_W,
        y: n < 0 ? 6 : 32 + Math.floor(n / perRow) * 26
      };
    });
    const extra = topPos.length ? topPos[topPos.length - 1]!.y - 6 : 0;

    const ventY = 36 + extra;
    const solarY = narrow ? ventY + (hasVent ? 176 : 0) : 36 + extra;
    const atticEnd = narrow
      ? solarY + solarSpace
      : extra + Math.max(hasVent ? 210 : 34, hasSolar ? 28 + solarSpace : 34);

    const circuitsLeft = narrow
      ? 0
      : Math.max((width - circuitsW) / 2, toCircuits ? cellarLeft + toCircuits : 0);
    const circuitPos = circuits.map((c, i) => {
      const column = narrow ? 0 : i % columns;
      const row = narrow ? i : Math.floor(i / columns);
      return {
        c,
        column,
        x: circuitsLeft + column * COLUMN,
        y: atticEnd + 16 + row * ROW_H + 40
      };
    });
    const circuitsEnd = atticEnd + 16 + rows * ROW_H;

    // narrow: the main pipes run down both sides, hot water and the sources follow the circuits,
    // with the low loss header above the sources and the tanks in front of it
    const behindH = (waters.length - front) * 128;
    const headerY = narrow ? circuitsEnd + behindH : circuitsEnd;
    const headerH = header === undefined ? 0 : HEADER_H + 10;

    // wide: they cross the house, with the cellar below them. A low loss header has two pairs:
    // the upper one to the circuits, the lower one from the sources
    const supplyY = circuitsEnd + 8;
    const feedY = header === undefined ? supplyY : headerY + HEADER_FEED;

    const sourcesTop = narrow
      ? circuitsEnd + waters.length * 128 + headerH + 34
      : feedY + PIPE_GAP + 40;

    let left = narrow ? 36 : cellarLeft;
    let top = sourcesTop;
    const sourcePos = (narrow ? [...sources].reverse() : sources).map((x) => {
      const w = sourceW(x.id);
      const pos = { ...x, x: left, y: top, w };
      if (narrow) top += x.h + 12;
      else left += w + 16;
      return pos;
    });
    const headerX = narrow ? 230 : cellarLeft + toHeader;
    const waterPos = waters.map((water, i) => {
      const isFront = i < front;
      const slot = header === undefined || isFront ? 0 : HEADER_W + 16;
      return {
        water,
        isFront,
        x: narrow ? 81 : left + i * 214 + slot,
        y: !narrow
          ? sourcesTop
          : isFront
            ? headerY + headerH + i * 128
            : circuitsEnd + (i - front) * 128
      };
    });

    const cellarH = Math.max(114, ...sources.map((x) => x.h));
    const solarTank =
      waterPos.find((p) => p.water === buffer) ?? waterPos[waterPos.length - 1];
    // the pipe from the collector passes below everything
    const solarEnd = narrow ? (solarTank?.y ?? 0) + 122 : sourcesTop + cellarH + 8;
    const height = narrow ? top : sourcesTop + cellarH + 14;
    return {
      width,
      height,
      topPos,
      ventY,
      solarY,
      circuitsLeft,
      circuitPos,
      headerX,
      headerY,
      supplyY,
      feedY,
      sourcesTop,
      sourcePos,
      waterPos,
      solarTank,
      solarEnd
    };
  };
  // on a screen to fill, the arrangement that is drawn larger; otherwise one below the other when narrow
  const scale = ({ width, height }: { width: number; height: number }) =>
    Math.min(roomW / width, roomH! / height);
  const narrow =
    roomH === undefined ? roomW < 620 : scale(layout(true)) > scale(layout(false));
  const {
    width,
    height,
    topPos,
    ventY,
    solarY,
    circuitsLeft,
    circuitPos,
    headerX,
    headerY,
    supplyY,
    feedY,
    sourcesTop,
    sourcePos,
    waterPos,
    solarTank,
    solarEnd
  } = layout(narrow);

  const returnY = supplyY + PIPE_GAP;
  const backY = feedY + PIPE_GAP;
  const mainWater = waterPos.filter((p) => onMain(p.water));
  // the valve is at the tank, but after the first circuit's return where there is room for that
  const firstReturn = circuitsLeft + 272;
  const assistX = !solarTank
    ? 0
    : firstReturn - 16 < solarTank.x + 84
      ? solarTank.x + 110
      : Math.min(solarTank.x + 110, firstReturn - 16);
  const stations = waterPos.filter((p) => !onMain(p.water));
  // the boiler's own pump stops at the low loss header, a tank behind it has one to charge it
  const hasChargePump = (p: { isFront: boolean }) =>
    header !== undefined && !p.isFront;

  const behindOn =
    circuits.some(drawsHeat) ||
    mainWater.some((p) => !p.isFront && p.water.charging);
  // a burner with no known demand heats circuits that EMS-ESP doesn't see, behind the header
  const headerOn = needed ? behindOn : burning;
  const hasBehind = circuits.length > 0 || mainWater.some((p) => !p.isFront);

  // the tank at the valve has no return of its own, see HeatAssist
  const atValve = (p: { water: Water }) =>
    !!assistValve && p.water === solarTank?.water;

  // connections of a pair of main pipes, the same list for supply and return
  const waterTaps = (back: boolean, isFront: boolean): Tap[] =>
    mainWater
      .filter((p) => p.isFront === isFront)
      .flatMap((p) => {
        const tap = (at: number, active = p.water.charging): Tap => ({
          at,
          source: false,
          active
        });
        if (!back || !atValve(p)) {
          return [tap(narrow ? p.y + 48 : p.x + (back ? 174 : 24))];
        }
        // the pipe reaches the valve even without a circuit behind it
        const valve = narrow ? p.y + 74 : assistX;
        return [
          tap(narrow ? valve + ASSIST_NARROW : valve - ASSIST_WIDE),
          tap(valve, false)
        ];
      });
  const headerAt = (back: boolean, offset: number) =>
    narrow ? headerY + offset + (back ? PIPE_GAP : 0) : headerX;
  const loadTaps = (back: boolean): Tap[] => [
    ...(narrow
      ? circuitPos.map((p) => ({
          at: p.y,
          source: false,
          active: drawsHeat(p.c)
        }))
      : [...new Set(circuitPos.map((p) => p.column))].map((column) => ({
          at: circuitsLeft + column * COLUMN + (back ? 272 : 20),
          source: false,
          active: circuitPos.some((p) => p.column === column && drawsHeat(p.c))
        }))),
    ...waterTaps(back, false)
  ];
  const sourceTaps = (back: boolean): Tap[] => [
    ...waterTaps(back, true),
    ...sourcePos.map((p) => ({
      at: narrow ? p.y + 50 : p.x + (back ? p.w - 24 : 24),
      source: true,
      active: fed(p)
    }))
  ];
  // one pair of pipes, or two that only meet in the low loss header
  const mains = (back: boolean): { at: number; taps: Tap[] }[] =>
    header === undefined
      ? [
          {
            at: back ? returnY : supplyY,
            taps: [...loadTaps(back), ...sourceTaps(back)]
          }
        ]
      : [
          {
            at: back ? returnY : supplyY,
            taps: [
              ...loadTaps(back),
              { at: headerAt(back, HEADER_SUPPLY), source: true, active: behindOn }
            ]
          },
          {
            at: back ? backY : feedY,
            taps: [
              ...sourceTaps(back),
              { at: headerAt(back, HEADER_FEED), source: false, active: headerOn }
            ]
          }
        ];

  // the chips with the temperatures sit at the first source
  const main = sourcePos.find((p) => p.id === 'boiler') ?? sourcePos[0];
  const chipY = narrow ? sourcesTop - 16 : backY + 20;
  const supplyChip = narrow || !main ? 22 : main.x + 24;
  const returnChip = narrow || !main ? 338 : main.x + main.w - 24;

  return (
    <section className="sys-tile">
      <div ref={ref}>
        <svg
          className={`sys-hp-svg sys-plant-svg${narrow ? '' : ' wide'}`}
          viewBox={`0 0 ${width} ${height}`}
        >
          {outdoor !== undefined && (
            <>
              <rect x="4" y="6" width="112" height="22" rx="11" fill="var(--fill)" />
              <text x="60" y="21" textAnchor="middle" className="sys-hp-lbl">
                {LL.SYS_OUTSIDE()}{' '}
                <tspan className="sys-hp-val">{deg(outdoor)}</tspan>
              </text>
            </>
          )}

          {topPos.map(({ s, x, y }) => (
            <g key={s.key}>
              <title>{s.name}</title>
              <rect
                x={x}
                y={y}
                width={TOP_W - 8}
                height="22"
                rx="11"
                fill="var(--fill)"
              />
              <text
                x={x + (TOP_W - 8) / 2}
                y={y + 15}
                textAnchor="middle"
                className="sys-hp-lbl"
              >
                {clip(s.name, 16)} <tspan className="sys-hp-val">{s.value}</tspan>
              </text>
            </g>
          ))}

          {narrow ? (
            <>
              {mains(false).map(({ taps }, i) => (
                <Main key={i} taps={taps} way="V" at={20} color={supply} />
              ))}
              {mains(true).map(({ taps }, i) => (
                <Main key={i} taps={taps} way="V" at={340} color={COLD} back />
              ))}
              {header !== undefined && (
                <>
                  {hasBehind && (
                    <>
                      <Pipe
                        d={`M${headerX} ${headerY + HEADER_SUPPLY} H20`}
                        color={supply}
                        active={behindOn}
                      />
                      <Pipe
                        d={`M340 ${headerY + HEADER_SUPPLY + PIPE_GAP} H${headerX}`}
                        color={COLD}
                        active={behindOn}
                      />
                    </>
                  )}
                  <Pipe
                    d={`M20 ${headerY + HEADER_FEED} H${headerX}`}
                    color={supply}
                    active={headerOn}
                  />
                  <Pipe
                    d={`M${headerX} ${headerY + HEADER_FEED + PIPE_GAP} H340`}
                    color={COLD}
                    active={headerOn}
                  />
                </>
              )}
              {sourcePos.map((p) => (
                <g key={p.id}>
                  <Pipe
                    d={`M${p.x} ${p.y + 50} H20`}
                    color={supply}
                    active={fed(p)}
                  />
                  <Pipe
                    d={`M340 ${p.y + 50} H${p.x + p.w}`}
                    color={COLD}
                    active={fed(p)}
                  />
                </g>
              ))}
              {mainWater.map((p) => (
                <g key={p.water.no}>
                  <Pipe
                    d={`M20 ${p.y + 48} H${p.x + 4}`}
                    color={WARM}
                    active={p.water.charging}
                  />
                  {!atValve(p) && (
                    <Pipe
                      d={`M${p.x + 194} ${p.y + 48} H340`}
                      color={COLD}
                      active={p.water.charging}
                    />
                  )}
                  {hasChargePump(p) && (
                    <Pump x={52} y={p.y + 48} on={p.water.charging} />
                  )}
                </g>
              ))}
            </>
          ) : (
            <>
              {mains(false).map(({ at, taps }) => (
                <Main key={at} taps={taps} way="H" at={at} color={supply} />
              ))}
              {mains(true).map(({ at, taps }) => (
                <Main key={at} taps={taps} way="H" at={at} color={COLD} back />
              ))}
              {/* risers up to the circuits, segment by segment */}
              {circuitPos.map((p) => {
                const column = circuitPos.filter((q) => q.column === p.column);
                const below = column.find((q) => q.y === p.y + ROW_H);
                const active = column.some((q) => q.y <= p.y && drawsHeat(q.c));
                return (
                  <g key={p.c.tag}>
                    <Pipe
                      d={`M${p.x + 20} ${below?.y ?? supplyY} V${p.y}`}
                      color={p.c.cooling ? COLD : WARM}
                      active={active}
                    />
                    <Pipe
                      d={`M${p.x + 272} ${p.y} V${below?.y ?? returnY}`}
                      color={COLD}
                      active={active}
                    />
                  </g>
                );
              })}
              {sourcePos.map((p) => (
                <g key={p.id}>
                  <Pipe
                    d={`M${p.x + 24} ${p.y} V${feedY}`}
                    color={supply}
                    active={fed(p)}
                  />
                  <Pipe
                    d={`M${p.x + p.w - 24} ${backY} V${p.y}`}
                    color={COLD}
                    active={fed(p)}
                  />
                </g>
              ))}
              {mainWater.map((p) => (
                <g key={p.water.no}>
                  <Pipe
                    d={`M${p.x + 24} ${p.isFront ? feedY : supplyY} V${p.y}`}
                    color={WARM}
                    active={p.water.charging}
                  />
                  {!atValve(p) && (
                    <Pipe
                      d={`M${p.x + 174} ${p.y} V${p.isFront ? backY : returnY}`}
                      color={COLD}
                      active={p.water.charging}
                    />
                  )}
                  {hasChargePump(p) && (
                    <Pump x={p.x + 24} y={p.y - 20} on={p.water.charging} />
                  )}
                </g>
              ))}
            </>
          )}

          {header !== undefined && (
            <Header
              x={headerX}
              y={headerY}
              narrow={narrow}
              temp={header}
              onOpen={open('boiler')}
            />
          )}

          {/* from the buffer tank to the stations, one after the other */}
          {stations.map((p, i) => {
            const active = stations.slice(i).some((q) => q.water.charging);
            return (
              <g key={p.water.no}>
                <Pipe
                  d={
                    narrow
                      ? `M${p.x + 80} ${p.y - 14} V${p.y}`
                      : `M${p.x - 16} ${p.y + 34} H${p.x}`
                  }
                  color={WARM}
                  active={active}
                />
                <Pipe
                  d={
                    narrow
                      ? `M${p.x + 150} ${p.y} V${p.y - 14}`
                      : `M${p.x} ${p.y + 74} H${p.x - 16}`
                  }
                  color={COLD}
                  active={active}
                />
              </g>
            );
          })}

          {hasSolar && solarTank && (
            // from the collector down into the lower part of the cylinder
            <Pipe
              d={`M16 ${solarY + 38} H5 V${solarEnd} H${solarTank.x + 36} V${solarTank.y + 98}`}
              color={SUN}
              active={isOn(solarPump)}
              width={3}
            />
          )}

          {assistValve && solarTank && (
            <HeatAssist
              x={narrow ? 340 : assistX}
              y={narrow ? solarTank.y + 74 : solarTank.isFront ? backY : returnY}
              tank={narrow ? solarTank.x + 198 : solarTank.y}
              narrow={narrow}
              temp={deg(assistTemp)}
              label={assistValve.label}
              on={assistOn}
              charging={solarTank.water.charging}
              onOpen={open('solar')}
            />
          )}

          {flowTemp !== undefined && (
            <>
              <Chip x={supplyChip} y={chipY} value={deg(flowTemp)} color={supply} />
              <text x={supplyChip + 26} y={chipY + 3} className="sys-hp-lbl">
                {LL.SYS_FLOW()}
              </text>
            </>
          )}
          {retTemp !== undefined && (
            <>
              <Chip x={returnChip} y={chipY} value={deg(retTemp)} color={COLD} />
              <text
                x={returnChip - 26}
                y={chipY + 3}
                textAnchor="end"
                className="sys-hp-lbl"
              >
                {LL.SYS_RETURN()}
              </text>
            </>
          )}

          {circuitPos.map((p) => (
            <g
              key={p.c.tag}
              transform={`translate(${p.x},0)`}
              // everything warm in a circuit is cold while cooling
              style={
                p.c.cooling ? ({ '--hp-warm': COLD } as CSSProperties) : undefined
              }
            >
              <Circuit
                c={p.c}
                y={p.y}
                width={narrow ? 198 : 138}
                returnX={narrow ? 340 : 272}
                onOpen={open(p.c.page ?? p.c.tag)}
                cutOff={circuitsCutOff}
                systemFlow={systemFlow}
                flowSensor={at(`${p.c.tag}.flow`)}
                returnSensor={at(`${p.c.tag}.return`)}
              />
            </g>
          ))}

          {sourcePos.map((p) =>
            p.id === 'boiler' ? (
              <Part
                key={p.id}
                label={typeName('boiler') || LL.SYS_PLANT_VIEW()}
                onOpen={open('boiler')}
              >
                <Source
                  x={p.x}
                  y={p.y}
                  width={p.w}
                  height={boilerH}
                  title={typeName('boiler')}
                  active={burning}
                  stats={boilerStats}
                  details={boilerDetails}
                  gauge={p === main ? gauge : undefined}
                  value={
                    !burning
                      ? LL.SYS_HP_OFF()
                      : power
                        ? `${power} %`
                        : LL.SYS_HP_ACTIVE()
                  }
                  level={burning ? power : 0}
                >
                  <Flame burning={burning} />
                </Source>
              </Part>
            ) : (
              <Part
                key={p.id}
                label={LL.SYS_HP_OVERVIEW()}
                onOpen={open(hpPage ? 'heatpump' : 'boiler')}
              >
                <Source
                  x={p.x}
                  y={p.y}
                  width={p.w}
                  height={hpH}
                  title={LL.SYS_HP_OVERVIEW()}
                  active={hpOn}
                  gauge={p === main ? gauge : undefined}
                  value={
                    !hpOn
                      ? LL.SYS_HP_OFF()
                      : !speed
                        ? LL.SYS_HP_ACTIVE()
                        : `${speed} %`
                  }
                  details={hpDetails}
                >
                  {hasCycle ? null : (
                    <OutdoorUnit
                      on={hpOn}
                      ground={!hp('hptl2') && !!hp('hpbrinein')}
                    />
                  )}
                </Source>
                {hasCycle && (
                  <g transform={`translate(${p.x + p.w / 2 - 180},0)`}>
                    <HeatPumpCycle y={p.y + 90} on={hpOn} get={hp} />
                  </g>
                )}
              </Part>
            )
          )}

          {waterPos.map((p) => (
            <HotWater
              key={p.water.no}
              x={p.x}
              y={p.y}
              water={p.water}
              name={waterName(LL, waters, p.water)}
              onOpen={open('dhw')}
              sensor={at(p.water.no === 1 ? 'dhw' : `dhw${p.water.no}`)}
            />
          ))}

          {hasSolar && (
            <Solar
              x={16}
              y={solarY}
              title={typeName('solar')}
              collector={collector}
              pump={!!solarPump}
              on={isOn(solarPump)}
              stats={solarStats}
              onOpen={open('solar')}
            />
          )}

          {hasVent && (
            <g transform={`translate(${narrow ? 0 : width - 368},0)`}>
              <Part label={typeName('ventilation')} onOpen={open('ventilation')}>
                <Ventilation
                  y={ventY}
                  title={typeName('ventilation')}
                  get={vent}
                  efficiency={efficiency}
                />
              </Part>
            </g>
          )}
        </svg>
      </div>
    </section>
  );
};
