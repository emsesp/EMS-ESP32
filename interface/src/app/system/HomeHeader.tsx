import { useEffect } from 'react';
import { Link } from 'react-router';

import { StatusDot } from 'components/ui';
import { useI18nContext } from 'i18n/i18n-react';
import { usePersistState } from 'utils';

import { activeFaultText } from './Faults';
import { useFormat } from './ValueRow';
import { capLabel, findItem } from './model';
import type { SysItem } from './model';

// Outdoor strip + all-OK line on the Dashboard home page. Today's min/max are kept in this
// browser for the calendar day (no firmware change); humidity only when a room unit reports it.

type DayRange = { day: string; min: number; max: number };

const dayKey = (d = new Date()): string =>
  `${d.getFullYear()}-${d.getMonth() + 1}-${d.getDate()}`;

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

// one decimal like the other temperatures (some sensors send 30.29)
const r1 = (n: number): number => Math.round(n * 10) / 10;

const humidityItem = (items: readonly SysItem[]): SysItem | undefined =>
  findItem(items, 'thermostat:hc/airhumidity', 'hc1') ??
  findItem(items, 'thermostat:hc/airhumidity') ??
  findItem(items, 'thermostat:airhumidity') ??
  items.find(
    (i) =>
      i.devType === 'thermostat' &&
      (i.key.endsWith('/airhumidity') || /humidity/i.test(i.key))
  );

export const HomeHeader = ({ items }: { items: readonly SysItem[] }) => {
  const { LL } = useI18nContext();
  const format = useFormat();
  const outdoor =
    findItem(items, 'boiler:outdoortemp') ??
    findItem(items, 'thermostat:dampedoutdoortemp') ??
    findItem(items, 'boiler:hptl2');
  const outdoorN = numOf(outdoor);
  const humid = humidityItem(items);
  const fault = activeFaultText(items);

  const [range, setRange] = usePersistState<DayRange | null>(
    null,
    'outdoor-day-range'
  );

  useEffect(() => {
    if (outdoorN === undefined) return;
    const day = dayKey();
    if (!range || range.day !== day) {
      setRange({ day, min: outdoorN, max: outdoorN });
      return;
    }
    if (outdoorN < range.min || outdoorN > range.max) {
      setRange({
        day,
        min: Math.min(range.min, outdoorN),
        max: Math.max(range.max, outdoorN)
      });
    }
  }, [outdoorN, range, setRange]);

  // a range only says something once the temperature has moved today
  const today =
    range && range.day === dayKey() && r1(range.min) !== r1(range.max)
      ? range
      : null;
  const show =
    outdoor ||
    humid ||
    findItem(items, 'boiler:errorcode') ||
    findItem(items, 'thermostat:errorcode');
  if (!show) return null;

  return (
    <div className="sys-home-header">
      <div className="sys-home-weather">
        {outdoor && (
          <span>
            <strong>
              {format(
                outdoorN === undefined ? outdoor.dv.v : r1(outdoorN),
                outdoor.dv.u
              ) || '–'}
            </strong>
            {LL.SYS_OUTDOOR()}
            {today && (
              <span className="sys-home-outdoor-range">
                {LL.SYS_OUTDOOR_TODAY({
                  min:
                    format(r1(today.min), outdoor.dv.u).replace(/\s*°C?$/, '') ||
                    String(r1(today.min)),
                  max:
                    format(r1(today.max), outdoor.dv.u).replace(/\s*°C?$/, '') ||
                    String(r1(today.max))
                })}
              </span>
            )}
          </span>
        )}
        {humid && (
          <span>
            <strong>{format(humid.dv.v, humid.dv.u) || '–'}</strong>
            {humid.label ? capLabel(humid) : LL.SYS_HUMIDITY()}
          </span>
        )}
      </div>
      <Link
        to="/dashboard/service"
        className={fault ? 'sys-home-ok warn' : 'sys-home-ok ok'}
      >
        <StatusDot state={fault ? 'warn' : 'ok'} />
        {fault ? LL.SYS_ACTIVE_FAULT({ code: fault }) : LL.SYS_NO_ACTIVE_FAULTS()}
      </Link>
    </div>
  );
};
