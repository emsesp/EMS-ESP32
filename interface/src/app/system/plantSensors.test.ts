import { createElement } from 'react';
import { renderToStaticMarkup } from 'react-dom/server';

import TypesafeI18n from 'i18n/i18n-react';
import { describe, expect, it, vi } from 'vitest';

import { storedPlaces, withPlace } from './PlantSensors';
import { useSensors } from './SensorsOverview';

// one analog sensor: the id is its place in the list, the GPIO is what stays
vi.mock('alova/client', () => ({
  useRequest: () => ({
    data: { ts: [], as: [{ id: 1, g: 35, n: 'motor', v: 1, u: 0, t: 7 }] },
    send: vi.fn()
  })
}));

describe('places of the sensors in the system view', () => {
  it('keeps the view levels and the other sensors', () => {
    let stored = { 'boiler:burnstarts': 2 as const };
    stored = withPlace(stored, 't28-AA', 'hc1.return') as typeof stored;
    stored = withPlace(stored, 't28-BB', 'top') as typeof stored;
    stored = withPlace(stored, 'a5', 'top') as typeof stored;
    expect(stored['boiler:burnstarts']).toBe(2);
    expect([...storedPlaces(stored)].sort()).toEqual([
      ['a5', 'top'],
      ['t28-AA', 'hc1.return'],
      ['t28-BB', 'top']
    ]);
  });

  it('puts one sensor at a pipe and moves or removes it', () => {
    let stored = withPlace({}, 't1', 'hc1.flow');
    stored = withPlace(stored, 't2', 'hc1.flow');
    expect([...storedPlaces(stored)]).toEqual([['t2', 'hc1.flow']]);
    stored = withPlace(stored, 't2', 'dhw');
    expect([...storedPlaces(stored)]).toEqual([['t2', 'dhw']]);
    expect(withPlace(stored, 't2', '')).toEqual({});
  });
});

describe('keys of the sensors', () => {
  it('names an analog sensor by its GPIO, not by its place in the list', () => {
    let key = '';
    const Probe = () => {
      key = useSensors().analogs[0]!.key;
      return null;
    };
    renderToStaticMarkup(
      createElement(TypesafeI18n, { locale: 'en', children: createElement(Probe) })
    );
    expect(key).toBe('a35');
  });
});
