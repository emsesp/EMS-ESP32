import { describe, expect, it } from 'vitest';

import { suppliedTotal } from './EnergyCard';
import type { SysItem } from './model';

const items = (values: Record<string, number>) =>
  Object.entries(values).map(([key, v]) => ({ key, dv: { v } }) as SysItem);

describe('total heat supplied', () => {
  it('adds up the parts when the total is only the booster (EnviLine)', () => {
    const parts = {
      'boiler:nrgsuppheating': 34840,
      'boiler:dhw/nrgsupp': 19523,
      'boiler:nrgsuppcooling': 5768
    };
    expect(suppliedTotal(items({ 'boiler:nrgsupptotal': 1537, ...parts }))).toBe(
      60131
    );
    expect(suppliedTotal(items({ 'boiler:nrgsupptotal': 60200, ...parts }))).toBe(
      60200
    );
    expect(suppliedTotal(items(parts))).toBeUndefined();
  });
});
