import { describe, expect, it } from 'vitest';

import { storedPlaces, withPlace } from './PlantSensors';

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
