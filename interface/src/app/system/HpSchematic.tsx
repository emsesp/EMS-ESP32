import type { ReactNode } from 'react';

import { StatusDot } from 'components/ui';
import type { StatusState } from 'components/ui';
import { useI18nContext } from 'i18n/i18n-react';

import { Tile, type TileDrag } from './Tiles';
import { useFormat } from './ValueRow';
import { findItem, str } from './model';
import type { SysItem } from './model';

// Heat-pump system overview: a simple house schematic driven by live boiler:hp* values,
// plus a 2-column status grid. Own artwork — not a copy of Buderus illustrations.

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

export const hasHpSchematic = (items: readonly SysItem[]): boolean =>
  !!(findItem(items, 'boiler:hpcompon') ?? findItem(items, 'boiler:hpactivity'));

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
        stroke="var(--border)"
      />
      <circle
        cx="20"
        cy="20"
        r="10"
        fill="none"
        stroke={compressorOn ? 'var(--primary)' : 'var(--text-3)'}
        strokeWidth="2"
        className={compressorOn ? 'sys-hp-spin' : undefined}
      />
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
  const f = (key: string) => findItem(items, key);

  const activity = f('boiler:hpactivity');
  const compressor = f('boiler:hpcompon');
  const booster = f('boiler:auxheaterstatus');
  const valve = f('boiler:hpswitchvalve');
  const pump = f('boiler:heatingpump');
  const pv = f('boiler:pvraiseheat') ?? f('thermostat:pvraiseheat');
  const defrost = f('boiler:hpdefrostpossible');
  const supply = f('boiler:hptc1') ?? f('boiler:curflowtemp');
  const ret = f('boiler:hptc0') ?? f('boiler:rettemp');
  const outdoor = f('boiler:outdoortemp') ?? f('boiler:hptl2');
  const dhwTemp = f('boiler:dhw/curtemp');

  const compressorOn = isOn(compressor);
  const boosterOn = isOn(booster);
  const dhw = isOn(valve); // switch valve on → DHW on most EMS plus HPs
  const heatingOn = isOn(pump) || compressorOn;
  const pvOn = isOn(pv) || (typeof pv?.dv.v === 'number' && pv.dv.v > 0);

  const modeText = activity
    ? `${activity.label}: ${format(activity.dv.v, activity.dv.u)}`
    : compressorOn
      ? LL.SYS_HP_MODE_HEAT()
      : LL.SYS_HP_MODE_IDLE();

  const stateOf = (on: boolean): StatusState => (on ? 'warn' : 'off');

  return (
    <Tile
      icon="heat_pump"
      title={LL.SYS_HP_OVERVIEW()}
      link={to ? { to, label: LL.SYS_ENERGY() } : undefined}
      sub={modeText}
      pinned={pinned}
      drag={drag}
    >
      <HouseSvg
        compressorOn={compressorOn}
        boosterOn={boosterOn}
        dhw={dhw}
        pvOn={pvOn}
        heatingOn={heatingOn}
        supply={num(supply)}
        ret={num(ret)}
        outdoor={num(outdoor)}
        dhwTemp={num(dhwTemp)}
      />
      <div className="sys-hp-stats">
        <TileStat
          label={LL.SYS_ENERGY_COMPRESSOR()}
          state={stateOf(compressorOn)}
          value={compressor ? format(compressor.dv.v, compressor.dv.u) || '–' : '–'}
        />
        <TileStat
          label={LL.SYS_ENERGY_BOOSTER()}
          state={stateOf(boosterOn)}
          value={booster ? format(booster.dv.v, booster.dv.u) || '–' : '–'}
        />
        <TileStat
          label={LL.SYS_ENERGY_SOLAR()}
          state={stateOf(pvOn)}
          value={
            pvOn
              ? LL.SYS_HP_ACTIVE()
              : pv
                ? format(pv.dv.v, pv.dv.u) || LL.SYS_HP_OFF()
                : LL.SYS_HP_OFF()
          }
        />
        <TileStat
          label={LL.SYS_GROUP_HEATING()}
          state={stateOf(heatingOn && !dhw)}
          value={
            dhw ? LL.SYS_DHW() : heatingOn ? LL.SYS_HP_ACTIVE() : LL.SYS_HP_OFF()
          }
        />
        <TileStat
          label={LL.SYS_DHW()}
          state={stateOf(dhw)}
          value={dhw ? LL.SYS_HP_ACTIVE() : LL.SYS_HP_OFF()}
        />
        {defrost && (
          <TileStat
            label={LL.SYS_HP_DEFROST()}
            state={isOn(defrost) ? 'warn' : 'off'}
            value={format(defrost.dv.v, defrost.dv.u) || '–'}
          />
        )}
      </div>
    </Tile>
  );
};
