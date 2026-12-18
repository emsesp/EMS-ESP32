import { describe, expect, it } from 'vitest';

import { ventEfficiency } from './VentCard';

describe('ventEfficiency', () => {
  it('is (supply - outdoor) / (extract - outdoor)', () => {
    expect(ventEfficiency(6.3, 20.2, 21.8)).toBeCloseTo(0.897, 3);
  });

  it('works when cooling in summer, with the outdoor air warmer', () => {
    expect(ventEfficiency(30, 24, 22)).toBeCloseTo(0.75, 3);
  });

  it('is left out when inside and outside are too close to tell', () => {
    expect(ventEfficiency(20, 21, 22)).toBeUndefined();
  });

  it('is left out when a temperature is missing or the result is impossible', () => {
    expect(ventEfficiency(undefined, 20, 22)).toBeUndefined();
    expect(ventEfficiency(5, 2, 21)).toBeUndefined();
  });
});
