import { createElement } from 'react';
import { renderToStaticMarkup } from 'react-dom/server';
import { MemoryRouter } from 'react-router';

import { AuthenticatedContext } from 'contexts/authentication';
import TypesafeI18n from 'i18n/i18n-react';
import { describe, expect, it } from 'vitest';

import { DeviceValueUOM } from '../main/types';
import { HcTile } from './Tiles';
import { type SysItem, fittedSeries } from './model';

const item = (key: string, v: number | string): SysItem =>
  ({
    uid: key,
    key,
    tag: 'hc1',
    devType: key.split(':')[0],
    devId: 1,
    name: key,
    level: 1,
    dv: { id: `00${key}`, v, u: DeviceValueUOM.NONE }
  }) as unknown as SysItem;

const circuit = (activated: string) => [
  item('thermostat:hc/currtemp', 20),
  item('mixer:hc/activated', activated),
  item('mixer:hc/flowtemphc', 31),
  item('mixer:hc/valvestatus', 40),
  item('mixer:hc/pumpstatus', 'on')
];

describe('a circuit without a mixing valve', () => {
  const series = [
    { name: 'flowtemphc', tag: 'hc1' },
    { name: 'flowtemphc', tag: 'hc2' },
    { name: 'currtemp', tag: 'hc1' }
  ];

  it('has no flow temperature line in the history', () => {
    expect(fittedSeries(series, circuit('off'))).toEqual(series.slice(1));
    expect(fittedSeries(series, circuit('on'))).toEqual(series);
    // a module that does not say whether a valve is fitted keeps its line
    expect(fittedSeries(series, [])).toEqual(series);
  });

  it('shows its pump but no valve and flow temperature on the card', () => {
    const card = (activated: string) =>
      renderToStaticMarkup(
        createElement(
          AuthenticatedContext.Provider,
          { value: { me: { username: 'a', admin: true } } as never },
          createElement(TypesafeI18n, {
            locale: 'en',
            children: createElement(
              MemoryRouter,
              null,
              createElement(HcTile, {
                tag: 'hc1',
                items: circuit(activated),
                edits: {} as never
              })
            )
          })
        )
      );
    // the values of the rows below the room temperature
    const rows = (html: string) =>
      [...html.matchAll(/<span><\/span><span>([^<]*)<\/span>/g)].map((m) => m[1]);
    expect(rows(card('on'))).toEqual(['31', '40', 'On']);
    expect(rows(card('off'))).toEqual(['On']);
  });
});
