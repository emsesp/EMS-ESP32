import { describe, expect, it } from 'vitest';

import {
  formatDateTime,
  formatDateTimeMinutes,
  formatLocalDateTime,
  formatNumber,
  prettyDateTime
} from './time';

describe('formatNumber', () => {
  it('uses the locale separators', () => {
    expect(formatNumber(17677.18, 'en')).toBe('17,677.18');
    expect(formatNumber(17677.18, 'de')).toBe('17.677,18');
    expect(formatNumber(5, 'en', 1)).toBe('5.0');
  });

  it('keeps grouping for 4 digit numbers in Bulgarian', () => {
    expect(formatNumber(2048, 'bg').replace(/\s/g, ' ')).toBe('2 048');
  });
});

describe('formatDateTime', () => {
  it('ignores anything after the seconds', () => {
    expect(formatDateTime('2026-11-13T18:02:09.123+01:00', 'bg')).toBe(
      '13.11.2026, 18:02:09'
    );
  });

  it('returns "Invalid date" for bad input', () => {
    expect(formatDateTime('', 'en')).toBe('Invalid date');
    expect(formatDateTime('not a date', 'en')).toBe('Invalid date');
  });
});

describe('formatDateTimeMinutes', () => {
  it('formats Bulgarian dates by hand', () => {
    expect(formatDateTimeMinutes(new Date(2026, 0, 5, 7, 4, 59), 'bg')).toBe(
      '05.01.2026, 07:04'
    );
  });
});

describe('formatLocalDateTime', () => {
  it('returns the local time without a timezone', () => {
    expect(formatLocalDateTime(new Date(2026, 11, 31, 23, 59, 58))).toBe(
      '2026-12-31T23:59:58'
    );
  });

  it('returns "Invalid date" for an invalid Date', () => {
    expect(formatLocalDateTime(new Date('x'))).toBe('Invalid date');
  });
});

describe('prettyDateTime', () => {
  it('adds the relative time', () => {
    const twoHoursAgo = new Date(Date.now() - 2 * 3600 * 1000);
    expect(prettyDateTime('en', twoHoursAgo)).toMatch(/\(2 hours ago\)$/);
  });

  it('returns "Invalid date" for an invalid Date', () => {
    expect(prettyDateTime('en', new Date(NaN))).toBe('Invalid date');
  });
});
