import type { ReactNode } from 'react';

import { StatusDot } from 'components/ui';
import type { StatusState } from 'components/ui';
import { useI18nContext } from 'i18n/i18n-react';

import { DeviceValueUOM } from '../main/types';
import { Tile, type TileDrag } from './Tiles';
import { useFormat } from './ValueRow';
import { meanTemp, tempOf } from './heatcurve';
import {
  cap1,
  capLabel,
  compSpdItem,
  dhwUpperItem,
  findItem,
  isOn as isOnValue,
  str
} from './model';
import type { SysItem } from './model';

// Heat-pump system overview: a simple house schematic driven by live boiler:hp* /
// heatpump:* values (water flowing through the pipes, radiator / underfloor / cylinder lit by
// what is being heated, live COP), plus a 2-column status grid. Own artwork - not a copy of Buderus.

const isOn = (item: SysItem | undefined): boolean => {
  if (!item) return false;
  const v = item.dv.v;
  if (typeof v === 'number') return v > 0;
  const s = str(v).trim().toLowerCase();
  return s === 'aktiv' || s === 'active' || isOnValue(item);
};

const num = (item: SysItem | undefined): string => {
  if (!item) return '–';
  const v = item.dv.v;
  if (typeof v === 'number' && Number.isFinite(v)) return String(v);
  if (typeof v === 'string' && v.trim()) return v;
  return '–';
};

/** A temperature label with at most one decimal; no degree sign when there is no value. */
const deg = (item: SysItem | undefined): string => {
  const v = item?.dv.v;
  if (typeof v === 'number' && Number.isFinite(v))
    return `${Math.round(v * 10) / 10}°`;
  const s = num(item);
  return s === '–' ? s : `${s}°`;
};

/** The first item that has a value, e.g. a DHW sensor that some devices leave unset. */
const firstWithValue = (...list: (SysItem | undefined)[]): SysItem | undefined =>
  list.find((i) => num(i) !== '–');

/** Prefer boiler: keys, fall back to heatpump: (HM200 / HP module). */
const hpItem = (items: readonly SysItem[], short: string): SysItem | undefined =>
  findItem(items, `boiler:${short}`) ?? findItem(items, `heatpump:${short}`);

export const hasHpSchematic = (items: readonly SysItem[]): boolean =>
  !!(
    hpItem(items, 'hpcompon') ??
    hpItem(items, 'hpactivity') ??
    hpItem(items, 'hpcompspd')
  );

// hpin1–3 options: <inv>[<evu1><evu2><evu3><comp><aux><cool><heat><dhw><pv>…]
// hpin4 options:   <inv>[<comp><aux><cool><heat><dhw><pv>…]
const inputRole = (
  opt: string | undefined,
  which: 1 | 2 | 3 | 4
): 'pv' | 'evu' | 'other' | null => {
  if (!opt || opt.length < 2) return null;
  if (which === 4) {
    if (opt[6] === '1') return 'pv';
    return 'other';
  }
  if (opt[9] === '1') return 'pv';
  if (opt[1] === '1' || opt[2] === '1' || opt[3] === '1') return 'evu';
  return 'other';
};

/** Live PV / SG-ready / utility-block from configured digital inputs (all 4, with inv). */
const inputSignals = (
  items: readonly SysItem[]
): { pvOn: boolean; evuOn: boolean; hasPv: boolean; hasEvu: boolean } => {
  let pvOn = false;
  let evuOn = false;
  let hasPv = false;
  let hasEvu = false;
  for (let n = 1; n <= 4; n++) {
    const state = findItem(items, `boiler:hpin${n}`);
    const opt = str(findItem(items, `boiler:hpin${n}opt`)?.dv.v);
    const role = inputRole(opt, n as 1 | 2 | 3 | 4);
    if (!role || role === 'other' || !state) continue;
    const inverted = opt[0] === '1';
    const active = inverted ? !isOn(state) : isOn(state);
    if (role === 'pv') {
      hasPv = true;
      if (active) pvOn = true;
    } else {
      hasEvu = true;
      if (active) evuOn = true;
    }
  }
  return { pvOn, evuOn, hasPv, hasEvu };
};

