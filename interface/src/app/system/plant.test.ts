import { createElement } from 'react';
import { renderToStaticMarkup } from 'react-dom/server';
import { MemoryRouter } from 'react-router';

import { AuthenticatedContext } from 'contexts/authentication';
import TypesafeI18n from 'i18n/i18n-react';
import { afterAll, beforeAll, describe, expect, it } from 'vitest';

import { DeviceValueUOM } from '../main/types';
import { HpSchematic } from './HpSchematic';
import type { PlacedSensor } from './PlantSensors';
import {
  PlantView,
  dhwCircuits,
  hasPlantView,
  plantCircuits,
  plantData,
  trunk
} from './PlantView';
import { DhwTile } from './Tiles';
import {
  type SysItem,
  dhwTempItem,
  dhwUpperItem,
  freshWater,
  withoutTankTemps,
  withoutUnusedCirc
} from './model';

const item = (
  key: string,
  v: number | string,
  tag = '',
  u = DeviceValueUOM.NONE
): SysItem => {
  const devType = key.split(':')[0]!;
  return {
    uid: `${key}/${tag}`,
    key,
    tag,
    devType,
    typeName: devType.toUpperCase(),
    label: key,
    dv: { id: `00${key}`, v, u } // 00 is the mask, 08 a favorite
  } as unknown as SysItem;
};

// ---- building blocks of a plant
const boiler = [
  item('boiler:curflowtemp', 53.4),
  item('boiler:rettemp', 42),
  item('boiler:syspress', 1.3),
  item('boiler:outdoortemp', -12.5),
  item('boiler:burngas', 'on'),
  item('boiler:curburnpow', 45),
  item('boiler:selflowtemp', 55),
  item('boiler:heatingpumpmod', 60),
  item('boiler:burnstarts', 326323),
  item('boiler:burnworkmin', 553440)
];
const heatPump = [
  item('boiler:hpcompspd', 45),
  item('boiler:hptl2', 2),
  item('boiler:hptc0', 30),
  item('boiler:hptc1', 35),
  item('boiler:hptr6', 54),
  item('boiler:curflowtemp', 35)
];
const circuit = (n: number, mixed = false) => [
  item('thermostat:hc/currtemp', 21.5, `hc${n}`),
  item('thermostat:hc/seltemp', 21, `hc${n}`),
  item('thermostat:hc/targetflowtemp', 40, `hc${n}`),
  ...(mixed
    ? [
        item('mixer:hc/pumpstatus', 'on', `hc${n}`),
        item('mixer:hc/valvestatus', 40, `hc${n}`),
        item('mixer:hc/flowtemphc', 31, `hc${n}`)
      ]
    : [])
];
const water = (n: number) => [
  item('boiler:dhw/curtemp', 47.3, n === 1 ? 'dhw' : `dhw${n}`),
  item('boiler:dhw/circ', 'on', n === 1 ? 'dhw' : `dhw${n}`),
  item('boiler:dhw/charging', 'on', n === 1 ? 'dhw' : `dhw${n}`)
];
const solar = [
  item('solar:collectortemp', 43.9),
  item('solar:solarpump', 'on'),
  item('solar:solarpumpmod', 60, '', DeviceValueUOM.PERCENT),
  item('solar:cylbottomtemp', 38),
  item('solar:solarpower', 1200, '', DeviceValueUOM.W),
  item('solar:energytoday', 4300, '', DeviceValueUOM.WH),
  item('solar:energytotal', 1234.5, '', DeviceValueUOM.KWH),
  item('solar:pumpworktime', 12000, '', DeviceValueUOM.MINUTES)
];
const ventilation = [
  item('ventilation:outfresh', 6),
  item('ventilation:infresh', 20),
  item('ventilation:inexhaust', 22),
  item('ventilation:outexhaust', 8),
  item('ventilation:ventinspeed', 57),
  item('ventilation:ventoutspeed', 57)
];

// ---- rendering without a browser
let screen = 1200;
beforeAll(() => {
  Object.defineProperty(globalThis, 'window', {
    configurable: true,
    value: {
      get innerWidth() {
        return screen;
      }
    }
  });
});
afterAll(() => {
  delete (globalThis as { window?: unknown }).window;
});

const render = (
  items: SysItem[],
  width = 1200,
  sensors: PlacedSensor[] = []
): string => {
  screen = width;
  return renderToStaticMarkup(
    createElement(TypesafeI18n, {
      locale: 'en',
      children: createElement(
        MemoryRouter,
        null,
        createElement(PlantView, { items, sensors })
      )
    })
  );
};

interface Rect {
  x: number;
  y: number;
  w: number;
  h: number;
}

/** The boxes of the parts in the coordinates of the picture. */
const boxes = (html: string) => {
  const svg = html.slice(html.indexOf('class="sys-hp-svg sys-plant-svg'));
  const [, , width, height] = /viewBox="([^"]+)"/
    .exec(svg)![1]!
    .split(' ')
    .map(Number) as [number, number, number, number];
  const stack: [number, number][] = [[0, 0]];
  const found: Rect[] = [];
  for (const [tag, name] of svg.matchAll(/<\/?(g|rect)\b[^>]*>/g)) {
    const [dx, dy] = stack[stack.length - 1]!;
    if (name === 'g') {
      if (tag.startsWith('</')) stack.pop();
      else if (!tag.endsWith('/>')) {
        const t = /transform="translate\(([-\d.]+),\s*([-\d.]+)\)/.exec(tag);
        stack.push([dx + Number(t?.[1] ?? 0), dy + Number(t?.[2] ?? 0)]);
      }
    } else if (tag.includes('sys-plant-box')) {
      const at = (a: string) =>
        Number(new RegExp(` ${a}="([-\\d.]+)"`).exec(tag)![1]);
      found.push({
        x: at('x') + dx,
        y: at('y') + dy,
        w: at('width'),
        h: at('height')
      });
    }
  }
  return { width, height, found };
};

const overlap = (a: Rect, b: Rect) =>
  a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;

