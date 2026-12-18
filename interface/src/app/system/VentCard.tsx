import type { ReactNode } from 'react';

import { StatusDot, Tag } from 'components/ui';
import { useI18nContext } from 'i18n/i18n-react';

import { DeviceValueUOM } from '../main/types';
import { Kv, Tile, type TileDrag } from './Tiles';
import { useFormat } from './ValueRow';
import { cap1, capLabel, findItem, isOn } from './model';
import type { SysItem } from './model';

// Ventilation unit with heat recovery: the four air temperatures around the heat exchanger, the
// efficiency worked out from them, both fans and the power values. Own artwork, like HpSchematic.

const v = (items: readonly SysItem[], short: string): SysItem | undefined =>
  findItem(items, `ventilation:${short}`);

const numVal = (item: SysItem | undefined): number | undefined => {
  const n = item?.dv.v;
  return typeof n === 'number' && Number.isFinite(n) ? n : undefined;
};

export const hasVentSchematic = (items: readonly SysItem[]): boolean =>
  !!v(items, 'outfresh') && !!v(items, 'infresh');

// (supply − outdoor) ÷ (extract − outdoor); left out when inside and outside are too close to tell
export const ventEfficiency = (
  outdoor?: number,
  supply?: number,
  extract?: number
): number | undefined => {
  if (outdoor === undefined || supply === undefined || extract === undefined)
    return undefined;
  const span = extract - outdoor;
  if (Math.abs(span) < 3) return undefined;
  const eff = (supply - outdoor) / span;
  return eff >= 0 && eff <= 1.05 ? Math.min(eff, 1) : undefined;
};

const Air = ({
  temp,
  humidity,
  color,
  right
}: {
  temp: SysItem | undefined;
  humidity: SysItem | undefined;
  color: string;
  right?: boolean;
}) => {
  const format = useFormat();
  return (
    <div className={right ? 'sys-vent-air right' : 'sys-vent-air'}>
      <div className="sys-vent-air-lbl">
        <span className="sys-vent-swatch" style={{ background: color }} />
        {temp ? capLabel(temp) : '–'}
      </div>
      <div className="sys-vent-air-val">
        {temp ? format(temp.dv.v, temp.dv.u) : '–'}
      </div>
      {humidity && (
        <div className="sys-vent-air-sub">
          {format(humidity.dv.v, humidity.dv.u)}
        </div>
      )}
    </div>
  );
};

const Fan = ({
  title,
  speed,
  flow,
  rpm,
  right
}: {
  title: string;
  speed: SysItem | undefined;
  flow: SysItem | undefined;
  rpm: SysItem | undefined;
  right?: boolean;
}) => {
  const format = useFormat();
  // the firmware sends the airflow without a unit, it is in its name
  const flowText =
    flow &&
    format(flow.dv.v, flow.dv.u) +
      (flow.dv.u === DeviceValueUOM.NONE ? ' m³/h' : '');
  const main = [speed && format(speed.dv.v, speed.dv.u), flowText]
    .filter(Boolean)
    .join(' · ');
  if (!main && !rpm) return null;
  return (
    <div className={right ? 'sys-vent-fan right' : 'sys-vent-fan'}>
      <div className="sys-vent-fan-lbl">{title}</div>
      <div className="sys-vent-fan-val">{main || '–'}</div>
      {rpm && (
        <div className="sys-vent-fan-lbl">{format(rpm.dv.v, rpm.dv.u)} rpm</div>
      )}
    </div>
  );
};

