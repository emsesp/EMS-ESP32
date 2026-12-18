import { describe, expect, it } from 'vitest';

import Schema from './schema';
import type { ValidateFieldsError } from './schema';

const run = async (schema: Schema, source: Record<string, unknown>) => {
  let result: ValidateFieldsError = {};
  await schema.validate(source, {}, (_errors, fields) => {
    result = fields;
  });
  return result;
};

describe('Schema', () => {
  it('reports required fields that are empty', async () => {
    const schema = new Schema({ name: { required: true, message: 'needed' } });
    for (const value of [undefined, null, '']) {
      expect((await run(schema, { name: value })).name?.[0]?.message).toBe('needed');
    }
  });

  it('does not treat 0 as empty', async () => {
    const schema = new Schema({ port: { required: true, message: 'needed' } });
    expect(await run(schema, { port: 0 })).toEqual({});
  });

  it('skips non-required rules for empty values', async () => {
    const schema = new Schema({
      ssid: { type: 'string', max: 3, message: 'too long' }
    });
    expect(await run(schema, { ssid: '' })).toEqual({});
  });

  it('uses min/max as numeric bounds for numbers', async () => {
    const schema = new Schema({
      channel: { type: 'number', min: 1, max: 14, message: 'range' }
    });
    expect(await run(schema, { channel: 1 })).toEqual({});
    expect(await run(schema, { channel: 14 })).toEqual({});
    expect((await run(schema, { channel: 0 })).channel).toHaveLength(1);
    expect((await run(schema, { channel: 15 })).channel).toHaveLength(1);
    expect((await run(schema, { channel: NaN })).channel).toHaveLength(1);
    expect((await run(schema, { channel: '5' })).channel).toHaveLength(1);
  });

  it('uses min/max as length bounds for strings', async () => {
    const schema = new Schema({
      password: { type: 'string', min: 8, max: 10, message: 'length' }
    });
    expect(await run(schema, { password: '12345678' })).toEqual({});
    expect((await run(schema, { password: '1234567' })).password).toHaveLength(1);
    expect((await run(schema, { password: '12345678901' })).password).toHaveLength(
      1
    );
  });

  it('checks patterns', async () => {
    const schema = new Schema({
      code: { type: 'string', pattern: /^[a-z]+$/, message: 'letters' }
    });
    expect(await run(schema, { code: 'abc' })).toEqual({});
    expect((await run(schema, { code: 'ab1' })).code?.[0]?.message).toBe('letters');
  });

  it('always runs custom validators and collects every error for a field', async () => {
    const schema = new Schema({
      value: [
        { required: true, message: 'needed' },
        {
          validator(_rule, _value, callback) {
            callback('custom');
          }
        }
      ]
    });
    const errors = await run(schema, { value: '' });
    expect(errors.value?.map((e) => e.message)).toEqual(['needed', 'custom']);
  });

  it('turns a throwing validator into an error message', async () => {
    const schema = new Schema({
      value: {
        validator() {
          throw new Error('boom');
        }
      }
    });
    expect((await run(schema, { value: 'x' })).value?.[0]?.message).toBe('boom');
  });

  it('fills the field name into the required template', async () => {
    const schema = new Schema({ host: { required: true } }).messages({
      required: '%s is missing'
    });
    expect((await run(schema, {})).host?.[0]?.message).toBe('host is missing');
  });
});