const check = (html: string, what: string) => {
  expect(html, what).not.toMatch(/NaN|undefined|Infinity|\[object/);
  const { width, height, found } = boxes(html);
  found.forEach((a, i) => {
    expect(
      a.x >= 0 && a.y >= 0 && a.x + a.w <= width && a.y + a.h <= height,
      `${what}: box ${JSON.stringify(a)} outside ${width}x${height}`
    ).toBe(true);
    found.slice(i + 1).forEach((b) => {
      expect(
        overlap(a, b),
        `${what}: ${JSON.stringify(a)} covers ${JSON.stringify(b)}`
      ).toBe(false);
    });
  });
  return found.length;
};

describe('every combination of parts', () => {
  const sources = {
    none: [],
    boiler,
    heatpump: heatPump,
    hybrid: [...boiler, ...heatPump.filter((i) => i.key !== 'boiler:curflowtemp')]
  };
  for (const [name, source] of Object.entries(sources)) {
    it(`draws without overlaps, wide and narrow: ${name}`, () => {
      for (const circuits of [0, 1, 2, 3, 4, 5, 8]) {
        for (const tanks of [0, 1, 2, 3]) {
          for (const extra of [[], solar, ventilation, [...solar, ...ventilation]]) {
            if (!source.length && !circuits) continue;
            const items = [
              ...source,
              ...Array.from({ length: circuits }, (_, i) =>
                circuit(i + 1, i % 2 === 1)
              ).flat(),
              ...Array.from({ length: tanks }, (_, i) => water(i + 1)).flat(),
              ...extra
            ];
            const parts =
              // hot water values come from the boiler, so tanks bring its box along
              (name === 'hybrid' ? 2 : name === 'none' ? (tanks ? 1 : 0) : 1) +
              circuits +
              tanks +
              (extra.includes(solar[0]!) ? 1 : 0) +
              (extra.includes(ventilation[0]!) ? 1 : 0);
            for (const width of [1200, 400]) {
              const what = `${name} hc${circuits} dhw${tanks} +${extra.length} @${width}`;
              expect(check(render(items, width), what), what).toBe(parts);
            }
          }
        }
      }
    });
  }
});

describe('what is shown', () => {
  it('draws no boiler for a plant without one', () => {
    const html = render(circuit(1, true));
    expect(html).not.toContain('BOILER');
    expect(boxes(html).found).toHaveLength(1);
  });

  it('leaves out temperatures nobody reports', () => {
    const html = render(circuit(1));
    expect(html).not.toContain('>Flow<');
    expect(html).not.toContain('>Outside');
  });

  it('takes the flow temperature where it leaves the heat source', () => {
    const buffered = [
      ...heatPump.filter((i) => i.key !== 'boiler:curflowtemp'),
      item('boiler:curflowtemp', 20.9)
    ];
    expect(plantData(buffered).flowTemp).toBe(35);
    const noTc1 = buffered.filter((i) => i.key !== 'boiler:hptc1');
    expect(plantData(noTc1).flowTemp).toBe(20.9);
    // hybrid: curflowtemp is the gas boiler's
    expect(plantData([...boiler, ...heatPump]).flowTemp).toBe(53.4);
  });

  it('takes the output of a burner that reports no flame', () => {
    const html = render([
      item('boiler:curflowtemp', 50),
      item('boiler:curburnpow', 30)
    ]);
    expect(html).toContain('30 %');
  });

  it('shows the solar values that are reported', () => {
    const html = render([...boiler, ...solar, ...water(1)]);
    for (const text of [
      'Cylinder Bottom',
      '38°',
      '4,300 Wh',
      '1,234.5 kWh',
      '200 h'
    ]) {
      expect(html).toContain(text);
    }
  });

  it('lets water move in the solar pipe only while its pump runs', () => {
    const solarFlow = /class="sys-hp-flow" stroke="var\(--hp-pv\)"/;
    const off = solar.map((i) =>
      i.key === 'solar:solarpump' ? item('solar:solarpump', 'off') : i
    );
    expect(render([...boiler, ...water(1), ...solar])).toMatch(solarFlow);
    expect(render([...boiler, ...water(1), ...off])).not.toMatch(solarFlow);
  });

  it('keeps every pipe still when nothing runs', () => {
    const idle = [
      item('boiler:curflowtemp', 20),
      item('boiler:burngas', 'off'),
      item('thermostat:hc/seltemp', 0, 'hc1'),
      item('thermostat:hc/targetflowtemp', 0, 'hc1'),
      item('boiler:dhw/curtemp', 40, 'dhw')
    ];
    expect(render(idle)).not.toContain('sys-hp-flow');
    expect(render(idle, 400)).not.toContain('sys-hp-flow');
  });
});

describe('charging tank and exhaust', () => {
  it('shows the target temperature while the tank is charging', () => {
    expect(render([...water(1), item('boiler:dhw/seltemp', 53, 'dhw')])).toContain(
      'Charging → 53°'
    );
    expect(render(water(1))).not.toContain('Charging →');
  });

  it('shows the exhaust temperature only when there is one, in a box of the same height', () => {
    const plant = (temp?: number) =>
      render([
        item('boiler:burngas', 'on'),
        item('boiler:curburnpow', 45),
        ...(temp === undefined ? [] : [item('boiler:exhausttemp', temp)])
      ]);
    const viewBox = (html: string) => /viewBox="[^"]+"/.exec(html)?.[0];
    expect(plant(54.2)).toContain('Exhaust 54.2°');
    expect(plant(0)).not.toContain('Exhaust');
    expect(plant()).not.toContain('Exhaust');
    expect(viewBox(plant(54.2))).toBeDefined();
    expect(viewBox(plant(54.2))).toBe(viewBox(plant(0)));
  });
});

