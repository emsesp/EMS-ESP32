import { DeviceValueUOM } from 'app/main/types';

import { findItem, str } from './model';
import type { SysItem } from './model';

// Heat curve of a heating circuit (flow temperature against outdoor temperature), worked out
// from the thermostat's settings. RC300/RC310 in "outside basepoint" mode use a straight line
// from the base point (+20 °C outdoor) to the design point; the weather-compensated mode of the
// RC300 family and RC30/RC35 bends the curve by the radiator exponent, which isn't documented,
// so that curve is an estimate. RC20/RC25 have no design point; Junkers and CR120/RC100 use
// other control modes. Those get no curve.

export const CURVE_FROM = -20;
export const CURVE_TO = 20;
// room setpoint the thermostat's curve is defined for, fitted to BC400 readings (#3596)
const REF_ROOM = 21;
// outdoor temperature of the base point, and the top of the design span
const BASE_OUT = 20;
// live point further than this from the curve gets a note
export const CURVE_DIFF_NOTE = 3;
// width (K) over which the comfort offset fades in above the comfort point
const COMFORT_FADE = 5;

export interface HeatCurve {
  devId: number; // the thermostat the settings come from
  linear: boolean; // straight line from the base point, else the estimated bent curve
  room: number; // room setpoint the curve is drawn for
  design: number; // flow at the design outdoor temperature
  minExt: number; // design (lowest) outdoor temperature
  base?: number | undefined; // flow at +20 °C outdoor, linear mode only
  exponent: number;
  offset: number;
  comfortTemp?: number | undefined; // outdoor temperature of the full comfort offset, linear mode only
  comfortOffset: number;
  minFlow?: number | undefined;
  maxFlow?: number | undefined;
  summer?: number | undefined; // heating stops above this outdoor temperature
  fahrenheit: boolean; // the gateway sends °F; the curve itself is worked out in °C
}

export const numOf = (item: SysItem | undefined): number | undefined => {
  if (!item) return undefined;
  const v = item.dv.v;
  if (typeof v === 'number' && Number.isFinite(v)) return v;
  if (typeof v === 'string' && v.trim() !== '') {
    const n = Number(v.replace(',', '.'));
    return Number.isFinite(n) ? n : undefined;
  }
  return undefined;
};

// a temperature in °C; with Fahrenheit set, absolute values are converted and differences (K) scaled
export const tempOf = (
  item: SysItem | undefined,
  diff = false
): number | undefined => {
  const n = numOf(item);
  if (n === undefined || item?.dv.u !== DeviceValueUOM.FAHRENHEIT) return n;
  return diff ? n / 1.8 : (n - 32) / 1.8;
};

// the mean of a tank's sensors in °C, just the first without a second one
export const meanTemp = (
  item: SysItem | undefined,
  second: SysItem | undefined
): number | undefined => {
  const a = tempOf(item);
  const b = tempOf(second);
  return a === undefined || b === undefined ? a : (a + b) / 2;
};

export const fromC = (c: number, fahrenheit: boolean, diff = false): number =>
  fahrenheit ? (diff ? c * 1.8 : c * 1.8 + 32) : c;

// raw enum index; enums reach the UI translated
const enumIndex = (item: SysItem | undefined): number | undefined => {
  if (!item) return undefined;
  const { n, v, l } = item.dv;
  if (typeof n === 'number' && Number.isFinite(n)) return Math.trunc(n);
  const i = l?.indexOf(str(v).trim()) ?? -1;
  return i >= 0 ? i : undefined;
};

