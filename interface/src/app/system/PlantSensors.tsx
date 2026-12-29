import { useRef, useState } from 'react';
import { useSearchParams } from 'react-router';

import { Button, IconButton, Listbox, toast } from 'components/ui';
import { useI18nContext } from 'i18n/i18n-react';

import type { ViewLevels } from '../../api/app';
import { TitleActions } from './HomeHeader';
import { PlantView, TOP, dhwCircuits, plantData, waterName } from './PlantView';
import type { Sensors } from './SensorsOverview';
import type { SysItem } from './model';
import type { LevelItems } from './viewLevels';

// The gateway's own sensors in the system view. Nobody knows where a sensor is fitted, so nothing is
// shown until it has been given a place. A place at a pipe or part takes one temperature sensor, the
// line at the top takes any number. The choice is kept on the gateway, in the store of the view levels.

const PREFIX = 'plant|';

export interface PlacedSensor {
  slot: string; // 'top', 'boiler', 'dhw', 'dhw2', 'hc1.flow', 'hc1.return'
  key: string; // of the sensor, 't<id>' or 'a<id>'
  name: string;
  value: string;
}

// the stored keys are plant|<slot>|<sensor>
export const storedPlaces = (stored: ViewLevels): Map<string, string> => {
  const places = new Map<string, string>();
  for (const k of Object.keys(stored)) {
    if (!k.startsWith(PREFIX)) continue;
    const [slot, ...sensor] = k.slice(PREFIX.length).split('|');
    if (slot && sensor.length) places.set(sensor.join('|'), slot);
  }
  return places;
};

// the store with this sensor moved to the slot ('' takes it out of the picture)
export const withPlace = (
  stored: ViewLevels,
  sensor: string,
  slot: string
): ViewLevels => {
  const next: ViewLevels = {};
  const places = storedPlaces(stored);
  for (const [k, v] of Object.entries(stored)) {
    if (!k.startsWith(PREFIX)) next[k] = v;
  }
  places.delete(sensor);
  for (const [other, at] of places) {
    // one sensor per pipe or part: the newcomer replaces the one that was there
    if (slot === TOP || at !== slot) next[`${PREFIX}${at}|${other}`] = 1;
  }
  if (slot) next[`${PREFIX}${slot}|${sensor}`] = 1;
  return next;
};

interface Props {
  items: readonly SysItem[];
  sensors: Sensors;
  stored: ViewLevels;
  // undefined when the places can't be changed (not an administrator, older firmware)
  save: LevelItems['save'];
}

export const PlantPage = ({ items, sensors, stored, save }: Props) => {
  const { LL } = useI18nContext();
  const [open, setOpen] = useState(false);
  const picture = useRef<HTMLDivElement>(null);
  const [, setParams] = useSearchParams();
  const all = [...sensors.temps, ...sensors.analogs];
  const places = storedPlaces(stored);
  const { circuits, hasBoiler } = plantData(items);
  const waters = dhwCircuits(items);

  // the places this plant has for a temperature
  const slots = [
    ...circuits.flatMap((c) => {
      const name = LL.SYS_HC(c.tag.slice(2));
      const id = c.tag;
      return [
        // a mixer that reports its own flow temperature has that place taken
        ...(c.flow === undefined
          ? [{ value: `${id}.flow`, label: `${name}: ${LL.SYS_FLOW()}` }]
          : []),
        { value: `${id}.return`, label: `${name}: ${LL.SYS_RETURN()}` }
      ];
    }),
    ...(hasBoiler
      ? [
          {
            value: 'boiler',
            label:
              items.find((i) => i.devType === 'boiler')?.typeName ??
              LL.SYS_PLANT_VIEW()
          }
        ]
      : []),
    ...waters.map((w) => ({
      value: w.no === 1 ? 'dhw' : `dhw${w.no}`,
      label: waterName(LL, waters, w)
    }))
  ];

  const placed: PlacedSensor[] = all.flatMap((s) => {
    const slot = places.get(s.key);
    if (!slot) return [];
    // the chips at pipes and parts are small and show degrees like the rest of the picture
    const value =
      slot === TOP ? s.value : s.value.replace(/\s*\u00b0[CF]$/, '\u00b0');
    return [{ slot, key: s.key, name: s.name, value }];
  });

  const choose = async (sensor: string, slot: string) => {
    try {
      await save!((levels) => withPlace(levels, sensor, slot));
    } catch (error) {
      toast.error(error instanceof Error ? error.message : String(error));
    }
  };

  return (
    <>
      {/* iPhones can't show a part of a page in full screen */}
      {document.fullscreenEnabled && (
        <TitleActions>
          <Button
            size="sm"
            color="neutral"
            icon="fullscreen"
            onClick={() => void picture.current?.requestFullscreen()}
          >
            {LL.SYS_PLANT_FULLSCREEN()}
          </Button>
        </TitleActions>
      )}
      <div ref={picture} className="sys-plant">
        <PlantView items={items} sensors={placed} />
        {/* only shown in full screen and on the kiosk: a tablet has no Escape key */}
        <IconButton
          icon="close"
          label={LL.CLOSE()}
          plain
          className="sys-plant-close"
          onClick={() =>
            document.fullscreenElement
              ? void document.exitFullscreen()
              : setParams({})
          }
        />
      </div>
      {save && all.length > 0 && (
        <div className="sys-plant-sensors">
          <Button
            size="sm"
            color="neutral"
            icon="sensors"
            aria-expanded={open}
            onClick={() => setOpen(!open)}
          >
            {LL.SYS_PLANT_SENSORS()}
          </Button>
          {open &&
            all.map((s) => (
              <Listbox
                key={s.key}
                fullWidth
                label={`${s.name} (${s.value})`}
                value={places.get(s.key) ?? ''}
                onChange={(slot) => void choose(s.key, slot)}
                options={[
                  { value: '', label: LL.SYS_PLANT_SENSOR_NONE() },
                  { value: TOP, label: LL.SYS_PLANT_SENSOR_TOP() },
                  // only temperatures belong to a pipe or part
                  ...(s.key.startsWith('t') ? slots : [])
                ]}
              />
            ))}
        </div>
      )}
    </>
  );
};