describe('low loss header', () => {
  const header = (v: number, u = DeviceValueUOM.DEGREES) =>
    item('boiler:headertemp', v, '', u);

  it('is drawn for a burner with a sensor only', () => {
    expect(plantData([...boiler, header(39.4)]).header).toBe(39.4);
    expect(plantData([...boiler, header(0)]).header).toBeUndefined();
    expect(
      plantData([...boiler, header(32, DeviceValueUOM.FAHRENHEIT)]).header
    ).toBeUndefined();
    // a heat pump repeats its flow temperature
    expect(plantData([...heatPump, header(35)]).header).toBeUndefined();
    expect(render(boiler)).not.toContain('Low loss header');
  });

  it('leaves the boiler supply to the heat block sensor', () => {
    const block = (v: number) => item('boiler:heatblock', v);
    const flow = (...extra: SysItem[]) => plantData([...boiler, ...extra]).flowTemp;
    expect(flow(header(52.1), block(57.7))).toBe(57.7);
    // no sensor, or no header: the flow temperature
    expect(flow(header(52.1), block(0))).toBe(53.4);
    expect(flow(header(52.1))).toBe(53.4);
    expect(flow(block(57.7))).toBe(53.4);
  });

  it('gives its temperature to a circuit without a mixing valve', () => {
    const items = [...boiler, header(39.4)];
    const chips = (html: string) => html.split('>39.4°<').length - 1;
    expect(chips(render([...items, ...circuit(1)]))).toBe(2);
    expect(chips(render([...items, ...circuit(1, true)]))).toBe(1);
  });

  const moving = (html: string) => html.split('class="sys-hp-flow"').length - 1;
  // charged by a pump (0) or through a 3-way valve (1)
  const chargeType = (n: number) => {
    const type = item(
      'boiler:dhw/chargetype',
      n ? '3-way valve' : 'chargepump',
      'dhw'
    );
    return { ...type, dv: { ...type.dv, n } };
  };

  it('gets water from a burner without known circuits', () => {
    for (const width of [1200, 400]) {
      expect(moving(render([...boiler, header(39.4)], width))).toBeGreaterThan(
        moving(render(boiler, width))
      );
    }
  });

  it('feeds a tank from behind it, or in front of it with a 3-way valve', () => {
    const plant = [...boiler, header(39.4), ...circuit(1), ...water(1)];
    const place = (items: SysItem[], width: number) => {
      const html = render(items, width);
      const [, x, y] = /<rect x="([\d.]+)" y="([\d.]+)" width="16" height="62"/
        .exec(html)!
        .map(Number) as [number, number, number];
      const found = boxes(html).found;
      const tank = found.find((b) => b.w === 198 && b.h === 114)!;
      const source = found.find((b) => b.w === (width === 400 ? 288 : 250))!;
      return width === 400
        ? { tank: -tank.y, header: -y, source: -source.y }
        : { tank: tank.x, header: x, source: source.x };
    };
    for (const width of [1200, 400]) {
      for (const items of [plant, [...plant, chargeType(0)]]) {
        const { tank, header, source } = place(items, width);
        expect(source).toBeLessThan(header);
        expect(header).toBeLessThan(tank);
      }
      const { tank, header, source } = place([...plant, chargeType(1)], width);
      expect(source).toBeLessThan(tank);
      expect(tank).toBeLessThan(header);
    }
  });

  it('feeds the circuits from its far side', () => {
    for (const source of [
      boiler,
      [...boiler, ...heatPump.filter((i) => i.key !== 'boiler:curflowtemp')]
    ]) {
      for (const circuits of [1, 2, 3, 5]) {
        for (const tanks of [0, 1, 3]) {
          for (const type of [0, 1]) {
            const what = `${source.length} hc${circuits} dhw${tanks} type${type}`;
            const html = render([
              ...source,
              header(39.4),
              ...Array.from({ length: circuits }, (_, i) => circuit(i + 1)).flat(),
              ...Array.from({ length: tanks }, (_, i) => water(i + 1)).flat(),
              ...(tanks ? [chargeType(type)] : [])
            ]);
            check(html, what);
            const vessel = Number(
              /<rect x="([\d.]+)" y="[\d.]+" width="16" height="62"/.exec(html)![1]
            );
            const left = [
              ...html.matchAll(/<g transform="translate\(([\d.]+),0\)"/g)
            ];
            expect(left.length, what).toBe(circuits);
            for (const [, x] of left) {
              expect(Number(x) + 20, what).toBeGreaterThan(vessel + 16);
            }
          }
        }
      }
    }
  });

  it('feeds heating on an external controller, which asks with 0-10 V', () => {
    const em100 = (volt: number, minv = 0, mode = 3) => [
      ...[...boiler, header(49.2)],
      { ...item('extension:input', volt), menu: 'extension' },
      item('extension:minv', minv),
      item('extension:mode', mode),
      item('extension:setpoint', 54)
    ];
    const circuits = (items: SysItem[]) => plantData(items).circuits;
    expect(circuits(em100(5.7))).toMatchObject([{ on: true, target: 54 }]);
    expect(circuits(em100(0))).toMatchObject([{ on: false, target: undefined }]);
    expect(circuits(em100(0.5, 0.5))).toMatchObject([{ on: false }]);
    // mode 4 asks for power instead of a temperature, 0 and 5 don't use the input
    expect(circuits(em100(5.7, 0, 4))).toMatchObject([
      { on: true, target: undefined }
    ]);
    expect(circuits(em100(5.7, 0, 0))).toEqual([]);
    expect(circuits(em100(5.7, 0, 5))).toEqual([]);
    // the thermostat's own circuits say more
    expect(circuits([...em100(5.7), ...circuit(1)])).toMatchObject([{ tag: 'hc1' }]);
    for (const width of [1200, 400]) {
      const html = render(em100(5.7), width);
      expect(check(html, `external @${width}`)).toBe(2);
      expect(html).toContain('>External Heating<');
      expect(html).toContain('→ 54°');
      expect(html).not.toContain('sys-plant-wisp'); // no radiator
      expect(moving(html)).toBeGreaterThan(moving(render(em100(0), width)));
    }
  });

  it('draws the charging pump of a tank behind it only', () => {
    const pumps = (items: SysItem[], width: number) =>
      render(items, width).split('<circle r="7"').length - 1;
    const tank = [...boiler, ...water(1).filter((i) => !i.key.endsWith('circ'))];
    for (const width of [1200, 400]) {
      expect(pumps([...tank, header(39.4)], width)).toBe(1);
      expect(pumps([...tank, header(39.4), chargeType(1)], width)).toBe(0);
      expect(pumps(tank, width)).toBe(0);
    }
  });

  it('gets no water while only a tank in front of it charges', () => {
    const off = item('thermostat:hc/targetflowtemp', 0, 'hc1');
    const tank = [...boiler, off, ...water(1), chargeType(1)];
    for (const width of [1200, 400]) {
      // the still tap of the header adds no moving pipe
      expect(moving(render([...tank, header(39.4)], width))).toBe(
        moving(
          render(
            tank.filter((i) => i !== off),
            width
          )
        )
      );
    }
  });

  it('is clear of the other parts and pipes', () => {
    for (const source of [
      boiler,
      [...boiler, ...heatPump.filter((i) => i.key !== 'boiler:curflowtemp')]
    ]) {
      for (const circuits of [0, 1, 2, 3, 5]) {
        for (const tanks of [0, 1, 2, 3]) {
          for (const [width, type] of [
            [1200, 0],
            [400, 0],
            [1200, 1],
            [400, 1]
          ] as const) {
            const what = `${source.length} hc${circuits} dhw${tanks} type${type} @${width}`;
            const html = render(
              [
                ...source,
                header(39.4),
                ...Array.from({ length: circuits }, (_, i) => circuit(i + 1)).flat(),
                ...Array.from({ length: tanks }, (_, i) => water(i + 1)).flat(),
                ...(tanks ? [chargeType(type)] : [])
              ],
              width
            );
            check(html, what);
            const [, x, y] = /<rect x="([\d.]+)" y="([\d.]+)" width="16" height="62"/
              .exec(html)!
              .map(Number) as [number, number, number];
            const vessel = { x: x - 4, y, w: 24, h: 62 };
            for (const box of boxes(html).found) {
              expect(overlap(vessel, box), what).toBe(false);
            }
            // vertical pipes: from the cellar and to the circuits
            for (const [, px, a, b] of html.matchAll(
              /<path d="M([\d.]+) ([\d.]+) V([\d.]+)"/g
            )) {
              const [top, end] = [Number(a), Number(b)].sort((m, n) => m - n);
              const pipe = { x: Number(px), y: top!, w: 0.1, h: end! - top! };
              expect(overlap(vessel, pipe), `${what} pipe at ${px}`).toBe(false);
            }
          }
        }
      }
    }
  });
});

