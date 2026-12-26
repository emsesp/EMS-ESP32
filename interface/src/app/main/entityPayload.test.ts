import { describe, expect, it } from 'vitest';

import { entityPayload } from './entityPayload';
import type { EntityItem } from './types';

const counter: EntityItem = {
  id: 0,
  ram: 2,
  name: 'counter',
  device_id: 0,
  type_id: 0,
  offset: 0,
  factor: 1,
  uom: 0,
  value_type: 7,
  value: 5,
  writeable: true,
  hide: false
};

const sent = (changes: Partial<EntityItem>) =>
  entityPayload([{ ...counter, ...changes }], [counter])[0];

describe('entityPayload', () => {
  it('leaves out a value the user did not change', () => {
    expect(sent({})).not.toHaveProperty('value');
    expect(sent({ hide: true })).toMatchObject({ hide: true });
    expect(sent({ hide: true })).not.toHaveProperty('value');
  });

  it('sends the value of an edited, renamed, moved or new entity', () => {
    expect(sent({ value: '0' })).toMatchObject({ value: '0' });
    expect(sent({ name: 'other' })).toMatchObject({ value: 5 });
    expect(sent({ ram: 1 })).toMatchObject({ value: 5 });
    expect(sent({ id: 1 })).toMatchObject({ value: 5 });
  });
});
