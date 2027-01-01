import { DeviceEntityMask, DeviceType } from '../main/types';
import type { Device, DeviceEntity, DeviceValue } from '../main/types';
import { CATALOG } from './catalog';
import type { CatalogEntry, SectionId } from './catalog';

// Data model of the System menu: assigns the values of the firmware (/rest/deviceData)
// via /rest/deviceEntities (short names) to the catalog and to a menu entry.

export const TYPE_NAME: Readonly<Record<number, string>> = {
  [DeviceType.BOILER]: 'boiler',
  [DeviceType.THERMOSTAT]: 'thermostat',
  [DeviceType.MIXER]: 'mixer',
  [DeviceType.SOLAR]: 'solar',
  [DeviceType.HEATPUMP]: 'heatpump',
  [DeviceType.GATEWAY]: 'gateway',
  [DeviceType.SWITCH]: 'switch',
  [DeviceType.CONTROLLER]: 'controller',
  [DeviceType.CONNECT]: 'connect',
  [DeviceType.ALERT]: 'alert',
  [DeviceType.EXTENSION]: 'extension',
  [DeviceType.HEATSOURCE]: 'heatsource',
  [DeviceType.VENTILATION]: 'ventilation',
  [DeviceType.WATER]: 'water',
  [DeviceType.POOL]: 'pool',
  // the custom entities the user added; shown on Home and in Overview
  [DeviceType.CUSTOM]: 'custom'
};

export interface SysItem {
  uid: string; // unique: device id + value id
  devId: number; // unique id of the device (for writeDeviceValue)
  devType: string;
  devName: string;
  prod: number; // product id of the device
  typeName: string; // translated device type, e.g. Boiler
  brand: string;
  key: string; // catalog key, e.g. thermostat:hc/seltemp
  tag: string; // z. B. hc1, dhw, '' (no Tag)
  label: string; // plain text from the firmware (without the tag prefix)
  dv: DeviceValue;
  ent?: DeviceEntity; // entity of the device, only known to administrators
  section: SectionId;
  level: 1 | 2;
  order: number;
  range?: { min: number; max: number; step: number };
  known: boolean;
  menu: string;
}

// a value as text, safely (the firmware sends a number, a text or nothing)
export const str = (v: unknown): string =>
  typeof v === 'string'
    ? v
    : typeof v === 'number' || typeof v === 'boolean'
      ? String(v)
      : '';

// "on" of a boolean in every language of the firmware (on and ON in locale_translations.h), lower case
export const ON_WORDS: ReadonlySet<string> = new Set([
  'on',
  'an',
  'aan',
  'på',
  'włączono',
  'wł.',
  'açık',
  'zap',
  'be',
  '开',
  'вкл.',
  'true',
  '1'
]);

export const isOn = (item: SysItem | undefined): boolean => {
  if (!item) return false;
  const v = item.dv.v;
  if (typeof v === 'boolean') return v;
  return ON_WORDS.has(str(v).trim().toLowerCase());
};

// a mixer module says with "activated" whether a mixing valve is fitted: without one it only drives
// the pump, and its valve position and flow temperature stay at 0
export const hasMixingValve = (activated: SysItem | undefined): boolean =>
  !activated || isOn(activated);

/** Without a mixing valve a circuit has no mixer flow temperature, so its history line would be a false one. */
export const fittedSeries = <T extends { name: string; tag?: string | undefined }>(
  series: readonly T[],
  items: readonly SysItem[]
): T[] =>
  series.filter(
    (s) =>
      s.name !== 'flowtemphc' ||
      hasMixingValve(findItem(items, 'mixer:hc/activated', s.tag))
  );

// lower-case acronyms in the firmware's names, optionally numbered (hc1, dhw2)
const ACRONYMS = /\b(dhw|hc|wwc|ahs|hs|hp|pv|cop|voc|mqtt|ems|sg)(\d*)\b/g;