describe('hot water temperature', () => {
  const cur = item('boiler:dhw/curtemp', 43.2, 'dhw');

  it('is the measured TW1 when the heat pump has it, else curtemp', () => {
    const tw1 = item('boiler:hptw1', 14.4);
    expect(dhwTempItem([cur, tw1])).toBe(tw1);
    expect(dhwTempItem([cur])).toBe(cur);
    expect(dhwTempItem([cur, item('boiler:hptw1', '')])).toBe(cur);
    expect(dhwCircuits([cur, tw1])[0]!.temp).toBe(14.4);
    expect(dhwCircuits([cur])[0]!.temp).toBe(43.2);
  });

  const card = (items: SysItem[]) =>
    renderToStaticMarkup(
      createElement(TypesafeI18n, {
        locale: 'en',
        children: createElement(
          AuthenticatedContext.Provider,
          { value: { me: { admin: true, username: 'admin' } } as never },
          createElement(
            MemoryRouter,
            null,
            createElement(DhwTile, {
              items,
              edits: {
                pending: new Map(),
                value: (i: SysItem) => i.dv.v
              } as never
            })
          )
        )
      })
    );

  it('shows curtemp below TW1 on the card, and only once without TW1', () => {
    const both = card([cur, item('boiler:hptw1', 14.4)]);
    expect(both).toMatch(/sys-big">14.4/);
    expect(both).toMatch(/sys-kv">.*43.2/);
    const one = card([cur, item('boiler:hptw1', '')]);
    expect(one).toMatch(/sys-big">43.2/);
    expect(one).not.toContain('sys-kv');
    expect(card([item('boiler:hptw1', 14.4)])).not.toContain('sys-kv');
  });

  it('shows the fresh water station on the card, with the buffer tank below (#3680)', () => {
    const station = [
      item('water:dhw/temp', 46.1, 'dhw3'),
      item('water:dhw/seltemp', 52, 'dhw3')
    ];
    const tank = [cur, item('boiler:dhw/seltemp', 53, 'dhw')];
    const html = card([...tank, ...station]);
    expect(html).toMatch(/sys-big">46.1/);
    expect(html).toMatch(/Buffer Tank<\/span><span>43.2/);
    expect(html).toContain('52');
    expect(html).not.toContain('53');
    // with a second tank that one is the buffer
    const two = card([...tank, item('boiler:dhw/curtemp', 60, 'dhw2'), ...station]);
    expect(two).toMatch(/sys-big">43.2/);
    expect(two).not.toContain('Buffer Tank');
  });

  it('edits the station temperature that is in use, eco or comfort (#3674)', () => {
    const set = (inUse?: number, n?: number) => {
      const mode = item('thermostat:dhw/modetype', 'Eco', 'dhw');
      return freshWater([
        item('water:dhw/temp', 46.1, 'dhw3'),
        item('water:dhw/seltemp', 52, 'dhw3'),
        item('water:dhw/redtemp', 45, 'dhw3'),
        ...(inUse === undefined ? [] : [item('water:dhw/settemp', inUse, 'dhw3')]),
        ...(n === undefined ? [] : [{ ...mode, dv: { ...mode.dv, n } }])
      ])?.set?.key;
    };
    expect(set(45, 1)).toBe('water:dhw/redtemp');
    expect(set(52, 1)).toBe('water:dhw/redtemp'); // settemp follows a mode change later
    expect(set(52, 2)).toBe('water:dhw/seltemp');
    expect(set(0, 0)).toBe('water:dhw/seltemp');
    // no mode type: by value
    expect(set(45)).toBe('water:dhw/redtemp');
    expect(set(52)).toBe('water:dhw/seltemp');
    expect(set(71)).toBe('water:dhw/settemp');
    expect(set()).toBe('water:dhw/seltemp');
  });

  it('shows the station temperature in use in the schematic (#3674)', () => {
    const station = [
      item('water:dhw/temp', 46.1, 'dhw3'),
      item('water:dhw/seltemp', 52, 'dhw3')
    ];
    expect(dhwCircuits(station)[0]!.set).toBe(52);
    expect(
      dhwCircuits([...station, item('water:dhw/settemp', 45, 'dhw3')])[0]!.set
    ).toBe(45);
  });

  it('hides the circulation of a boiler without a pump when a station has it', () => {
    const boilerCirc = (pump: string) => [
      item('boiler:dhw/circpump', pump, 'dhw'),
      item('boiler:dhw/circmode', '1x3min', 'dhw'),
      item('boiler:dhw/circ', 'off', 'dhw')
    ];
    const station = item('water:dhw/circmode', '3x3min', 'dhw3');
    const keys = (items: SysItem[]) => withoutUnusedCirc(items).map((i) => i.key);
    expect(keys([...boilerCirc('off'), station])).toEqual([
      'boiler:dhw/circpump',
      'water:dhw/circmode'
    ]);
    expect(keys([...boilerCirc('on'), station])).toHaveLength(4);
    expect(keys(boilerCirc('off'))).toHaveLength(3);
  });

  it('has the set temperatures of a buffer tank only in All Values (#3680)', () => {
    const tank = [
      item('boiler:dhw/seltemp', 53, 'dhw'),
      item('boiler:dhw/seltemplow', 40, 'dhw'),
      item('boiler:dhw/disinfectiontemp', 70, 'dhw'),
      cur
    ].map((i) => ({ ...i, level: 1 as const }));
    const station = item('water:dhw/temp', 46.1, 'dhw3');
    const levels = (items: SysItem[]) =>
      withoutTankTemps(items)
        .slice(0, 4)
        .map((i) => i.level);
    expect(levels([...tank, station])).toEqual([2, 2, 2, 1]);
    expect(levels(tank)).toEqual([1, 1, 1, 1]);
    // with a second tank dhw is still hot water
    const second = item('boiler:dhw/curtemp', 60, 'dhw2');
    expect(levels([...tank, second, station])).toEqual([1, 1, 1, 1]);
  });

  it('is drawn with the upper sensor when curtemp is a favorite', () => {
    const fav = { ...cur, dv: { ...cur.dv, id: '08curtemp' } };
    const tw1 = item('boiler:hptw1', 14.4);
    expect(dhwUpperItem([cur, tw1])).toBeUndefined();
    expect(dhwUpperItem([fav])).toBeUndefined(); // it's the main value already
    expect(dhwUpperItem([fav, tw1])).toBe(fav);

    const schematic = (items: SysItem[]) =>
      renderToStaticMarkup(
        createElement(TypesafeI18n, {
          locale: 'en',
          children: createElement(
            MemoryRouter,
            null,
            createElement(HpSchematic, { items })
          )
        })
      );
    for (const draw of [schematic, render]) {
      expect(draw([...heatPump, cur, tw1])).not.toContain('43.2°');
      const both = draw([...heatPump, fav, tw1]);
      expect(both.indexOf('43.2°')).toBeGreaterThan(-1); // the upper one is drawn first
      expect(both.indexOf('14.4°')).toBeGreaterThan(both.indexOf('43.2°'));
    }
  });

  it('leaves the other hot water circuits alone', () => {
    const second = item('boiler:dhw/curtemp', 50, 'dhw2');
    const temps = dhwCircuits([cur, second, item('boiler:hptw1', 14.4)]);
    expect(temps.map((c) => c.temp)).toEqual([14.4, 50]);
  });
});

describe('sensors of the gateway', () => {
  const sensor = (slot: string, n: number): PlacedSensor => ({
    slot,
    key: `t${n}`,
    name: `sensor ${n}`,
    value: `${n}.5\u00b0`
  });
  const items = [...boiler, ...circuit(1)];

  it('draws those at a pipe or part', () => {
    const slots = ['hc1.flow', 'hc1.return', 'boiler'];
    const html = render(items, 1200, slots.map(sensor));
    for (const n of [0, 1, 2]) expect(html).toContain(`sensor ${n}`);
  });

  it('keeps any number of them in the top line inside the picture', () => {
    const many = Array.from({ length: 23 }, (_, n) => sensor('top', n));
    for (const width of [1200, 360]) {
      const html = render(items, width, many);
      const view = /viewBox="0 0 ([\d.]+) ([\d.]+)"/.exec(html)!;
      const boxes = [
        ...html.matchAll(/<rect x="([\d.]+)" y="([\d.]+)" width="168"/g)
      ];
      expect(boxes).toHaveLength(23);
      for (const b of boxes) {
        expect(Number(b[1]) + 168).toBeLessThanOrEqual(Number(view[1]));
        expect(Number(b[2]) + 22).toBeLessThan(Number(view[2]));
      }
    }
  });
});

// every case here is one kind of hardware that reports differently from the test plant
describe('hardware that reports differently', () => {
  const pipeMoves = /class="sys-hp-flow"/;

  it('draws no boiler box for a heat pump that reports a burner power', () => {
    const html = render([...heatPump, item('boiler:curburnpow', 0)]);
    expect(html).not.toContain('BOILER');
    expect(boxes(html).found).toHaveLength(1);
  });

  it('shows a hybrid module running, whose speed is in hpcompspder1', () => {
    const data = plantData([
      ...boiler,
      item('boiler:hpcompspd', 0),
      item('heatpump:hpcompspder1', 45),
      // an enum as the firmware sends it, with its list of options
      {
        ...item('heatpump:hpactivity', 'heating'),
        dv: { id: 'hpactivity', v: 'heating', u: 0, l: ['off', 'heating'] }
      }
    ]);
    expect(data.hpState.compressorOn).toBe(true);
    expect(data.speed).toBe(45);
  });

  // an enum as the firmware sends it, with the index of the option
  const activity = (n: number, v: string) => ({
    ...item('boiler:hpactivity', v),
    dv: { id: 'hpactivity', v, u: 0, n }
  });

  it('draws the circuits cold while the heat pump cools', () => {
    const heating = render([...heatPump, activity(1, 'heating'), ...circuit(1)]);
    expect(heating).toContain('sys-plant-wisp');
    expect(heating).not.toContain('--hp-warm:');
    for (const width of [1200, 400]) {
      const cooling = render(
        [...heatPump, activity(2, 'cooling'), ...circuit(1)],
        width
      );
      expect(cooling).not.toContain('sys-plant-wisp');
      expect(cooling).toContain('--hp-warm:var(--hp-cold)');
      // left: two for the hot gas in the heat pump, one in the circuit that is overridden above
      const pipes = [
        ...cooling.matchAll(/<path d="[^"]*" class="sys-hp-flow" stroke="([^"]+)"/g)
      ].map((m) => m[1]);
      expect(pipes.filter((color) => color === 'var(--hp-warm)')).toHaveLength(3);
    }
  });

  it('keeps a cooling circuit cold while the compressor does something else', () => {
    const coolingOn = item('thermostat:hc/coolingon', 'on', 'hc1');
    const mainPipe = /class="sys-hp-flow" stroke="var\(--hp-(warm|cold)\)"/;
    const paused = [...heatPump.slice(1), activity(0, 'off'), coolingOn];
    const hotWater = [...heatPump, activity(3, 'hot water'), coolingOn, ...water(1)];
    for (const [items, shared] of [
      [paused, 'cold'],
      [hotWater, 'warm'] // the tank gets its heat through the same pipe
    ] as const) {
      const html = render([...items, ...circuit(1)]);
      expect(html).not.toContain('sys-plant-wisp');
      expect(html).toContain('--hp-warm:var(--hp-cold)');
      expect(mainPipe.exec(html)![1]).toBe(shared);
    }
    // the other circuit does not cool
    const [first, second] = plantCircuits([coolingOn, ...circuit(1), ...circuit(2)]);
    expect([first!.cooling, second!.cooling]).toEqual([true, false]);
  });

  it('sends no water to the circuits while the heat pump makes hot water', () => {
    const moving = (html: string) => html.split('class="sys-hp-flow"').length - 1;
    for (const width of [1200, 400]) {
      for (const mixed of [false, true]) {
        const hotWater = [...heatPump, activity(3, 'hot water'), ...water(1)];
        const stopped = circuit(1, mixed).map((i) =>
          i.key === 'mixer:hc/pumpstatus'
            ? item(i.key, 'off', 'hc1')
            : i.key === 'thermostat:hc/targetflowtemp'
              ? item(i.key, 0, 'hc1')
              : i
        );
        const running = render([...hotWater, ...circuit(1, mixed)], width);
        // the pipes move as if the circuit were off, its radiator stays warm
        expect(moving(running)).toBe(
          moving(render([...hotWater, ...stopped], width))
        );
        expect(running).toContain('sys-plant-wisp');
      }
    }
    // the boiler of a hybrid may heat the circuits meanwhile
    const hybrid = [...boiler, ...heatPump, activity(3, 'hot water')];
    expect(plantData(hybrid).circuitsCutOff).toBe(false);
  });

  it('shows the system flow at a circuit without a mixing valve', () => {
    const buffered = [
      ...heatPump.filter((i) => i.key !== 'boiler:curflowtemp'),
      item('boiler:curflowtemp', 20.9)
    ];
    expect(render([...buffered, ...circuit(1)])).toContain('20.9°');
    // a mixed circuit has its own, a sensor placed there wins, and without TC1 or on a
    // hybrid the main pipe already shows it
    expect(render([...buffered, ...circuit(1, true)])).not.toContain('20.9°');
    const placed = { slot: 'hc1.flow', key: 't1', name: 'mine', value: '22.5°' };
    const own = render([...buffered, ...circuit(1)], 1200, [placed]);
    expect(own).toContain('22.5°');
    expect(own).not.toContain('20.9°');
    const noTc1 = buffered.filter((i) => i.key !== 'boiler:hptc1');
    expect(plantData(noTc1).systemFlow).toBeUndefined();
    expect(plantData([...boiler, ...heatPump]).systemFlow).toBeUndefined();
  });

  it('shows a heat pump off while the utility blocks it', () => {
    const blocked = (state: string) =>
      plantData([
        ...heatPump,
        activity(1, 'heating'),
        item('boiler:hpin1', state),
        item('boiler:hpin1opt', '0100000000')
      ]).hpState.compressorOn;
    expect(blocked('on')).toBe(false);
    expect(blocked('off')).toBe(true);
  });

  it('asks the boiler when the thermostat sends no flow demand', () => {
    const rc25 = (active: string, set: number) => [
      item('thermostat:hc/seltemp', set, 'hc1'),
      item('boiler:heatingactive', active)
    ];
    expect(plantCircuits(rc25('on', 21))[0]).toMatchObject({ on: true });
    expect(plantCircuits(rc25('off', 21))[0]).toMatchObject({ on: false });
    expect(plantCircuits(rc25('on', 0))[0]).toMatchObject({ on: false });
  });

  it('ignores the valve value of an MM10 and lets the pump decide', () => {
    const mm10 = circuit(1, true).map((i) =>
      i.key === 'mixer:hc/valvestatus' ? { ...item(i.key, 0, 'hc1'), prod: 69 } : i
    );
    expect(plantCircuits(mm10)[0]).toMatchObject({ on: true, valve: undefined });
    expect(render(mm10)).toMatch(pipeMoves);
  });

  it('draws no mixing valve where the module says none is fitted', () => {
    const module = (activated: string) => [
      ...circuit(1, true).map((i) =>
        i.key === 'mixer:hc/valvestatus' ? item(i.key, 0, 'hc1') : i
      ),
      item('mixer:hc/activated', activated, 'hc1')
    ];
    // only the pump is driven: the valve position stays 0 and must not read as closed
    expect(plantCircuits(module('off'))[0]).toMatchObject({
      valve: undefined,
      flow: undefined,
      hasPump: true,
      on: true
    });
    expect(plantCircuits(module('on'))[0]).toMatchObject({ valve: 0, flow: 31 });
  });

  it('takes a second tank from the hot water module', () => {
    const items = [
      ...water(1),
      item('water:dhw/temp', 51, 'dhw2'),
      item('water:dhw/pump', 'on', 'dhw2'),
      item('water:dhw/circ', 'on', 'dhw2')
    ];
    expect(dhwCircuits(items)[1]).toMatchObject({
      no: 2,
      temp: 51,
      charging: true,
      circ: { key: 'water:dhw/circ' }
    });
  });

  describe('with a fresh water station (#3675)', () => {
    const station = (n: number, pump = 'on') => [
      item('water:dhw/temp', 48.5, `dhw${n}`),
      item('water:dhw/storagetemp1', 61, `dhw${n}`),
      item('water:dhw/flow', pump === 'on' ? 9.8 : 0, `dhw${n}`),
      item('water:dhw/pump', pump, `dhw${n}`),
      item('water:dhw/circmode', '3x3min', `dhw${n}`)
    ];
    const tank = [item('boiler:dhw/curtemp', 64.5, 'dhw')];

    it('draws one buffer tank and the stations, wide and narrow', () => {
      for (const width of [1200, 400]) {
        for (const stations of [station(3), [...station(3), ...station(4)]]) {
          const html = render([...boiler, ...solar, ...tank, ...stations], width);
          const parts = 3 + stations.length / 5;
          expect(check(html, `stations @${width}`)).toBe(parts);
          expect(html).toContain('>Buffer Tank<');
          expect(html).toContain('>Fresh Water Station');
          expect(html).not.toContain('>Hot Water');
        }
      }
    });

    it('takes the solar heat to the tank, not to the station', () => {
      const solarPipe = (items: SysItem[]) =>
        /d="(M16 [^"]+)"/.exec(render(items, 400))![1];
      const plant = [...boiler, ...solar, ...tank];
      expect(solarPipe([...plant, ...station(3)])).toBe(solarPipe(plant));
    });

    it('takes no heat from the boiler while water is drawn', () => {
      const still = [item('boiler:curflowtemp', 20), item('boiler:burngas', 'off')];
      const flows = (pump: string) =>
        render([...still, ...tank, ...station(3, pump).slice(0, 4)]).match(
          /class="sys-hp-flow"/g
        )?.length ?? 0;
      expect(flows('on')).toBe(2); // to the station and back
      expect(flows('off')).toBe(0);
    });

    it('shows the modulation of the pump next to the flow while water is drawn', () => {
      const text = (pump: string, ...more: SysItem[]) =>
        render([...tank, ...station(3, pump), ...more]).replace(/<[^>]+>/g, '|');
      const mod = item('water:dhw/pumpmod', 43, 'dhw3');
      expect(text('on', mod)).toMatch(/9\.8[^|]* · 43/);
      expect(text('on')).not.toContain(' · ');
      expect(text('off', mod)).not.toContain('43');
    });

    it('shows the return valve of the station, apart from the one of the heating support', () => {
      const ret = item('water:dhw/rettemp', 36.5, 'dhw3');
      const valve = (v: number) => item('water:dhw/valvereturn', v, 'dhw3');
      for (const width of [1200, 400]) {
        const text = (...more: SysItem[]) =>
          render([...tank, ...station(3, 'off'), ...more], width).replace(
            /<[^>]+>/g,
            '|'
          );
        expect(text(valve(100), ret)).toMatch(/VS5 [^|]*100/);
        expect(text(valve(0), ret)).toMatch(/VS5 [^|]*0/);
        expect(text(valve(100), ret)).not.toContain('VS1');
        // reported as 0 without one fitted, then there is no sensor in the return either
        expect(text(valve(0))).not.toContain('VS5');
      }
    });

    it('draws the circulation at the station, not at the buffer tank too', () => {
      const circ = (items: SysItem[]) => dhwCircuits(items).map((w) => w.circ?.key);
      expect(circ([...water(1), ...station(3)])).toEqual([
        undefined,
        'water:dhw/pump'
      ]);
      const draw = (items: SysItem[]) =>
        render([...tank, ...items, item('boiler:curflowtemp', 20)]);
      const idle = station(3, 'off');
      expect(draw(idle)).not.toContain('sys-hp-spin');
      // the pump runs while no water is drawn: that is the circulation, not heating
      const running = idle.map((i) =>
        i.key === 'water:dhw/pump' ? item(i.key, 'on', 'dhw3') : i
      );
      expect(draw(running)).toContain('sys-hp-spin');
      expect(dhwCircuits(running)[0]!.charging).toBe(false);
      // without a pump status (dhw4) the setting, not a running pump
      const html = draw(station(4, 'off').filter((i) => i.key !== 'water:dhw/pump'));
      expect(html).toContain('3x3min');
      expect(html).not.toContain('sys-hp-spin');
      // a station that reports none leaves it where it is
      expect(circ([...water(1), ...station(3).slice(0, 4)])).toEqual([
        'boiler:dhw/circ',
        undefined
      ]);
    });

    it('draws the valve of the solar heating support at the buffer tank', () => {
      const label = 'aria-label="solar:heatassistvalve"';
      const valve = (v: string) => item('solar:heatassistvalve', v);
      const ret = item('solar:retheatassist', 35.1);
      const still = [item('boiler:curflowtemp', 20), item('boiler:burngas', 'off')];
      const plant = [...still, solar[0]!, ...tank, ...station(3, 'off').slice(0, 4)];
      for (const width of [1200, 400]) {
        const off = render([...plant, valve('off'), ret], width);
        check(off, `heat assist @${width}`);
        expect(off).toContain(label);
        expect(off).toContain('35.1°');
        expect(off).not.toContain('sys-hp-flow');
        const on = render([...plant, valve('on'), ret], width);
        expect(on.split('class="sys-hp-flow"')).toHaveLength(3); // to the tank and back
        const vs1 = item('solar:vs1status', 'on');
        expect(render([...plant, valve('off'), vs1, ret], width)).toBe(on);
        // the module reports the valve without one fitted, the sensor tells
        expect(render([...plant, valve('off')], width)).not.toContain(label);
      }
    });

    it('puts that valve in the return, behind the circuit and in front of the header', () => {
      const plant = [
        ...boiler,
        solar[0]!,
        ...tank,
        ...station(3),
        ...circuit(1),
        item('solar:heatassistvalve', 'on'),
        item('solar:retheatassist', 35.1)
      ];
      for (const items of [plant, [...plant, item('boiler:headertemp', 39.4)]]) {
        const html = render(items);
        const part = html.slice(html.indexOf('aria-label="solar:heatassistvalve"'));
        const [, x, y, back] = /<path d="M([\d.]+) ([\d.]+) H([\d.]+)"/
          .exec(part)!
          .map(Number) as [number, number, number, number];
        // the circuit's return comes down to the same pipe, before the valve
        const left = Number(/<g transform="translate\(([\d.]+),0\)"/.exec(html)![1]);
        expect(html).toMatch(new RegExp(`d="M${left + 272} [\\d.]+ V${y}"`));
        expect(x).toBeLessThan(left + 272);
        expect(back).toBeLessThan(x);
      }
    });

    it('lets the tank give back its charging water behind that valve, in the same pipe', () => {
      const still = [item('boiler:curflowtemp', 20), item('boiler:burngas', 'off')];
      const valve = (v: string) => [
        item('solar:heatassistvalve', v),
        item('solar:retheatassist', 35.1)
      ];
      const plant = (charging: string) => [
        ...still,
        solar[0]!,
        item('boiler:dhw/curtemp', 47.3, 'dhw'),
        item('boiler:dhw/charging', charging, 'dhw'),
        ...station(3, 'off').slice(0, 4)
      ];
      // the return at the right end of the tank
      const own = (html: string, width: number) => {
        const { x, y } = boxes(html).found.find((b) => b.w === 198)!;
        return html.includes(
          width === 400 ? `d="M${x + 194} ${y + 48} H340"` : `d="M${x + 174} ${y} V`
        );
      };
      for (const width of [1200, 400] as const) {
        const without = render(plant('on'), width);
        const closed = render([...plant('on'), ...valve('off')], width);
        check(closed, `charging @${width}`);
        expect(own(without, width)).toBe(true);
        expect(own(closed, width)).toBe(false);
        // the part of the valve has the only return of the tank
        const part = closed.split('aria-label="solar:heatassistvalve"')[1]!;
        const flows = (html: string) => html.match(/class="sys-hp-flow"/g)?.length;
        expect(flows(part.slice(0, part.indexOf('<polygon')))).toBe(1);
        const idle = render([...plant('off'), ...valve('off')], width);
        expect(idle).not.toContain('sys-hp-flow');
      }
    });

    it('shows the temperatures the solar module measures in the buffer tank', () => {
      const low = [
        item('solar:cylmiddletemp', 38.3),
        item('solar:cylbottomtemp', 28.4)
      ];
      const cur = tank.find((i) => i.key === 'boiler:dhw/curtemp')!;
      const buffer = dhwCircuits([...tank, ...low, ...station(3)])[0]!;
      expect(buffer).toMatchObject({ middle: 38.3, bottom: 28.4 });
      expect(buffer.celsius).toBeCloseTo((Number(cur.dv.v) + 38.3 + 28.4) / 3);
      for (const width of [1200, 400]) {
        expect(render([...boiler, ...tank, ...low, ...station(3)], width)).toContain(
          '>38.3°<'
        );
      }
      // a hot water tank keeps its own temperature only
      expect(dhwCircuits([...tank, ...low])[0]!.middle).toBeUndefined();
    });

    it('takes the temperature of the tank from the station when it has none', () => {
      const mode = item('thermostat:dhw/mode', 'auto', 'dhw');
      expect(dhwCircuits([mode, ...station(3)]).map((w) => w.temp)).toEqual([
        61, 48.5
      ]);
    });
  });

  it('draws warm water above the cold, by Celsius when Fahrenheit is shown', () => {
    // [y, height] of the warm and the cold part
    const tank = (v: number, unit: DeviceValueUOM) => {
      const html = render([
        item('boiler:curflowtemp', 40, '', unit),
        item('boiler:dhw/curtemp', v, 'dhw', unit)
      ]);
      return ['warm', 'cold'].map((part) =>
        new RegExp(
          `y="([\\d.]+)" width="48" height="([\\d.]+)" fill="var\\(--hp-${part}\\)"`
        )
          .exec(html)!
          .slice(1)
          .map(Number)
      );
    };
    const [warm, cold] = tank(35, DeviceValueUOM.DEGREES);
    expect([warm![1], cold![1]]).toEqual([47, 47]);
    expect(cold![0]).toBe(warm![0]! + 47);
    expect(tank(95, DeviceValueUOM.FAHRENHEIT)).toEqual([warm, cold]);
    expect(tank(5, DeviceValueUOM.DEGREES)[0]![1]).toBe(0);
    expect(tank(70, DeviceValueUOM.DEGREES)[1]![1]).toBe(0);
  });
});

describe('tank of the heat pump schematic', () => {
  // the height of the warm water in the tank
  const fill = (unit: DeviceValueUOM, temp: number, set: number) => {
    const html = renderToStaticMarkup(
      createElement(TypesafeI18n, {
        locale: 'en',
        children: createElement(
          MemoryRouter,
          null,
          createElement(HpSchematic, {
            items: [
              ...heatPump,
              item('boiler:dhw/curtemp', temp, 'dhw', unit),
              item('boiler:dhw/seltemp', set, 'dhw', unit)
            ]
          })
        )
      })
    );
    const height = /width="22" height="([\d.]+)" fill="var\(--hp-warm\)"/.exec(
      html
    )![1]!;
    return Math.round(Number(height) * 10) / 10;
  };

  it('is filled the same in Fahrenheit as in Celsius', () => {
    const half = fill(DeviceValueUOM.DEGREES, 30, 50);
    expect(half).toBe(30);
    expect(fill(DeviceValueUOM.FAHRENHEIT, 86, 122)).toBe(half);
  });
});

describe('plant data', () => {
  it('needs a boiler flow temperature or a heating circuit', () => {
    expect(hasPlantView([])).toBe(false);
    expect(hasPlantView(ventilation)).toBe(false);
    expect(hasPlantView(circuit(1))).toBe(true);
    expect(hasPlantView([item('boiler:curflowtemp', 30)])).toBe(true);
  });

  it('asks the mixer pump first, then the demand', () => {
    const [direct] = plantCircuits(circuit(1));
    expect(direct).toMatchObject({ on: true, hasPump: false, valve: undefined });
    const stopped = circuit(1, true).map((i) =>
      i.key === 'mixer:hc/pumpstatus' ? item(i.key, 'off', 'hc1') : i
    );
    expect(plantCircuits(stopped)[0]).toMatchObject({ on: false, hasPump: true });
  });

  it('asks PC1 for the first circuit of a heat pump without a mixer module', () => {
    const plant = (...pumps: SysItem[]) =>
      plantCircuits([...pumps, ...circuit(1), ...circuit(2)]);
    const [first, second] = plant(item('boiler:pc1on', 'off'));
    expect(first).toMatchObject({ on: false, hasPump: true });
    expect(second).toMatchObject({ on: true, hasPump: false });
    expect(plant(item('boiler:pc1rate', 40))[0]!.on).toBe(true);
    expect(plant(item('boiler:pc1rate', 0))[0]!.on).toBe(false);
    // no reading: the speed, else the demand
    const none = item('boiler:pc1on', '');
    expect(plant(none, item('boiler:pc1rate', 0))[0]!.on).toBe(false);
    expect(plant(none)[0]).toMatchObject({ on: true, hasPump: false });
    // its own mixer module wins
    expect(
      plantCircuits([item('boiler:pc1on', 'off'), ...circuit(1, true)])[0]!.on
    ).toBe(true);
  });

  it('calls a set temperature of 0 set back', () => {
    const [c] = plantCircuits([item('thermostat:hc/seltemp', 0, 'hc1')]);
    expect(c).toMatchObject({ setback: true, target: undefined });
    const f = (key: string, v: number) =>
      item(key, v, 'hc1', DeviceValueUOM.FAHRENHEIT);
    expect(
      plantCircuits([
        f('thermostat:hc/seltemp', 32),
        f('thermostat:hc/targetflowtemp', 32)
      ])[0]
    ).toMatchObject({ setback: true, target: undefined, on: false });
    expect(
      plantCircuits([
        f('thermostat:hc/seltemp', 70),
        f('thermostat:hc/targetflowtemp', 95)
      ])[0]
    ).toMatchObject({ setback: false, target: 70, on: true });
  });

  it('counts dhw as the first hot water circuit and sorts by number', () => {
    const items = [10, 2, 1].flatMap(water);
    expect(dhwCircuits(items).map((w) => w.no)).toEqual([1, 2, 10]);
  });
});

describe('direction on the main pipes', () => {
  const tap = (at: number, source: boolean, active = true) => ({
    at,
    source,
    active
  });
  const directions = (...taps: ReturnType<typeof tap>[]) =>
    trunk(taps).map((s) => s.direction);

  it('runs from the source to the consumers on either side', () => {
    expect(directions(tap(0, true), tap(10, false))).toEqual([1]);
    expect(directions(tap(0, false), tap(10, true))).toEqual([-1]);
    expect(directions(tap(0, false), tap(5, true), tap(10, false))).toEqual([-1, 1]);
  });

  it('stands behind the last consumer that takes heat', () => {
    expect(directions(tap(0, true), tap(5, false), tap(10, false, false))).toEqual([
      1, 0
    ]);
  });
});
