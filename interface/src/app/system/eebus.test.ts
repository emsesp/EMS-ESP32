import { describe, expect, it } from 'vitest';

import type { Device, DeviceEntity, DeviceValue } from '../main/types';
import { eebusState, formatSki, isStillFound } from './eebus';
import { buildItems } from './model';

const SKI = '0102030405060708090A0B0C0D0E0F10111213FF';
const gateway = { id: 1, t: 11, tn: 'Gateway', n: 'MX400' } as Device;

// the web UI finds the values by their short name, so the text of the name doesn't matter
const items = (values: Record<string, Partial<DeviceValue>>) =>
  buildItems(
    gateway,
    Object.entries(values).map(([id, dv]) => ({
      ...dv,
      id: `00x ${id}`
    })),
    Object.keys(values).map((id) => ({ id, n: `x ${id}` })) as DeviceEntity[]
  );

describe('eebusState', () => {
  it('is null for a gateway without EEBUS', () => {
    expect(eebusState([])).toBeNull();
  });

  it('keeps the place of a found device, leaves out one without a name', () => {
    const s = eebusState(
      items({
        eebusstatus: { v: 'not paired', n: 0 },
        eebuslpclimit: { v: 65535 },
        eebusfoundski2: { v: SKI },
        eebusfoundname2: { v: 'Box' },
        eebusfoundski3: { v: SKI },
        eebusfoundname3: { v: '' }
      })
    );
    expect(s?.isPaired).toBe(false);
    expect(s?.isConnected).toBe(false);
    expect(s?.found).toEqual([
      { place: 2, id: '00x eebusfoundski2', ski: SKI, name: 'Box' }
    ]);
    expect(s?.limit).toBeUndefined();
    expect(s?.since).toBeUndefined();
  });

  it('is paired when connected or disconnected, a limit of 0 W is a limit', () => {
    for (const n of [1, 2, 3]) {
      const s = eebusState(
        items({
          eebusstatus: { v: 'x', n },
          eebusski: { v: SKI },
          eebuslpclimit: { v: 0 },
          eebuslpcsince: { v: '22.12.2026 22:48' },
          eebusfailsafelimit: { v: 4200 },
          eebusfailsafetime: { v: 120 }
        })
      );
      expect(s?.isPaired).toBe(true);
      expect(s?.isConnected).toBe(n === 1);
      expect(s?.noTrust).toBe(n === 3);
      expect(s?.paired).toEqual({ ski: SKI, name: '' });
      expect(s?.limit?.dv.v).toBe(0);
      expect(s?.since?.dv.v).toBe('22.12.2026 22:48');
      expect(s?.failsafe.map((i) => i.dv.v)).toEqual([4200, 120]);
    }
  });

  it('has no failsafe values while paired but never connected', () => {
    const s = eebusState(
      items({
        eebusstatus: { v: 'trust missing', n: 3 },
        eebuslpcstate: { v: 'not paired', n: 5 },
        eebusfailsafelimit: { v: 0 },
        eebusfailsafetime: { v: 0 }
      })
    );
    expect(s?.isPaired).toBe(true);
    expect(s?.failsafe).toEqual([]);
  });
});

describe('isStillFound', () => {
  const device = { place: 1, id: '00ski 1', ski: SKI, name: 'Box' };
  const node = (id: string, v: string) => ({ id, v }) as DeviceValue;

  it('needs the same SKI at the same place', () => {
    expect(isStillFound([node('00ski 1', SKI)], device)).toBe(true);
    expect(isStillFound([node('00ski 1', 'A1'), node('00ski 2', SKI)], device)).toBe(
      false
    );
    expect(isStillFound([], device)).toBe(false);
  });
});

describe('formatSki', () => {
  it('groups by 4', () => {
    expect(formatSki(SKI)).toBe('0102 0304 0506 0708 090A 0B0C 0D0E 0F10 1112 13FF');
  });
});