// firmware entity names and enum texts are lower case, e.g. "pump status" / "off"
export const cap1 = (s: string): string => {
  if (!s) return s;
  const t = s.replace(ACRONYMS, (_, a: string, n: string) => a.toUpperCase() + n);
  return t.charAt(0).toUpperCase() + t.slice(1);
};

// a value in the lists: only plain words (enum texts like "off" or "eco+") are capitalised, so
// free text such as a switch program, a date or a URL is shown as it is
export const capValue = (s: string): string =>
  /^\p{Ll}[\p{L} +-]*$/u.test(s) ? cap1(s) : s;

// user-chosen names (custom entities, renamed entities) keep their spelling
export const capLabel = (i: SysItem): string =>
  i.devType === 'custom' || i.ent?.cn ? i.label : cap1(i.label);

export const TAG_PATTERN = /^(hc\d|wwc\d|dhw\d*|ahs\d|hs\d+|src\d+)$/;

const tagNorm = (tag: string): string =>
  tag.replace(/^(hc|wwc|dhw|ahs|hs|src)\d*$/, '$1');

const tagOfLabel = (name: string): string => {
  const first = name.split(' ')[0] ?? '';
  if (TAG_PATTERN.test(first)) return first;
  const hc = /^ОК(\d+)$/i.exec(first);
  if (hc) return `hc${hc[1]}`;
  const dhw = /^БГВ(\d*)$/i.exec(first);
  if (dhw) return `dhw${dhw[1]}`;
  return '';
};

export const menuOf = (devType: string, tag: string, section: SectionId): string => {
  if (section === 'service') return 'service';
  if (section === 'energy') return 'energy';
  const t = tagNorm(tag);
  if (/^hc\d$/.test(tag)) return tag;
  if (t === 'dhw') return 'dhw';
  if (t === 'ahs') return 'ahs';
  if (t === 'hs') return 'hs';
  if (t === 'src') return 'src';
  switch (devType) {
    case 'boiler':
    case 'thermostat':
    case 'mixer':
    case 'solar':
    case 'heatpump':
    case 'ventilation':
    case 'pool':
    case 'custom':
      return devType;
    case 'controller':
      return 'thermostat';
    default:
      return 'other';
  }
};

const entityKey = (e: DeviceEntity): string =>
  (e.t ? e.t + ' ' : '') + (e.cn ?? e.n ?? '');

export const buildItems = (
  device: Device,
  nodes: readonly DeviceValue[],
  entities: readonly DeviceEntity[] | null
): SysItem[] => {
  const devType = TYPE_NAME[device.t];
  if (!devType) return [];
  const byName = new Map<string, DeviceEntity>();
  entities?.forEach((e) => {
    if (e.n && !e.n.startsWith('!')) {
      byName.set(entityKey(e), e);
    }
  });

  return nodes.map((dv, idx) => {
    const name = dv.id.slice(2);
    const ent = byName.get(name);
    let entityId = ent?.id ?? dv.c ?? '';
    let tag = '';
    const slash = entityId.indexOf('/');
    if (slash > 0) {
      tag = entityId.slice(0, slash);
    } else if (!entityId && devType !== 'custom') {
      tag = tagOfLabel(name);
    } else if (ent?.t) {
      tag = ent.t;
    }
    if (!entityId) entityId = name;
    const short = slash > 0 ? entityId.slice(slash + 1) : entityId;
    const key = `${devType}:${tag ? tagNorm(tag) + '/' : ''}${short}`;
    const cat: CatalogEntry | undefined = CATALOG.get(key);
    const writable = !!dv.c;
    const section: SectionId = cat?.section ?? (writable ? 'other' : 'measure');
    // The firmware prefixes the (translated) tag, e.g. "HK1 selected room temperature"
    const firstWord = name.split(' ')[0] ?? '';
    const translatedTag =
      tag && devType !== 'custom' && tagOfLabel(name) === tag ? firstWord : '';
    const prefix = [ent?.t, tag, translatedTag].find(
      (p) => p && name.startsWith(p + ' ')
    );
    const label = prefix ? name.slice(prefix.length + 1) : name;
    const item: SysItem = {
      uid: `${device.id}:${dv.id}`,
      devId: device.id,
      devType,
      devName: device.n,
      prod: device.p,
      typeName: device.tn,
      brand: device.b,
      key,
      tag,
      label,
      dv,
      section,
      // what the user added themselves is important to them, so it is always in Essential
      level: cat ? cat.level : writable && devType !== 'custom' ? 2 : 1,
      order: cat ? cat.order : 100000 + idx,
      known: !!cat,
      menu: menuOf(devType, tag, section)
    };
    if (cat?.range) item.range = cat.range;
    if (ent) item.ent = ent;
    return item;
  });
};

