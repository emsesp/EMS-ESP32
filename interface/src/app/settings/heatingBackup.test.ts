import { describe, expect, it, vi } from 'vitest';

import {
  type HeatingBackup,
  type HeatingBackupDevice,
  buildRows,
  isHeatingBackup
} from './heatingBackup';

vi.mock('api/endpoints', () => ({ alovaInstance: {} }));

const device = (
  deviceId: number,
  values: HeatingBackupDevice['values'],
  productId = 158
): HeatingBackupDevice => ({
  type: 'thermostat',
  name: `thermostat ${deviceId}`,
  deviceId,
  productId,
  version: '1.0',
  values
});

const backup = (
  devices: HeatingBackupDevice[],
  fahrenheit = false
): HeatingBackup => ({
  type: 'heatingbackup',
  version: '3.10.0',
  fahrenheit,
  devices
});

const statuses = (b: HeatingBackup, now: HeatingBackup) =>
  Object.fromEntries(buildRows(b, now).map((r) => [r.cmd, r.status]));

describe('buildRows', () => {
  it('marks values of the same, connected device as ok', () => {
    const b = backup([device(0x10, { 'hc1/seltemp': 21 })]);
    const now = backup([device(0x10, { 'hc1/seltemp': 19 })]);
    expect(buildRows(b, now)).toMatchObject([
      { cmd: 'hc1/seltemp', backup: 21, now: 19, status: 'ok' }
    ]);
  });

  it('flags a device that is gone, replaced or in the other unit', () => {
    const b = backup([device(0x10, { 'hc1/seltemp': 21 })]);
    expect(statuses(b, backup([]))).toEqual({ 'hc1/seltemp': 'disconnected' });
    expect(statuses(b, backup([device(0x10, { 'hc1/seltemp': 21 }, 192)]))).toEqual({
      'hc1/seltemp': 'mismatch'
    });
    expect(statuses(b, backup([device(0x10, { 'hc1/seltemp': 21 })], true))).toEqual(
      {
        'hc1/seltemp': 'unit'
      }
    );
  });

  it('flags a value the device no longer has', () => {
    const b = backup([device(0x10, { 'hc1/seltemp': 21 })]);
    expect(statuses(b, backup([device(0x10, {})]))).toEqual({
      'hc1/seltemp': 'missing'
    });
  });

  it('flags a command another device of the same type also has', () => {
    const b = backup([device(0x10, { 'hc1/seltemp': 21, minexttemp: -10 })]);
    const now = backup([
      device(0x10, { 'hc1/seltemp': 19, minexttemp: -12 }),
      device(0x18, { 'hc1/seltemp': 20 })
    ]);
    expect(statuses(b, now)).toEqual({
      'hc1/seltemp': 'ambiguous',
      minexttemp: 'ok'
    });
  });
});

describe('isHeatingBackup', () => {
  it('accepts a backup and rejects values that cannot be sent', () => {
    expect(isHeatingBackup(backup([device(0x10, { mode: 'auto', on: true })]))).toBe(
      true
    );
    expect(isHeatingBackup({ ...backup([]), type: 'settings' })).toBe(false);
    expect(
      isHeatingBackup(
        backup([device(0x10, { mode: { v: 1 } as unknown as string })])
      )
    ).toBe(false);
  });
});
