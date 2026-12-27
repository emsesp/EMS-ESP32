import type { EntityItem } from './types';

// A stored value the user didn't change is left out, the gateway then keeps the current one:
// the scheduler, API or MQTT may have changed it since the page was loaded.
export const entityPayload = (
  items: readonly EntityItem[],
  loaded: readonly EntityItem[]
) =>
  items.map(({ value, ...ei }) => {
    const old = loaded.find((o) => o.id === ei.id);
    const keep =
      old && old.name === ei.name && old.ram === ei.ram && old.value === value;
    return keep ? ei : { ...ei, value };
  });
