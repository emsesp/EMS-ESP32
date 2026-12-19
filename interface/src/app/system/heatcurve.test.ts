import { describe, expect, it } from 'vitest';

import { curveFlow, readHeatCurve } from './heatcurve';
import type { HeatCurve } from './heatcurve';
import type { SysItem } from './model';

const linear = (o: Partial<HeatCurve>): HeatCurve => ({
  devId: 1,
  linear: true,
  room: 21,
  design: 44,
  minExt: -10,
  base: 23,
  exponent: 1.15,
  offset: 0,
  comfortOffset: 0,
  fahrenheit: false,
  ...o
});

// thermostat sends whole degrees, so within 0.5 K
const within = (flow: number | null, want: number) =>
  expect(Math.abs((flow ?? NaN) - want)).toBeLessThanOrEqual(0.5);

describe('comfort point', () => {
  it('matches BC400 readings at 3 °C outdoor (#3596)', () => {
    const c = linear({ room: 22, comfortOffset: 4, minFlow: 25, maxFlow: 46 });
    const readings: [number, number][] = [
      [-5, 37],
      [-3, 37],
      [-2, 37],
      [-1, 38],
      [0, 38],
      [1, 39],
      [2, 40],
      [3, 41],
      [4, 40],
      [5, 40]
    ];
    for (const [comf, want] of readings)
      within(curveFlow({ ...c, comfortTemp: comf }, 3), want);
  });

  it('matches RT800 readings at 9.2 °C outdoor (#3596)', () => {
    const c = linear({ design: 31, base: 22, comfortOffset: 2, maxFlow: 40 });
    const readings: [number, number][] = [
      [3, 25],
      [4, 25],
      [5, 26],
      [6, 26],
      [7, 26],
      [8, 27],
      [9, 27]
    ];
    for (const [comf, want] of readings)
      within(curveFlow({ ...c, comfortTemp: comf }, 9.2), want);
  });

  it('ramps from the peak to the curve when the curve is already higher 5 K below', () => {
    const c = linear({ comfortTemp: 5, comfortOffset: 1 });
    const peak = (curveFlow({ ...c, comfortOffset: 0 }, 5) ?? 0) + 1;
    expect(curveFlow(c, 5)).toBeCloseTo(peak);
    expect(curveFlow(c, -5)).toBeCloseTo(
      curveFlow({ ...c, comfortOffset: 0 }, -5) ?? 0
    );
  });

  it('is ignored in weather-compensated mode (#3596)', () => {
    const item = (key: string, v: number, tag = 'hc1') =>
      ({
        devId: 1,
        key: `thermostat:${key}`,
        tag,
        dv: { id: '', v, n: v }
      }) as SysItem;
    const read = (controlmode: number) =>
      readHeatCurve(
        [
          item('minexttemp', -10, ''),
          item('hc/designtemp', 44),
          item('hc/baseflowtemp', 23),
          item('hc/seltemp', 22),
          item('hc/comftemp', 8),
          item('hc/comfoffset', 4),
          item('hc/controlmode', controlmode)
        ],
        'hc1'
      ) as HeatCurve;

    const weather = read(0);
    expect(weather.linear).toBe(false);
    within(curveFlow(weather, 5.2), 36); // BC400 reading
    expect(read(1).comfortTemp).toBe(8); // outside basepoint still has it
  });
});