// boiler enum_hpactivity (8): off heating cooling hot_water pool pool_heating defrost alarm
// heatpump enum_hpactivity1 (5): off heating hot_water defrost alarm
type HpAct =
  | 'off'
  | 'heating'
  | 'cooling'
  | 'hot_water'
  | 'pool'
  | 'pool_heating'
  | 'defrost'
  | 'alarm'
  | 'unknown';

const HP_ACT_8: readonly HpAct[] = [
  'off',
  'heating',
  'cooling',
  'hot_water',
  'pool',
  'pool_heating',
  'defrost',
  'alarm'
];
const HP_ACT_5: readonly HpAct[] = [
  'off',
  'heating',
  'hot_water',
  'defrost',
  'alarm'
];

/** Option index of an enum value (works for any UI language / index enum format), -1 if unknown. */
const enumIndex = (item: SysItem | undefined): number => {
  if (!item) return -1;
  const { n, v, l } = item.dv;
  if (typeof n === 'number' && Number.isFinite(n)) return Math.trunc(n);
  if (l?.length) return l.indexOf(str(v).trim());
  return -1;
};

/** Map hpactivity by option index. */
const activityKind = (activity: SysItem | undefined): HpAct => {
  if (!activity) return 'unknown';
  const idx = enumIndex(activity);
  if (idx < 0) return 'unknown';
  // boiler uses enum_hpactivity (8 options), the heatpump module enum_hpactivity1 (5)
  const table = activity.devType === 'heatpump' ? HP_ACT_5 : HP_ACT_8;
  return table[idx] ?? 'unknown';
};

const TileStat = ({
  label,
  state,
  value
}: {
  label: string;
  state: StatusState;
  value: string;
}) => (
  <div className="sys-hp-stat">
    <StatusDot state={state} />
    <span className="grow">{label}</span>
    <span className="val">{value}</span>
  </div>
);

/** Numeric value of an item, undefined when it has none. */
const numVal = (item: SysItem | undefined): number | undefined => {
  const v = item?.dv.v;
  if (typeof v === 'number' && Number.isFinite(v)) return v;
  const n = parseFloat(str(v));
  return Number.isFinite(n) ? n : undefined;
};

/**
 * What the heat pump does, the one set of rules for this card and PlantView. While the
 * utility blocks it the compressor is off, whatever the unit reports. The COP is empty while it
 * cannot be trusted: compressor off or defrosting.
 */
export const hpStatus = (items: readonly SysItem[]) => {
  const activity = hpItem(items, 'hpactivity');
  const kind = activityKind(activity);
  const compressor = hpItem(items, 'hpcompon');
  const booster = hpItem(items, 'auxheaterstatus');
  const running =
    kind === 'heating' ||
    kind === 'cooling' ||
    kind === 'hot_water' ||
    kind === 'pool' ||
    kind === 'pool_heating' ||
    kind === 'defrost';
  // without on/off and activity only the speed tells
  const compressorOn =
    !inputSignals(items).evuOn &&
    (isOn(compressor) ||
      running ||
      (!compressor && !activity && (numVal(compSpdItem(items)) ?? 0) > 0));
  // auxheaterstatus is an hpactivity enum: option 0 is "none", the rest name what it heats
  const boosterIdx = enumIndex(booster);
  const boosterOn = boosterIdx >= 0 ? boosterIdx > 0 : isOn(booster);

  // live COP = heat output / electrical power; boiler sends hppower in kW, the HP module in W
  const watts = (item: SysItem | undefined): number | undefined => {
    const v = numVal(item);
    return v === undefined
      ? undefined
      : item?.dv.u === DeviceValueUOM.KW
        ? v * 1000
        : v;
  };
  const heatOut = watts(hpItem(items, 'hppower'));
  const elecIn = watts(hpItem(items, 'hpcurrpower'));
  const ratio = heatOut && elecIn && elecIn > 50 ? heatOut / elecIn : 0;
  const trusted = compressorOn && kind !== 'defrost';
  const cop = trusted && ratio >= 0.5 && ratio <= 10 ? ratio.toFixed(1) : '';

  return { kind, compressorOn, boosterOn, boosterIdx, cop };
};

export const clamp01 = (f: number): number => Math.max(0, Math.min(1, f));

/** A water pipe: grey when idle, coloured with moving dots while water flows through it. */
const Pipe = ({
  d,
  color,
  active
}: {
  d: string;
  color: string;
  active: boolean;
}) =>
  active ? (
    <g fill="none" stroke={color} strokeWidth="2.5">
      <path d={d} strokeOpacity="0.35" />
      <path d={d} className="sys-hp-flow" />
    </g>
  ) : (
    <path d={d} fill="none" stroke="var(--text-3)" strokeWidth="1" />
  );

