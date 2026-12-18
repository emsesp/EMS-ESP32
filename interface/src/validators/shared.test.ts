import { describe, expect, it } from 'vitest';

import Schema from './schema';
import {
  HOSTNAME_VALIDATOR,
  IP_ADDRESS_VALIDATOR,
  IP_OR_HOSTNAME_VALIDATOR,
  ValidationError,
  validate
} from './shared';

const accepts = async (rule: Schema, value: string) => {
  try {
    await validate(rule, { value });
    return true;
  } catch (error) {
    if (error instanceof ValidationError) return false;
    throw error;
  }
};

const IP = new Schema({ value: IP_ADDRESS_VALIDATOR });
const HOSTNAME = new Schema({ value: HOSTNAME_VALIDATOR });
const IP_OR_HOSTNAME = new Schema({ value: IP_OR_HOSTNAME_VALIDATOR });

describe('IP_ADDRESS_VALIDATOR', () => {
  it.each([
    '0.0.0.0',
    '192.168.1.1',
    '255.255.255.255',
    ' 10.0.0.1 ',
    '::',
    '::1',
    'fe80::1',
    '2001:db8:85a3:0:0:8a2e:370:7334'
  ])('accepts %s', async (value) => {
    expect(await accepts(IP, value)).toBe(true);
  });

  it.each(['256.0.0.1', '192.168.1', '192.168.1.1.1', '01.2.3.4', 'abc', '1:2'])(
    'rejects %s',
    async (value) => {
      expect(await accepts(IP, value)).toBe(false);
    }
  );

  it('accepts an empty value so optional fields can stay blank', async () => {
    expect(await accepts(IP, '')).toBe(true);
  });

  it('reports the translated message', async () => {
    await expect(validate(IP, { value: 'nope' })).rejects.toMatchObject({
      fieldErrors: { value: [{ message: 'Must be an IP address' }] }
    });
  });
});

describe('HOSTNAME_VALIDATOR', () => {
  it.each(['ems-esp', 'ems-esp.local', 'a', 'x1.example.com'])(
    'accepts %s',
    async (value) => {
      expect(await accepts(HOSTNAME, value)).toBe(true);
    }
  );

  it.each(['-ems', 'ems-', 'ems_esp', 'ems esp', 'a..b', 'a'.repeat(201)])(
    'rejects %s',
    async (value) => {
      expect(await accepts(HOSTNAME, value)).toBe(false);
    }
  );
});

describe('IP_OR_HOSTNAME_VALIDATOR', () => {
  it.each(['192.168.1.10', 'broker.local', 'fe80::1'])(
    'accepts %s',
    async (value) => {
      expect(await accepts(IP_OR_HOSTNAME, value)).toBe(true);
    }
  );

  it.each(['mqtt://broker', 'broker:1883', 'ems esp'])(
    'rejects %s',
    async (value) => {
      expect(await accepts(IP_OR_HOSTNAME, value)).toBe(false);
    }
  );
});
