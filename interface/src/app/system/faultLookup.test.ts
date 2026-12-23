import { describe, expect, it } from 'vitest';

import { type FaultIndexBrand, suggestBrands } from './faultIndex';
import { inScope, safeManuals } from './faultLookup';

describe('safeManuals', () => {
  it('keeps https links only', () => {
    const ok = { title: 'A', url: 'https://example.com/a.pdf' };
    expect(
      safeManuals([
        ok,
        { title: 'B', url: 'http://example.com/b.pdf' },
        { title: 'C', url: 'javascript:alert(1)' },
        { title: 'D', url: 'https://example.com/"onclick="x' },
        { title: 'E', url: "https://example.com/'x" },
        { title: 'F', url: 'https://example.com/a b' },
        { title: 5, url: 'https://example.com/c' },
        null
      ])
    ).toEqual([ok]);
  });
  it('accepts no list', () => {
    expect(safeManuals(undefined)).toEqual([]);
    expect(safeManuals('https://example.com')).toEqual([]);
  });
});

describe('inScope / suggestBrands', () => {
  const index: FaultIndexBrand[] = [
    { brand: 'bosch', products: [8, 172], names: ['Cerapur '] },
    { brand: 'buderus', products: [8], names: ['Logamax'] },
    { brand: 'junkers' }
  ];
  it('matches by product id', () => {
    expect(suggestBrands(index, { product: 172, name: '' })).toEqual(['bosch']);
    expect(suggestBrands(index, { product: 8, name: 'x' })).toEqual([
      'bosch',
      'buderus'
    ]);
  });
  it('matches by a word in the name, ignoring spaces and case', () => {
    expect(suggestBrands(index, { product: 1, name: 'CERAPUR 25' })).toEqual([
      'bosch'
    ]);
  });
  it('suggests nothing without index or match', () => {
    expect(suggestBrands(null, { product: 8, name: '' })).toEqual([]);
    expect(suggestBrands(index, { product: 1, name: 'other' })).toEqual([]);
    expect(inScope(undefined, { product: 8, name: '' })).toBe(false);
  });
});