const HouseSvg = ({
  compressorOn,
  boosterOn,
  defrost,
  dhw,
  heating,
  pvOn,
  blocked,
  flowing,
  supply,
  ret,
  flow,
  outdoor,
  room,
  dhwTemp,
  dhwUpper,
  dhwFill,
  fanSpeed,
  fanLabel,
  compSpeed,
  compLabel,
  compFrac,
  cop,
  copName,
  copLabel
}: {
  compressorOn: boolean;
  boosterOn: boolean;
  defrost: boolean;
  dhw: boolean;
  heating: boolean;
  pvOn: boolean;
  blocked: boolean;
  flowing: boolean;
  supply: string;
  ret: string;
  flow: string;
  outdoor: string;
  room: string;
  dhwTemp: string;
  dhwUpper: string; // empty without an upper sensor
  dhwFill: number | undefined;
  fanSpeed: string;
  fanLabel: string;
  compSpeed: string;
  compLabel: string;
  compFrac: number;
  cop: string;
  copName: string;
  copLabel: string;
}) => {
  const tankH = 64;
  const warmH = dhwFill === undefined ? undefined : (tankH - 4) * dhwFill;
  const fanColor = blocked
    ? 'var(--warning)'
    : defrost
      ? 'var(--hp-cold)'
      : compressorOn
        ? 'var(--text)'
        : 'var(--text-3)';
  const heatColor = heating ? 'var(--hp-warm)' : 'var(--border)';
  return (
    <svg className="sys-hp-svg" viewBox="0 0 320 200" role="img" aria-hidden>
      {/* ground */}
      <rect x="0" y="172" width="320" height="28" fill="var(--fill)" />
      {/* outdoor temperature, top left like a weather reading */}
      <rect x="4" y="4" width="52" height="18" rx="9" fill="var(--fill)" />
      <text x="30" y="16.5" textAnchor="middle" className="sys-hp-lbl sys-hp-val">
        {outdoor}
      </text>
      {/* live COP, top right, only when heat output and electrical power are known */}
      {cop && (
        <g>
          <title>{copLabel}</title>
          <rect x="256" y="4" width="60" height="18" rx="9" fill="var(--fill)" />
          <text x="286" y="16.5" textAnchor="middle" className="sys-hp-lbl">
            {copName} <tspan className="sys-hp-val">{cop}</tspan>
          </text>
        </g>
      )}
      {/* house shell with the floor between the two storeys */}
      <path
        d="M96 92 L188 36 L280 92 L280 172 L96 172 Z"
        fill="var(--paper-2)"
        stroke="var(--border)"
        strokeWidth="1.5"
      />
      <line
        x1="96"
        y1="132"
        x2="280"
        y2="132"
        stroke="var(--border)"
        strokeDasharray="3 3"
      />
      {/* PV panels on the roof, lit when the PV input is on */}
      <path
        d="M110 86 L188 42 L266 86"
        fill="none"
        stroke={pvOn ? 'var(--hp-pv)' : 'var(--text-3)'}
        strokeWidth={pvOn ? 3 : 1.5}
        strokeDasharray={pvOn ? '6 3' : undefined}
      />
      {/* room temperature upstairs */}
      {room && (
        <text x="196" y="118" textAnchor="middle" className="sys-hp-room">
          {room}
        </text>
      )}
      {/* radiator upstairs and underfloor loop downstairs, warm while heating */}
      {[0, 6, 12, 18, 24].map((x) => (
        <rect
          key={x}
          x={116 + x}
          y="102"
          width="4"
          height="22"
          rx="1.5"
          fill={heating ? 'var(--hp-warm)' : 'var(--fill)'}
          fillOpacity={heating ? 0.5 : 1}
          stroke={heatColor}
          strokeWidth="0.8"
        />
      ))}
      <path
        d="M158 166 h68 v-4 h-68 v-4 h68"
        fill="none"
        stroke={heatColor}
        strokeWidth="1.5"
      />
      {/* outdoor unit with fan and compressor modulation */}
      <g transform="translate(10,118)">
        <rect
          width="56"
          height="46"
          rx="4"
          fill="var(--paper)"
          stroke={
            blocked ? 'var(--warning)' : defrost ? 'var(--hp-cold)' : 'var(--border)'
          }
          strokeWidth={blocked || defrost ? 2 : 1}
        />
        <g transform="translate(21,23)">
          <circle r="13" fill="none" stroke={fanColor} strokeWidth="1.5" />
          <g
            className={compressorOn && !blocked ? 'sys-hp-spin' : undefined}
            fill="none"
            stroke={fanColor}
            strokeWidth="2"
            strokeLinecap="round"
          >
            {/* invisible, centres the bounding box (the spin origin) on the hub */}
            <circle r="13" stroke="none" />
            {[0, 120, 240].map((a) => (
              <path
                key={a}
                d="M0 0 Q6.5 -2.6 10.4 -7.2"
                transform={`rotate(${a})`}
              />
            ))}
          </g>
        </g>
        <rect
          x="41"
          y="8"
          width="10"
          height="30"
          rx="2"
          fill="none"
          stroke="var(--border)"
        />
        {compFrac > 0 && (
          <rect
            x="42"
            y={38 - 30 * compFrac}
            width="8"
            height={30 * compFrac}
            rx="1"
            fill="var(--primary)"
          >
            <title>{compLabel}</title>
          </rect>
        )}
        {defrost && (
          <text x="49" y="-4" textAnchor="middle" className="sys-hp-lbl cold">
            {'\u2744\uFE0E'}
          </text>
        )}
        {blocked && (
          <line
            x1="8"
            y1="8"
            x2="34"
            y2="38"
            stroke="var(--warning)"
            strokeWidth="2"
          />
        )}
        {/* fan speed above, compressor speed below the outdoor unit */}
        {fanSpeed && (
          <text x="21" y="-6" textAnchor="middle" className="sys-hp-lbl sys-hp-val">
            <title>{fanLabel}</title>
            {fanSpeed}
          </text>
        )}
        {compSpeed && (
          <text x="28" y="60" textAnchor="middle" className="sys-hp-lbl sys-hp-val">
            <title>{compLabel}</title>
            {compSpeed}
          </text>
        )}
      </g>
      {/* warm and cold pipe between outdoor and indoor unit */}
      <Pipe d="M66 128 H104 V146 H112" color="var(--hp-warm)" active={flowing} />
      <Pipe d="M112 158 H66" color="var(--hp-cold)" active={flowing} />
      {/* heating water temperatures, in the house: on a split unit the pipes outside carry refrigerant */}
      <text x="162" y="149" className="sys-hp-lbl warm">
        {supply}
      </text>
      <text x="230" y="149" textAnchor="end" className="sys-hp-lbl cold">
        {ret}
      </text>
      {/* indoor unit / booster, volume flow inside */}
      <rect
        x="112"
        y="140"
        width="38"
        height="26"
        rx="3"
        fill={boosterOn ? 'rgba(255, 138, 101, 0.1)' : 'var(--paper)'}
        stroke={boosterOn ? 'var(--active)' : 'var(--border)'}
        strokeWidth={boosterOn ? 2 : 1}
      />
      <text x="131" y="156" textAnchor="middle" className="sys-hp-lbl sys-hp-small">
        {flow || 'HP'}
      </text>
      {/* diverter: up to the heating, or across to the cylinder */}
      <Pipe d="M124 140 V124" color="var(--hp-warm)" active={flowing && heating} />
      <Pipe d="M150 152 H158" color="var(--hp-warm)" active={flowing && heating} />
      <Pipe d="M144 140 V136 H236" color="var(--primary)" active={flowing && dhw} />
      {/* DHW cylinder, warm water on top of the cold */}
      <g transform={`translate(236,${168 - tankH})`}>
        <rect
          width="26"
          height={tankH}
          rx="10"
          fill="var(--paper)"
          stroke={dhw ? 'var(--primary)' : 'var(--border)'}
          strokeWidth={dhw ? 2 : 1}
        />
        {warmH !== undefined && (
          <>
            <clipPath id="sys-hp-tank">
              <rect x="2" y="2" width="22" height={tankH - 4} rx="8" />
            </clipPath>
            <g clipPath="url(#sys-hp-tank)" fillOpacity="0.55">
              <rect x="2" y="2" width="22" height={warmH} fill="var(--hp-warm)" />
              <rect
                x="2"
                y={2 + warmH}
                width="22"
                height={tankH - 4 - warmH}
                fill="var(--hp-cold)"
              />
            </g>
          </>
        )}
        {/* tank temperature above the cylinder, clear of the pipe going in. With two sensors the lower one is below it */}
        <text x="13" y="-6" textAnchor="middle" className="sys-hp-lbl sys-hp-val">
          {dhwUpper || dhwTemp}
        </text>
        {dhwUpper && (
          <text
            x="13"
            y={tankH + 15}
            textAnchor="middle"
            className="sys-hp-lbl sys-hp-val"
          >
            {dhwTemp}
          </text>
        )}
      </g>
    </svg>
  );
};

