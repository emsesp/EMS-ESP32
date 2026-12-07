import type { ReactNode } from 'react';

import { StatusDot } from 'components/ui';
import type { StatusState } from 'components/ui';
import { useI18nContext } from 'i18n/i18n-react';

import { Tile, type TileDrag } from './Tiles';
import { useFormat } from './ValueRow';
import { findItem, str } from './model';
import type { SysItem } from './model';

// Heat-pump system overview: a simple house schematic driven by live boiler:hp* /
// heatpump:* values, plus a 2-column status grid. Own artwork - not a copy of Buderus.

const ON = new Set([
  'on',
  'an',
  'aan',
  'på',
  'włączono',
  'wł.',
  'açık',
  'zap',
  'be',
  'вкл.',
  'true',
  '1',
  'aktiv',
  'active'
]);

const isOn = (item: SysItem | undefined): boolean => {
  if (!item) return false;
  const v = item.dv.v;
  if (typeof v === 'number') return v > 0;
  return ON.has(str(v).trim().toLowerCase());
};

const num = (item: SysItem | undefined): string => {
  if (!item) return '–';
  const v = item.dv.v;
  if (typeof v === 'number' && Number.isFinite(v)) return String(v);
  if (typeof v === 'string' && v.trim()) return v;
  return '–';
};

