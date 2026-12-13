import {
  type ReactNode,
  createContext,
  useContext,
  useEffect,
  useState
} from 'react';
import { createPortal } from 'react-dom';
import { Link } from 'react-router';

import { type EnergyHistory, readEnergyHistory } from 'api/app';

import { DeviceValueUOM } from 'app/main/types';
import { StatusDot } from 'components/ui';
import { useI18nContext } from 'i18n/i18n-react';

import { activeFaultText } from './Faults';
import { parseLastCode } from './faultLookup';
import { useFormat } from './ValueRow';
import { fromC, tempOf } from './heatcurve';
import { capLabel, findItem } from './model';
import type { SysItem } from './model';

// Outdoor strip + all-OK line on the Dashboard home page. Today's min/max come from the
// firmware's energy history (sampled since midnight or boot); humidity only when a room unit reports it.

export type DayRange = { min: number; max: number };

// SystemMenu puts an element at the right end of the page title and provides it here; null until it exists
export const TitleSlotContext = createContext<HTMLElement | null>(null);

// controls of a Dashboard page (Edit layout) next to its title instead of in a row of their own
export const TitleActions = ({ children }: { children: ReactNode }) => {
  const slot = useContext(TitleSlotContext);
  return slot ? createPortal(children, slot) : null;
};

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

// the header and every heat curve card want today's range: one request a minute between them
let todayReq: { at: number; p: Promise<EnergyHistory> } | undefined;
const loadToday = (): Promise<EnergyHistory> => {
  if (!todayReq || Date.now() - todayReq.at > 60_000) {
    const p = readEnergyHistory('day', 1).send();
    todayReq = { at: Date.now(), p };
    p.catch(() => {
      if (todayReq?.p === p) todayReq = undefined;
    });
  }
  return todayReq.p;
};

// today's outdoor min/max from the firmware (none on 4 MB boards), widened by the live value
export const useOutdoorToday = (
  live: number | undefined,
  enabled = true
): DayRange | null => {
  const [history, setHistory] = useState<EnergyHistory>();
  useEffect(() => {
    if (!enabled) return;
    let alive = true;
    loadToday()
      .then((h) => alive && setHistory(h))
      .catch(() => undefined);
    return () => {
      alive = false;
    };
  }, [enabled]);
  const todayPt = history?.points?.find((p) => p.t === 'today');
  const iMin = history?.counters?.indexOf('t_min') ?? -1;
  const iMax = history?.counters?.indexOf('t_max') ?? -1;
  const lo = iMin >= 0 ? todayPt?.v?.[iMin] : undefined;
  const hi = iMax >= 0 ? todayPt?.v?.[iMax] : undefined;
  // the live value can be newer than the last 10-minute sample
  const range: DayRange | null =
    typeof lo === 'number' && typeof hi === 'number'
      ? {
          min: live === undefined ? lo : Math.min(lo, live),
          max: live === undefined ? hi : Math.max(hi, live)
        }
      : null;
  // a range only says something once the temperature has moved today
  return range && r1(range.min) !== r1(range.max) ? range : null;
};

export const HomeHeader = ({ items }: { items: readonly SysItem[] }) => {
  const { LL } = useI18nContext();
  const format = useFormat();
  const outdoor =
    findItem(items, 'boiler:outdoortemp') ??
    findItem(items, 'thermostat:dampedoutdoortemp') ??
    findItem(items, 'boiler:hptl2');
  const outdoorN = numOf(outdoor);
  const humid = humidityItem(items);
  // the error code can be missing while the fault history still has an open one ("- now")
  const open = ['boiler:lastcode', 'thermostat:lastcode']
    .map((key) => parseLastCode(findItem(items, key)?.dv.v))
    .find((p) => p !== null && /-\s*now$/i.test(p.span));
  const fault = activeFaultText(items) ?? (open ? `${open.code}(${open.add})` : null);
  // the history is in °C, the live value in the unit set on the gateway
  const fahrenheit = outdoor?.dv.u === DeviceValueUOM.FAHRENHEIT;
  const today = useOutdoorToday(tempOf(outdoor), !!outdoor);
  const rangeText = (c: number): string => {
    const v = r1(fromC(c, fahrenheit));
    return format(v, outdoor?.dv.u).replace(/\s*°[CF]?$/, '') || String(v);
  };
  // the error code is only sent once the device reported one, so the last code also says faults are reported
  const show =
    outdoor ||
    humid ||
    ['boiler', 'thermostat'].some(
      (dev) =>
        findItem(items, `${dev}:errorcode`) || findItem(items, `${dev}:lastcode`)
    );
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
                  min: rangeText(today.min),
                  max: rangeText(today.max)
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