export const HpSchematic = ({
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
  const { LL } = useI18nContext();
  const format = useFormat();
  const boilerLabel =
    items.find((i) => i.devType === 'boiler')?.typeName ??
    items.find((i) => i.devType === 'heatpump')?.typeName ??
    LL.SYS_HP_OVERVIEW();

  const activity = hpItem(items, 'hpactivity');
  const compressor = hpItem(items, 'hpcompon');
  const booster = hpItem(items, 'auxheaterstatus');
  const { kind, compressorOn, boosterOn, boosterIdx, cop } = hpStatus(items);
  const pump =
    hpItem(items, 'heatingpump') ?? findItem(items, 'heatpump:heatingpumpmod');
  // hybrid (HM200 + gas boiler): boiler:curflowtemp/rettemp are the gas boiler's, so the HP module wins
  const supply =
    hpItem(items, 'hptc1') ??
    findItem(items, 'heatpump:curflowtemp') ??
    findItem(items, 'boiler:curflowtemp');
  const ret =
    hpItem(items, 'hptc0') ??
    findItem(items, 'heatpump:rettemp') ??
    findItem(items, 'boiler:rettemp');
  const outdoor =
    findItem(items, 'boiler:outdoortemp') ??
    hpItem(items, 'hptl2') ??
    findItem(items, 'heatpump:hptl2');
  const dhwTemp = firstWithValue(
    hpItem(items, 'hptw1'),
    findItem(items, 'boiler:dhw/curtemp')
  );

  // prefer hpactivity for heating vs DHW; fall back to the switch valve
  const dhw =
    kind === 'hot_water' ||
    (kind === 'unknown' && !activity && isOn(hpItem(items, 'hpswitchvalve')));
  const heatingOn =
    kind === 'heating' ||
    kind === 'pool' ||
    kind === 'pool_heating' ||
    (kind === 'unknown' && !activity && (isOn(pump) || compressorOn));
  const defrosting = kind === 'defrost';
  const cooling = kind === 'cooling';
  // a heat pump that has cooled once has cooling counters above 0, same rule as the Cooling tab
  const canCool =
    cooling ||
    (numVal(hpItem(items, 'nrgsuppcooling')) ?? 0) > 0 ||
    (numVal(hpItem(items, 'nrgconscompcooling')) ?? 0) > 0;
  // flow of the heat carrier pump PC0: l/h, else l/min, else the volume flow of other devices
  const volumeFlow = firstWithValue(
    hpItem(items, 'pc0flow'),
    hpItem(items, 'pc0lpm'),
    hpItem(items, 'hppumpflow')
  );
  const fanSpd = firstWithValue(hpItem(items, 'fanspd'));
  const compSpd = firstWithValue(compSpdItem(items));
  const room = items.find(
    (i) => i.key === 'thermostat:hc/currtemp' && num(i) !== '–'
  );

  // warm part of the tank: none at 10 °C, all of it at the DHW setpoint (or 60 °C), whatever unit is shown
  const dhwUpper = dhwUpperItem(items);
  const dhwCur = meanTemp(dhwTemp, dhwUpper);
  const dhwSet = Math.max(30, tempOf(findItem(items, 'boiler:dhw/seltemp')) ?? 60);
  const dhwFill =
    dhwCur === undefined ? undefined : clamp01((dhwCur - 10) / (dhwSet - 10));

  const signal = inputSignals(items);
  const pvOn = signal.pvOn;
  const evuOn = signal.evuOn;

  const modeText = activity
    ? `${capLabel(activity)}: ${cap1(format(activity.dv.v, activity.dv.u))}`
    : compressorOn
      ? LL.SYS_HP_MODE_HEAT()
      : LL.SYS_HP_MODE_IDLE();

  const stateOf = (on: boolean): StatusState => (on ? 'on' : 'off');

  // utility block takes priority over PV in the status row
  const inputLabel =
    evuOn || (signal.hasEvu && !signal.hasPv)
      ? LL.SYS_HP_UTILITY_BLOCK()
      : LL.SYS_ENERGY_SOLAR();
  const inputValue = evuOn
    ? LL.SYS_HP_BLOCKED()
    : pvOn
      ? LL.SYS_HP_ACTIVE()
      : LL.SYS_HP_OFF();
  const inputActive = evuOn || pvOn;

  return (
    <Tile
      icon="heat_pump"
      title={LL.SYS_HP_OVERVIEW()}
      link={to ? { to, label: boilerLabel } : undefined}
      sub={modeText}
      pinned={pinned}
      drag={drag}
    >
      <HouseSvg
        compressorOn={compressorOn}
        boosterOn={boosterOn}
        defrost={defrosting}
        dhw={dhw}
        heating={heatingOn && !dhw && !defrosting}
        pvOn={pvOn}
        blocked={evuOn}
        flowing={isOn(pump) || compressorOn}
        supply={deg(supply)}
        ret={deg(ret)}
        flow={volumeFlow ? format(volumeFlow.dv.v, volumeFlow.dv.u) : ''}
        outdoor={deg(outdoor)}
        room={room ? deg(room) : ''}
        dhwTemp={deg(dhwTemp)}
        dhwUpper={dhwUpper ? deg(dhwUpper) : ''}
        dhwFill={dhwFill}
        fanSpeed={fanSpd ? format(fanSpd.dv.v, fanSpd.dv.u) : ''}
        fanLabel={fanSpd?.label ?? ''}
        compSpeed={compSpd ? format(compSpd.dv.v, compSpd.dv.u) : ''}
        compLabel={compSpd?.label ?? ''}
        compFrac={compressorOn ? clamp01((numVal(compSpd) ?? 0) / 100) : 0}
        cop={cop}
        copName={cooling ? LL.SYS_ENERGY_EER() : LL.SYS_ENERGY_COP()}
        copLabel={`${hpItem(items, 'hppower')?.label ?? ''} / ${hpItem(items, 'hpcurrpower')?.label ?? ''}`}
      />
      <div className="sys-hp-stats">
        <TileStat
          label={LL.SYS_ENERGY_COMPRESSOR()}
          state={stateOf(compressorOn)}
          value={
            !compressor && !activity
              ? '–'
              : compressorOn
                ? LL.SYS_HP_ACTIVE()
                : LL.SYS_HP_OFF()
          }
        />
        <TileStat
          label={LL.SYS_ENERGY_BOOSTER()}
          state={stateOf(boosterOn)}
          value={
            !booster
              ? '–'
              : boosterOn
                ? (boosterIdx > 0 && format(booster.dv.v, booster.dv.u)) ||
                  LL.SYS_HP_ACTIVE()
                : LL.SYS_HP_OFF()
          }
        />
        <TileStat
          label={inputLabel}
          state={evuOn ? 'warn' : stateOf(inputActive)}
          value={inputValue}
        />
        <TileStat
          label={LL.SYS_GROUP_HEATING()}
          state={stateOf(heatingOn && !dhw && !defrosting)}
          value={
            dhw ? LL.SYS_DHW() : heatingOn ? LL.SYS_HP_ACTIVE() : LL.SYS_HP_OFF()
          }
        />
        <TileStat
          label={LL.SYS_DHW()}
          state={stateOf(dhw)}
          value={dhw ? LL.SYS_HP_ACTIVE() : LL.SYS_HP_OFF()}
        />
        {canCool && (
          <TileStat
            label={LL.SYS_ENERGY_TAB_COOLING()}
            state={stateOf(cooling)}
            value={cooling ? LL.SYS_HP_ACTIVE() : LL.SYS_HP_OFF()}
          />
        )}
        {activity && (
          <TileStat
            label={LL.SYS_HP_DEFROST()}
            state={stateOf(defrosting)}
            value={defrosting ? LL.SYS_HP_ACTIVE() : LL.SYS_HP_OFF()}
          />
        )}
      </div>
    </Tile>
  );
};
