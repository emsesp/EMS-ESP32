import type { DeviceValue } from '../main/types';
import { findItem, str } from './model';
import type { SysItem } from './model';

// Values of an EEBUS gateway (K40RF) for the EEBUS card.

const FOUND_MAX = 5; // places in the gateway's list of found devices
// index in enum_eebusStatus of the firmware
const NOT_PAIRED = 0;
const CONNECTED = 1;
const NO_TRUST = 3;
const LPC_NOT_PAIRED = 5; // index in enum_eebusLpcState
const NO_LIMIT = 65535;

export interface EebusDevice {
  ski: string;
  name: string;
}

export interface FoundDevice extends EebusDevice {
  place: number; // 1..5, for the command "pair n"
  id: string; // id of the SKI in the device data
}

export interface EebusState {
  status: SysItem;
  isPaired: boolean;
  isConnected: boolean;
  noTrust: boolean; // the other device doesn't trust the gateway
  paired: EebusDevice;
  found: FoundDevice[];
  lpcState?: SysItem | undefined;
  limit?: SysItem | undefined; // only when there is one
  since?: SysItem | undefined; // start of the limit, the gateway doesn't send its end
  failsafe: SysItem[]; // limit and duration when the connection is lost, empty before the first connection
  command?: SysItem | undefined;
}

export const eebusState = (items: readonly SysItem[]): EebusState | null => {
  const get = (name: string) => findItem(items, `gateway:${name}`);
  const text = (name: string) => str(get(name)?.dv.v);
  const status = get('eebusstatus');
  if (!status) return null;

  const found: FoundDevice[] = [];
  for (let place = 1; place <= FOUND_MAX; place++) {
    const item = get(`eebusfoundski${place}`);
    const ski = str(item?.dv.v);
    const name = text(`eebusfoundname${place}`);
    // a K40RF also listed a SKI without a name that no device in the network had any more
    if (item && ski && name) found.push({ place, id: item.dv.id, ski, name });
  }
  const limit = get('eebuslpclimit');
  const since = get('eebuslpcsince');
  const lpcState = get('eebuslpcstate');
  return {
    status,
    isPaired: status.dv.n !== NOT_PAIRED,
    isConnected: status.dv.n === CONNECTED,
    noTrust: status.dv.n === NO_TRUST,
    paired: { ski: text('eebusski'), name: text('eebusname') },
    found,
    lpcState,
    limit: limit && Number(limit.dv.v) < NO_LIMIT ? limit : undefined,
    since: str(since?.dv.v) ? since : undefined,
    // without a connection the gateway sends 0 or the values from before
    failsafe:
      lpcState?.dv.n === LPC_NOT_PAIRED
        ? []
        : [get('eebusfailsafelimit'), get('eebusfailsafetime')].filter(
            (i) => i !== undefined
          ),
    command: get('eebuspairing')
  };
};

// the command only has the place, and a new search (also one at the heat pump) can put another device there
export const isStillFound = (
  nodes: readonly DeviceValue[],
  device: FoundDevice
): boolean => nodes.some((n) => n.id === device.id && n.v === device.ski);

// in groups of 4, easier to compare with the one printed on a device
export const formatSki = (ski: string): string =>
  (ski.match(/.{1,4}/g) ?? []).join(' ');
