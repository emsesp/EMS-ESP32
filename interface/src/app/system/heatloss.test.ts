import { describe, expect, it } from 'vitest';

import { heatLoss, powerAt } from './heatloss';

// a house that loses 200 W/K and needs no heating above 16 °C
const house = (n: number, noise = 0) => {
  const t_mean = Array.from({ length: n }, (_, i) => -8 + (i % 21));
  const heat = t_mean.map(
    (t, i) => (200 * (16 - t) * 24) / 1000 + (i % 2 ? noise : -noise)
  );
  return { heat, t_mean };
};

describe('heat loss of the house', () => {
  it('finds the heat loss and where the heating stops', () => {
    const { fit } = heatLoss(house(60, 2));
    expect(fit?.loss).toBeCloseTo(200, -1);
    expect(fit?.limit).toBeCloseTo(16, 0);
    expect(powerAt(fit!, -10)).toBeGreaterThan(5000);
    expect(powerAt(fit!, 25)).toBe(0);
  });

  it('leaves out mild days and days without heating', () => {
    const { heat, t_mean } = house(42);
    const clean = heatLoss({ heat, t_mean });
    const more = heatLoss({ heat: [...heat, 30, 0.2], t_mean: [...t_mean, 18, 5] });
    expect(more.days).toEqual(clean.days);
  });

  it('gives nothing with few, alike or scattered days', () => {
    expect(heatLoss({ heat: [], t_mean: [] })).toMatchObject({ days: [], span: 0 });
    expect(heatLoss(house(20)).fit).toBeUndefined();
    const alike = { heat: Array(30).fill(50), t_mean: Array(30).fill(3) };
    expect(heatLoss(alike).fit).toBeUndefined();
    expect(heatLoss(alike).scattered).toBe(false);
    expect(heatLoss(house(60, 60)).fit).toBeUndefined();
    expect(heatLoss(house(60, 60)).scattered).toBe(true);
  });
});