export interface MenuDef {
  id: string;
  group: 'heating' | 'plant' | 'overview';
}

const GROUP_ORDER: Record<string, number> = { heating: 0, plant: 1, overview: 2 };
const PLANT_ORDER = [
  'boiler',
  'heatpump',
  'ahs',
  'hs',
  'src',
  'solar',
  'mixer',
  'ventilation',
  'pool',
  'other'
];

const OVERVIEW_ORDER = ['thermostat', 'service', 'energy', 'custom'];

export const buildMenus = (items: readonly SysItem[]): MenuDef[] => {
  const ids = [...new Set(items.map((i) => i.menu))];
  const defs: MenuDef[] = ids.map((id) => ({
    id,
    group:
      /^hc\d$/.test(id) || id === 'dhw'
        ? 'heating'
        : id === 'service' ||
            id === 'energy' ||
            id === 'thermostat' ||
            id === 'custom'
          ? 'overview'
          : 'plant'
  }));
  const rank = (d: MenuDef): number =>
    d.group === 'plant'
      ? PLANT_ORDER.indexOf(d.id)
      : d.group === 'overview'
        ? OVERVIEW_ORDER.indexOf(d.id)
        : d.id === 'dhw'
          ? 99 // hot water follows the heating circuits
          : Number(d.id.slice(2));
  return defs.sort(
    (a, b) =>
      (GROUP_ORDER[a.group] ?? 9) - (GROUP_ORDER[b.group] ?? 9) ||
      rank(a) - rank(b) ||
      a.id.localeCompare(b.id)
  );
};

export interface ItemGroup {
  title: string; // device name, empty when there is only one device
  section: SectionId;
  items: SysItem[];
}

export const groupItems = (
  list: readonly SysItem[],
  level: 1 | 2
): { groups: ItemGroup[]; hidden: number } => {
  const visible = list.filter((i) => level === 2 || i.level === 1);
  const hidden = list.length - visible.length;
  const devices = new Set(visible.map((i) => i.devId));
  const map = new Map<string, ItemGroup>();
  [...visible]
    .sort((a, b) => a.order - b.order)
    .forEach((i) => {
      const k = `${i.devId}|${i.section}`;
      let g = map.get(k);
      if (!g) {
        g = {
          title: devices.size > 1 ? i.devName : '',
          section: i.section,
          items: []
        };
        map.set(k, g);
      }
      g.items.push(i);
    });
  return { groups: [...map.values()], hidden };
};

export const findItem = (
  items: readonly SysItem[],
  key: string,
  tag?: string
): SysItem | undefined =>
  items.find((i) => i.key === key && (tag === undefined || i.tag === tag));

/** On heat pumps with a TW1 sensor dhw/curtemp can be an estimate that misses a draw, TW1 is measured (#3667). */
export const dhwTempItem = (items: readonly SysItem[]): SysItem | undefined => {
  const tw1 = findItem(items, 'boiler:hptw1');
  return typeof tw1?.dv.v === 'number' ? tw1 : findItem(items, 'boiler:dhw/curtemp');
};

/**
 * The upper sensor of a tank that has TW1 at the bottom. The device doesn't tell if its curtemp is a sensor or
 * an estimate, so it is only drawn in the tank when it's marked as a favorite (#3672).
 */
export const dhwUpperItem = (items: readonly SysItem[]): SysItem | undefined => {
  const cur = findItem(items, 'boiler:dhw/curtemp');
  return cur &&
    typeof cur.dv.v === 'number' &&
    isFavorite(cur) &&
    dhwTempItem(items) !== cur
    ? cur
    : undefined;
};