/** A temperature label: no degree sign when there is no value. */
const deg = (item: SysItem | undefined): string => {
  const v = num(item);
  return v === '–' ? v : `${v}°`;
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

const HouseSvg = ({
  compressorOn,
  boosterOn,
  defrost,
  dhw,
  pvOn,
  blocked,
  flowing,
  supply,
  ret,
  flow,
  outdoor,
  dhwTemp,
  fanSpeed,
  fanLabel,
  compSpeed,
  compLabel
}: {
  compressorOn: boolean;
  boosterOn: boolean;
  defrost: boolean;
  dhw: boolean;
  pvOn: boolean;
  blocked: boolean;
  flowing: boolean;
  supply: string;
  ret: string;
  flow: string;
  outdoor: string;
  dhwTemp: string;
  fanSpeed: string;
  fanLabel: string;
  compSpeed: string;
  compLabel: string;
}) => (
  <svg className="sys-hp-svg" viewBox="0 0 320 200" role="img" aria-hidden>
    {/* ground */}
    <rect x="0" y="170" width="320" height="30" fill="var(--fill)" />
    {/* outdoor temperature, top left like a weather reading */}
    <text x="4" y="14" className="sys-hp-lbl sys-hp-val">
      {outdoor}
    </text>
    {/* house body */}
    <path
      d="M70 100 L160 40 L250 100 L250 170 L70 170 Z"
      fill="var(--paper-2)"
      stroke="var(--border)"
      strokeWidth="1.5"
    />
    {/* roof PV */}
    <path
      d="M85 95 L160 45 L235 95"
      fill="none"
      stroke={pvOn ? 'var(--hp-pv)' : 'var(--text-3)'}
      strokeWidth={pvOn ? 3 : 1.5}
      strokeDasharray={pvOn ? '6 3' : undefined}
    />
    {pvOn && (
      <line
        x1="200"
        y1="70"
        x2="200"
        y2="120"
        stroke="var(--hp-pv)"
        strokeWidth="1.5"
        strokeDasharray="4 3"
      />
    )}
    {/* outdoor unit */}
    <g transform="translate(20,120)">
      <rect
        width="40"
        height="40"
        rx="3"
        fill="var(--paper)"
        stroke={blocked ? 'var(--warning)' : 'var(--border)'}
        strokeWidth={blocked ? 2 : 1}
      />
      {/* fan: a circle with blades, so the rotation can be seen */}
      <g
        fill="none"
        stroke={
          blocked
            ? 'var(--warning)'
            : defrost
              ? 'var(--hp-cold)'
              : compressorOn
                ? 'var(--primary)'
                : 'var(--text-3)'
        }
        strokeWidth="2"
        className={compressorOn && !blocked ? 'sys-hp-spin' : undefined}
      >
        <circle cx="20" cy="20" r="10" />
        <path d="M20 10 L20 30 M10 20 L30 20" strokeWidth="1.5" />
      </g>
      {defrost && (
        <text x="35" y="10" textAnchor="middle" className="sys-hp-lbl cold">
          {'\u2744\uFE0E'}
        </text>
      )}
      {blocked && (
        <line
          x1="8"
          y1="8"
          x2="32"
          y2="32"
          stroke="var(--warning)"
          strokeWidth="2"
        />
      )}
      {/* fan speed above, compressor speed below the outdoor unit */}
      {fanSpeed && (
        <text x="20" y="-6" textAnchor="middle" className="sys-hp-lbl sys-hp-val">
          <title>{fanLabel}</title>
          {fanSpeed}
        </text>
      )}
      {compSpeed && (
        <text x="20" y="52" textAnchor="middle" className="sys-hp-lbl sys-hp-val">
          <title>{compLabel}</title>
          {compSpeed}
        </text>
      )}
    </g>
    {/* water pipes between outdoor and indoor unit: supply (warm) on top, return (cold) below,
        coloured while water flows; temperatures above and below, volume flow in between */}
    <line
      x1="60"
      y1="128"
      x2="130"
      y2="128"
      stroke={flowing ? 'var(--hp-warm)' : 'var(--text-3)'}
      strokeWidth={flowing ? 2 : 1}
    />
    <line
      x1="60"
      y1="151"
      x2="130"
      y2="151"
      stroke={flowing ? 'var(--hp-cold)' : 'var(--text-3)'}
      strokeWidth={flowing ? 2 : 1}
    />
    <text x="95" y="123" textAnchor="middle" className="sys-hp-lbl warm">
      {supply}
    </text>
    {flow && (
      <text x="95" y="143" textAnchor="middle" className="sys-hp-lbl">
        {flow}
      </text>
    )}
    <text x="95" y="163" textAnchor="middle" className="sys-hp-lbl cold">
      {ret}
    </text>
    {/* line from the indoor unit to the DHW cylinder */}
    <path
      d="M190 137 L210 137"
      fill="none"
      stroke={dhw ? 'var(--primary)' : 'var(--text-3)'}
      strokeWidth={dhw ? 2 : 1}
    />
    {/* indoor unit / booster */}
    <g transform="translate(130,115)">
      <rect
        width="60"
        height="45"
        rx="3"
        fill={boosterOn ? 'var(--warning-soft)' : 'var(--paper)'}
        stroke={boosterOn ? 'var(--warning)' : 'var(--border)'}
        strokeWidth={boosterOn ? 2 : 1}
      />
      <text x="30" y="27" textAnchor="middle" className="sys-hp-lbl">
        HP
      </text>
    </g>
    {/* DHW cylinder */}
    <g transform="translate(210,105)">
      <rect
        width="28"
        height="55"
        rx="10"
        fill={dhw ? 'var(--primary-soft)' : 'var(--paper)'}
        stroke={dhw ? 'var(--primary)' : 'var(--border)'}
        strokeWidth={dhw ? 2 : 1}
      />
      {/* tank temperature in the middle of the cylinder */}
      <text
        x="14"
        y="27.5"
        textAnchor="middle"
        dominantBaseline="central"
        className="sys-hp-lbl sys-hp-val"
      >
        {dhwTemp}
      </text>
    </g>
  </svg>
);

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
  const kind = activityKind(activity);
  const compressor = hpItem(items, 'hpcompon');
  const booster = hpItem(items, 'auxheaterstatus');
  const pump =
    hpItem(items, 'heatingpump') ?? findItem(items, 'heatpump:heatingpumpmod');
  const supply =
    hpItem(items, 'hptc1') ??
    findItem(items, 'boiler:curflowtemp') ??
    findItem(items, 'heatpump:curflowtemp');
  const ret =
    hpItem(items, 'hptc0') ??
    findItem(items, 'boiler:rettemp') ??
    findItem(items, 'heatpump:rettemp');
  const outdoor =
    findItem(items, 'boiler:outdoortemp') ??
    hpItem(items, 'hptl2') ??
    findItem(items, 'heatpump:hptl2');
  const dhwTemp = firstWithValue(
    findItem(items, 'boiler:dhw/curtemp'),
    hpItem(items, 'hptw1')
  );

  const running =
    kind === 'heating' ||
    kind === 'cooling' ||
    kind === 'hot_water' ||
    kind === 'pool' ||
    kind === 'pool_heating' ||
    kind === 'defrost';
  const compressorOn = isOn(compressor) || running;
  // auxheaterstatus is an hpactivity enum: option 0 is "none", the rest name what it heats
  const boosterIdx = enumIndex(booster);
  const boosterOn = boosterIdx >= 0 ? boosterIdx > 0 : isOn(booster);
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
  // flow of the heat carrier pump PC0: l/h, else l/min, else the volume flow of other devices
  const volumeFlow = firstWithValue(
    hpItem(items, 'pc0flow'),
    hpItem(items, 'pc0lpm'),
    hpItem(items, 'hppumpflow')
  );
  const fanSpd = firstWithValue(hpItem(items, 'fanspd'));
  const compSpd = firstWithValue(hpItem(items, 'hpcompspd'));

  const signal = inputSignals(items);
  const pvOn = signal.pvOn;
  const evuOn = signal.evuOn;

  const modeText = activity
    ? `${activity.label}: ${format(activity.dv.v, activity.dv.u)}`
    : compressorOn
      ? LL.SYS_HP_MODE_HEAT()
      : LL.SYS_HP_MODE_IDLE();

  const stateOf = (on: boolean): StatusState => (on ? 'warn' : 'off');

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
        compressorOn={compressorOn && !evuOn}
        boosterOn={boosterOn}
        defrost={defrosting}
        dhw={dhw}
        pvOn={pvOn}
        blocked={evuOn}
        flowing={isOn(pump) || (compressorOn && !evuOn)}
        supply={deg(supply)}
        ret={deg(ret)}
        flow={volumeFlow ? format(volumeFlow.dv.v, volumeFlow.dv.u) : ''}
        outdoor={deg(outdoor)}
        dhwTemp={deg(dhwTemp)}
        fanSpeed={fanSpd ? format(fanSpd.dv.v, fanSpd.dv.u) : ''}
        fanLabel={fanSpd?.label ?? ''}
        compSpeed={compSpd ? format(compSpd.dv.v, compSpd.dv.u) : ''}
        compLabel={compSpd?.label ?? ''}
      />
      <div className="sys-hp-stats">
        <TileStat
          label={LL.SYS_ENERGY_COMPRESSOR()}
          state={stateOf(compressorOn && !evuOn)}
          value={
            !compressor && !activity
              ? '–'
              : compressorOn && !evuOn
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
          state={stateOf(inputActive)}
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
        {activity && (
          <TileStat
            label={LL.SYS_HP_DEFROST()}
            state={defrosting ? 'warn' : 'off'}
            value={defrosting ? LL.SYS_HP_ACTIVE() : LL.SYS_HP_OFF()}
          />
        )}
      </div>
    </Tile>
  );
};