export const readHeatCurve = (
  items: readonly SysItem[],
  tag: string
): HeatCurve | null => {
  // every value from the thermostat that has the design point; a remote can share the circuit
  const designItem = findItem(items, 'thermostat:hc/designtemp', tag);
  if (!designItem) return null;
  const devId = designItem.devId;
  const own = (key: string, t?: string) =>
    items.find(
      (i) =>
        i.devId === devId &&
        i.key === `thermostat:${key}` &&
        (t === undefined || i.tag === t)
    );
  const f = (key: string) => own(`hc/${key}`, tag);
  const design = tempOf(designItem);
  const minExt = tempOf(own('minexttemp'));
  if (design === undefined || minExt === undefined || minExt >= BASE_OUT - 5)
    return null;
  if (design <= REF_ROOM) return null;
  // Junkers FW/FR (enum_controlmode3: off, unmixed, unmixedIPM, mixed) define the curve
  // differently; only they register roomsensor
  const controlItem = f('controlmode');
  const controlOpts = controlItem?.dv.l?.length;
  if (f('roomsensor') || controlOpts === 4) return null;
  // CR120/RC100 (enum_controlmode: optimized, simple, ...) aren't known to follow this curve
  if (controlOpts === 5) return null;
  // enum_heatingtype (RC300, RC35): off, radiator, convector, floor
  const type = enumIndex(f('heatingtype'));
  if (type === 0) return null;
  const rc300 = !!f('baseflowtemp') || !!f('comftemp') || controlOpts === 6;
  // RC300 enum_controlmode1: weather_compensated, outside_basepoint, n/a, room, power, constant;
  // RC30/RC35 enum_controlmode2: outdoor, room. Other modes don't follow a curve.
  const control = enumIndex(controlItem);
  if (control !== undefined && control > (rc300 ? 1 : 0)) return null;
  const base = tempOf(f('baseflowtemp'));
  const linear = rc300 && control === 1 && base !== undefined && base < design;
  const sel = tempOf(f('seltemp'));
  return {
    devId,
    linear,
    room: sel !== undefined && sel >= 5 && sel <= 30 ? sel : REF_ROOM,
    design,
    minExt,
    base: linear ? base : undefined,
    exponent: type === 3 ? 1.1 : 1.15,
    offset: tempOf(f('offsettemp'), true) ?? 0,
    // the BC400 ignores the comfort point in weather-compensated mode (#3596)
    comfortTemp: linear ? tempOf(f('comftemp')) : undefined,
    comfortOffset: tempOf(f('comfoffset'), true) ?? 0,
    minFlow: tempOf(f('minflowtemp')),
    maxFlow: tempOf(f('maxflowtemp')),
    summer: tempOf(f('summertemp')) ?? tempOf(own('summertemp')),
    fahrenheit: designItem.dv.u === DeviceValueUOM.FAHRENHEIT
  };
};

export const hasHeatCurve = (items: readonly SysItem[], tag: string): boolean =>
  readHeatCurve(items, tag) !== null;

// flow temperature at an outdoor temperature, null where the circuit doesn't heat
export const curveFlow = (c: HeatCurve, outdoor: number): number | null => {
  if (outdoor >= c.room) return null;
  // a lower room setpoint (eco) moves the curve down: 2 K flow per K room on the straight line,
  // about 1.6 K per K on the bent curve
  const line = (t: number): number => {
    if (c.linear && c.base !== undefined) {
      return (
        c.base +
        ((c.design - c.base) * (BASE_OUT - t)) / (BASE_OUT - c.minExt) +
        2 * (c.room - REF_ROOM) +
        c.offset
      );
    }
    const ratio = Math.max(0, (c.room - t) / (REF_ROOM - c.minExt));
    return c.room + (c.design - REF_ROOM) * ratio ** (1 / c.exponent) + c.offset;
  };
  let flow = line(outdoor);
  // comfort offset fades in over COMFORT_FADE K above the comfort point; below it the flow stays
  // at the peak until the curve catches up (BC400/RT800 readings and Buderus' BC400 simulator, #3596)
  const C = c.comfortTemp;
  if (C !== undefined && c.comfortOffset > 0 && outdoor < C + COMFORT_FADE) {
    const peak = line(C) + c.comfortOffset;
    if (outdoor >= C) {
      const top = line(C + COMFORT_FADE);
      flow = top + ((peak - top) * (C + COMFORT_FADE - outdoor)) / COMFORT_FADE;
    } else {
      const low = line(C - COMFORT_FADE);
      if (low < peak) flow = Math.max(peak, flow);
      else if (outdoor >= C - COMFORT_FADE)
        flow = peak + ((low - peak) * (C - outdoor)) / COMFORT_FADE;
    }
  }
  if (c.minFlow !== undefined && c.minFlow > 0) flow = Math.max(flow, c.minFlow);
  if (c.maxFlow !== undefined && c.maxFlow > 0) flow = Math.min(flow, c.maxFlow);
  return flow;
};

// a value of the curve's own thermostat, e.g. 'hc/targetflowtemp'
export const curveItem = (
  items: readonly SysItem[],
  curve: HeatCurve,
  key: string,
  tag?: string
): SysItem | undefined =>
  items.find(
    (i) =>
      i.devId === curve.devId &&
      i.key === `thermostat:${key}` &&
      (tag === undefined || i.tag === tag)
  );

// the outdoor temperature the thermostat works with: damped when the building damping is on
export const curveOutdoor = (
  items: readonly SysItem[],
  curve: HeatCurve | null
): number | undefined =>
  (curve ? tempOf(curveItem(items, curve, 'dampedoutdoortemp')) : undefined) ??
  tempOf(findItem(items, 'boiler:outdoortemp')) ??
  tempOf(findItem(items, 'boiler:hptl2'));