export const VentCard = ({
  items,
  title,
  to,
  pinned,
  drag
}: {
  items: readonly SysItem[];
  title: string;
  to?: string | undefined;
  pinned?: ReactNode;
  drag?: TileDrag | undefined;
}) => {
  const { LL } = useI18nContext();
  const format = useFormat();
  const outdoor = v(items, 'outfresh');
  const supply = v(items, 'infresh');
  const extract = v(items, 'inexhaust');
  const exhaust = v(items, 'outexhaust');
  const mode = v(items, 'ventmode');
  const bypass = v(items, 'bypass');
  const preheater = v(items, 'extelpreheater');
  const eff = ventEfficiency(numVal(outdoor), numVal(supply), numVal(extract));
  const effText = eff === undefined ? '' : `${Math.round(eff * 100)} %`;
  const rows = [
    v(items, 'heatrecoverypower'),
    v(items, 'ventpower'),
    v(items, 'filterremainingtime')
  ];

  return (
    <Tile
      icon="mode_fan"
      title={title}
      link={to ? { to, label: title } : undefined}
      pinned={pinned}
      drag={drag}
      sub={
        mode && (
          <>
            <StatusDot state="on" />
            {cap1(format(mode.dv.v, mode.dv.u))}
          </>
        )
      }
      summary={supply && format(supply.dv.v, supply.dv.u)}
    >
      {(bypass || preheater) && (
        <div className="sys-vent-tags">
          {bypass && (
            <Tag kind={isOn(bypass) ? 'warn' : 'muted'}>{capLabel(bypass)}</Tag>
          )}
          {preheater && (
            <Tag kind={isOn(preheater) ? 'warn' : 'muted'}>
              {LL.SYS_VENT_PREHEATER()}
            </Tag>
          )}
        </div>
      )}
      <div className="sys-vent">
        <Air
          temp={extract}
          humidity={v(items, 'inexhausthumidity')}
          color="var(--vent-extract)"
        />
        <svg
          className="sys-vent-svg"
          viewBox="0 0 112 150"
          role="img"
          aria-label={
            effText
              ? `${LL.SYS_VENT_EFFICIENCY()} ${effText}`
              : LL.SYS_VENT_EFFICIENCY()
          }
        >
          <polygon
            points="56,12 100,38 100,112 56,138 12,112 12,38"
            fill="var(--fill)"
            stroke="var(--border)"
            strokeWidth="1.5"
          />
          <path
            d="M4 24 L108 126"
            stroke="var(--vent-extract)"
            strokeWidth="4"
            strokeLinecap="round"
          />
          <path
            d="M108 24 L4 126"
            stroke="var(--vent-outdoor)"
            strokeWidth="4"
            strokeLinecap="round"
          />
          {effText && (
            <g>
              <title>{LL.SYS_VENT_EFFICIENCY()}</title>
              <rect
                x="28"
                y="62"
                width="56"
                height="26"
                rx="13"
                fill="var(--paper)"
                stroke="var(--border)"
              />
              <text x="56" y="80" textAnchor="middle" className="sys-vent-eff">
                {effText}
              </text>
            </g>
          )}
        </svg>
        <Air
          temp={outdoor}
          humidity={v(items, 'outfreshhumidity')}
          color="var(--vent-outdoor)"
          right
        />
        <Air
          temp={supply}
          humidity={v(items, 'infreshhumidity')}
          color="var(--vent-supply)"
        />
        <Air
          temp={exhaust}
          humidity={v(items, 'outexhausthumidity')}
          color="var(--vent-exhaust)"
          right
        />
      </div>
      <div className="sys-vent-fans">
        <Fan
          title={LL.SYS_VENT_SUPPLY_FAN()}
          speed={v(items, 'ventinspeed')}
          flow={v(items, 'ventinflow')}
          rpm={v(items, 'ventinrpm')}
        />
        <Fan
          title={LL.SYS_VENT_EXTRACT_FAN()}
          speed={v(items, 'ventoutspeed')}
          flow={v(items, 'ventoutflow')}
          rpm={v(items, 'ventoutrpm')}
          right
        />
      </div>
      <div className="sys-kv">
        {rows.map((i) => i && <Kv key={i.uid} label={i.label} item={i} />)}
      </div>
    </Tile>
  );
};
