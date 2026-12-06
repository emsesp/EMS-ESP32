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

/** Map hpactivity by option index (works for any UI language / index enum format). */
const activityKind = (activity: SysItem | undefined): HpAct => {
  if (!activity) return 'unknown';
  const { n, v, l } = activity.dv;
  let idx = -1;
  if (typeof n === 'number' && Number.isFinite(n)) {
    idx = Math.trunc(n);
  } else if (l?.length) {
    idx = l.indexOf(str(v).trim());
  }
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
  dhw,
  pvOn,
  blocked,
  heatingOn,
  supply,
  ret,
  outdoor,
  dhwTemp
}: {
  compressorOn: boolean;
  boosterOn: boolean;
  dhw: boolean;
  pvOn: boolean;
  blocked: boolean;
  heatingOn: boolean;
  supply: string;
  ret: string;
  outdoor: string;
  dhwTemp: string;
}) => (
  <svg className="sys-hp-svg" viewBox="0 0 320 200" role="img" aria-hidden>
    {/* ground */}
    <rect x="0" y="170" width="320" height="30" fill="var(--fill)" />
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
      stroke={pvOn ? '#ffd54f' : 'var(--text-3)'}
      strokeWidth={pvOn ? 3 : 1.5}
      strokeDasharray={pvOn ? '6 3' : undefined}
    />
    {pvOn && (
      <line
        x1="200"
        y1="70"
        x2="200"
        y2="120"
        stroke="#ffd54f"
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
      <circle
        cx="20"
        cy="20"
        r="10"
        fill="none"
        stroke={
          blocked
            ? 'var(--warning)'
            : compressorOn
              ? 'var(--primary)'
              : 'var(--text-3)'
        }
        strokeWidth="2"
        className={compressorOn && !blocked ? 'sys-hp-spin' : undefined}
      />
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
      <text x="20" y="52" textAnchor="middle" className="sys-hp-lbl">
        {outdoor}°
      </text>
    </g>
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
      <text x="14" y="70" textAnchor="middle" className="sys-hp-lbl">
        {dhwTemp}°
      </text>
    </g>
    {/* underfloor / heating circuit */}
    <path
      d="M95 155 Q160 145 225 155"
      fill="none"
      stroke={heatingOn && !dhw ? '#e57373' : 'var(--text-3)'}
      strokeWidth={heatingOn && !dhw ? 2.5 : 1}
      strokeDasharray={heatingOn && !dhw ? undefined : '4 3'}
    />
    {/* supply / return labels */}
    <text x="100" y="125" className="sys-hp-lbl" fill="#e57373">
      {supply}°
    </text>
    <text x="100" y="138" className="sys-hp-lbl" fill="#64b5f6">
      {ret}°
    </text>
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
  const dhwTemp = findItem(items, 'boiler:dhw/curtemp');

  const running =
    kind === 'heating' ||
    kind === 'cooling' ||
    kind === 'hot_water' ||
    kind === 'pool' ||
    kind === 'pool_heating' ||
    kind === 'defrost';
  const compressorOn = isOn(compressor) || running;
  const boosterOn = isOn(booster);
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
        compressorOn={compressorOn && !defrosting && !evuOn}
        boosterOn={boosterOn}
        dhw={dhw}
        pvOn={pvOn}
        blocked={evuOn}
        heatingOn={heatingOn}
        supply={num(supply)}
        ret={num(ret)}
        outdoor={num(outdoor)}
        dhwTemp={num(dhwTemp)}
      />
      <div className="sys-hp-stats">
        <TileStat
          label={LL.SYS_ENERGY_COMPRESSOR()}
          state={stateOf(compressorOn && !defrosting && !evuOn)}
          value={compressor ? format(compressor.dv.v, compressor.dv.u) || '–' : '–'}
        />
        <TileStat
          label={LL.SYS_ENERGY_BOOSTER()}
          state={stateOf(boosterOn)}
          value={booster ? format(booster.dv.v, booster.dv.u) || '–' : '–'}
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
