import type { MqttSettingsType } from 'types';
import { describe, expect, it } from 'vitest';

import { createMqttSettingsValidator, isFingerprint, tlsCheckOf } from './mqtt';
import { validate } from './shared';

const FINGERPRINT = 'a1b2c3d4e5f60718293a4b5c6d7e8f9012345678';
const FINGERPRINT_COLONS = FINGERPRINT.match(/../g)!.join(':');

const settings = (overrides: Partial<MqttSettingsType> = {}) =>
  ({
    enabled: true,
    enableTLS: false,
    host: 'broker.local',
    base: 'ems-esp',
    port: 1883,
    keep_alive: 60,
    publish_time_heartbeat: 60,
    ...overrides
  }) as MqttSettingsType;

const fieldErrors = async (
  mqtt: MqttSettingsType,
  tlsCheck?: Parameters<typeof createMqttSettingsValidator>[1]
) => {
  try {
    await validate(createMqttSettingsValidator(mqtt, tlsCheck), mqtt);
    return {};
  } catch (error) {
    return (error as { fieldErrors: Record<string, unknown> }).fieldErrors;
  }
};

describe('isFingerprint', () => {
  it('accepts 40 hex digits with or without colons and whitespace', () => {
    expect(isFingerprint(FINGERPRINT)).toBe(true);
    expect(isFingerprint(FINGERPRINT.toUpperCase())).toBe(true);
    expect(isFingerprint(FINGERPRINT_COLONS)).toBe(true);
    expect(isFingerprint(` ${FINGERPRINT_COLONS}\n`)).toBe(true);
  });

  it('rejects the wrong length or non-hex characters', () => {
    expect(isFingerprint(FINGERPRINT.slice(2))).toBe(false);
    expect(isFingerprint(`${FINGERPRINT}00`)).toBe(false);
    expect(isFingerprint(FINGERPRINT.replace('a', 'g'))).toBe(false);
  });
});

describe('tlsCheckOf', () => {
  it('maps the stored rootCA to how the broker is checked', () => {
    expect(tlsCheckOf()).toBe('none');
    expect(tlsCheckOf('')).toBe('none');
    expect(tlsCheckOf('insecure')).toBe('none');
    expect(tlsCheckOf(FINGERPRINT_COLONS)).toBe('fingerprint');
    expect(tlsCheckOf('-----BEGIN CERTIFICATE-----\nMIIB...')).toBe('ca');
  });
});

describe('createMqttSettingsValidator', () => {
  it('accepts valid settings', async () => {
    expect(await fieldErrors(settings())).toEqual({});
  });

  it('skips every check when MQTT is disabled', async () => {
    expect(
      await fieldErrors(settings({ enabled: false, host: '', port: -1 }))
    ).toEqual({});
  });

  it('checks the port, keep alive and heartbeat ranges', async () => {
    expect(await fieldErrors(settings({ port: 0, keep_alive: 86400 }))).toEqual({});
    const errors = await fieldErrors(
      settings({ port: 65536, keep_alive: 0, publish_time_heartbeat: 9 })
    );
    expect(Object.keys(errors).sort()).toEqual([
      'keep_alive',
      'port',
      'publish_time_heartbeat'
    ]);
  });

  it('requires a valid host', async () => {
    expect(await fieldErrors(settings({ host: '' }))).toHaveProperty('host');
    expect(await fieldErrors(settings({ host: 'mqtt://x' }))).toHaveProperty('host');
  });

  it('validates rootCA only for the selected TLS check', async () => {
    const tls = (rootCA: string) => settings({ enableTLS: true, rootCA });
    expect(await fieldErrors(tls('not hex'), 'none')).toEqual({});
    expect(await fieldErrors(tls('not hex'), 'fingerprint')).toHaveProperty(
      'rootCA'
    );
    expect(await fieldErrors(tls(FINGERPRINT_COLONS), 'fingerprint')).toEqual({});
    expect(await fieldErrors(tls(''), 'ca')).toHaveProperty('rootCA');
    expect(await fieldErrors(tls('-----BEGIN CERTIFICATE-----'), 'ca')).toEqual({});
  });
});