/** dhw, dhw1, dhw2, ... are the hot water circuits, "dhw" is the first one, dhw3 and up are fresh water stations. */
export const dhwNo = (tag: string): number => Number(tag.slice(3)) || 1;

/**
 * The first fresh water station: it makes the hot water, the boiler's dhw is then the buffer tank it draws from.
 * With a second tank (dhw2) that one is the buffer and dhw is still hot water.
 */
export const freshWater = (
  items: readonly SysItem[]
): { temp: SysItem; set: SysItem | undefined } | undefined => {
  if (items.some((i) => i.tag === 'dhw2')) return undefined;
  const temp = items
    .filter((i) => i.key === 'water:dhw/temp' && dhwNo(i.tag) >= 3)
    .sort((a, b) => dhwNo(a.tag) - dhwNo(b.tag))[0];
  if (!temp) return undefined;
  // settemp is the temperature in use: the comfort (seltemp) or eco (redtemp) setting, the card edits that one (#3674)
  const inUse = findItem(items, 'water:dhw/settemp', temp.tag);
  const comfort = findItem(items, 'water:dhw/seltemp', temp.tag);
  const eco = findItem(items, 'water:dhw/redtemp', temp.tag);
  const modeType = findItem(items, 'thermostat:dhw/modetype')?.dv.n; // 0 off, 1 eco, 2 comfort, 3 eco+
  if (modeType === 1 && eco) return { temp, set: eco };
  if (modeType === 0 || modeType === 2 || !inUse) return { temp, set: comfort };
  // neither, e.g. while disinfecting: show it, there is nothing to edit
  return { temp, set: [comfort, eco].find((i) => i?.dv.v === inUse.dv.v) ?? inUse };
};

/** A boiler without a circulation pump still reports its settings, they do nothing when a station has the pump (#3680). */
export const withoutUnusedCirc = (items: SysItem[]): SysItem[] => {
  const pump = findItem(items, 'boiler:dhw/circpump');
  const atStation = items.some(
    (i) => i.key === 'water:dhw/circmode' && dhwNo(i.tag) >= 3
  );
  return pump && !isOn(pump) && atStation
    ? items.filter(
        (i) => i.key !== 'boiler:dhw/circ' && i.key !== 'boiler:dhw/circmode'
      )
    : items;
};

/** The set temperatures of a buffer tank follow the fresh water station, they are only in "All Values" (#3680). */
export const withoutTankTemps = (items: SysItem[]): SysItem[] =>
  freshWater(items)
    ? items.map((i) =>
        i.key === 'boiler:dhw/seltemp' ||
        i.key === 'boiler:dhw/seltemplow' ||
        i.key === 'boiler:dhw/disinfectiontemp'
          ? { ...i, level: 2 }
          : i
      )
    : items;

/** Hybrids (HM200) report the compressor speed in hpcompspder1 and leave hpcompspd at 0. */
export const compSpdItem = (items: readonly SysItem[]): SysItem | undefined => {
  const er1 = findItem(items, 'heatpump:hpcompspder1');
  const v = er1?.dv.v;
  return typeof v === 'number' && v > 0
    ? er1
    : (findItem(items, 'boiler:hpcompspd') ?? findItem(items, 'heatpump:hpcompspd'));
};

// the favorite flag is the same as on the Devices page and the Dashboard (kept on the device)
export const isFavorite = (i: SysItem): boolean =>
  (parseInt(i.dv.id.slice(0, 2), 16) & DeviceEntityMask.DV_FAVORITE) !== 0;

// numeric range and step; the firmware (m, x, s) wins over the catalog
export const rangeOf = (
  i: SysItem
): { min: number; max: number; step: number } | null => {
  const { m, x, s } = i.dv;
  if (typeof m === 'number' && typeof x === 'number' && x > m) {
    const step = Number(s);
    return { min: m, max: x, step: step > 0 ? step : 1 };
  }
  return i.range ?? null;
};
