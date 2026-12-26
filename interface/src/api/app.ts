import { alovaInstance } from 'api/endpoints';

import type {
  APIcall,
  Action,
  Activity,
  AlertItem,
  Alerts,
  CommandItem,
  Commands,
  CoreData,
  DeviceData,
  DeviceEntity,
  Entities,
  EntityItem,
  ModuleItem,
  Modules,
  PricePreview,
  PriceSettings,
  PriceStatusPayload,
  ProfileItem,
  Profiles,
  Scenarios,
  Schedule,
  ScheduleItem,
  SensorData,
  Settings,
  WriteAnalogSensor,
  WriteTemperatureSensor
} from '../app/main/types';

const MSGPACK_CONFIG = { responseType: 'arraybuffer' as const };

// Devices
export const readCoreData = () => alovaInstance.Get<CoreData>('/rest/coreData');
export const readDeviceData = (id: number) =>
  alovaInstance.Get<DeviceData>('/rest/deviceData', {
    params: { id },
    ...MSGPACK_CONFIG
  });
export const writeDeviceValue = (data: { id: number; c: string; v: unknown }) =>
  alovaInstance.Post('/rest/writeDeviceValue', data);

// Application Settings
export const readSettings = () => alovaInstance.Get<Settings>('/rest/settings');
export const writeSettings = (data: Settings) =>
  alovaInstance.Post('/rest/settings', data);
export const getBoardProfile = (boardProfile: string) =>
  alovaInstance.Get('/rest/boardProfile', {
    params: { boardProfile }
  });

// Sensors
export const readSensorData = () =>
  alovaInstance.Get<SensorData>('/rest/sensorData');
export const writeTemperatureSensor = (ts: WriteTemperatureSensor) =>
  alovaInstance.Post('/rest/writeTemperatureSensor', ts);
export const writeAnalogSensor = (as: WriteAnalogSensor) =>
  alovaInstance.Post('/rest/writeAnalogSensor', as);

// Activity
export const readActivity = () => alovaInstance.Get<Activity>('/rest/activity');

// API
export const API = (apiCall: APIcall) => alovaInstance.Post('/api', apiCall);

// Generic action
export const callAction = (action: Action) =>
  alovaInstance.Post('/rest/action', action);

// SettingsCustomization
export const readDeviceEntities = (id: number) =>
  alovaInstance.Get<DeviceEntity[]>('/rest/deviceEntities', {
    params: { id },
    ...MSGPACK_CONFIG
  });
export const resetCustomizations = () =>
  alovaInstance.Post('/rest/resetCustomizations');
export const writeCustomizationEntities = (data: {
  id: number;
  entity_ids: string[];
}) => alovaInstance.Post('/rest/customizationEntities', data);
export const writeDeviceName = (data: { id: number; name: string }) =>
  alovaInstance.Post('/rest/writeDeviceName', data);

// SettingsScheduler
export const readSchedule = () =>
  alovaInstance.Get<ScheduleItem[]>('/rest/schedule', {
    transform(data) {
      return [...(data as Schedule).schedule];
    }
  });
export const writeSchedule = (data: Schedule) =>
  alovaInstance.Post('/rest/schedule', data);

// Commands
export const readCommands = () =>
  alovaInstance.Get<CommandItem[]>('/rest/commands', {
    transform(data) {
      const commands = (data as Commands).commands;
      // commands saved before the guest flag existed
      return commands.map((ci) => ({ ...ci, guest: ci.guest ?? true }));
    }
  });
export const writeCommands = (data: Commands) =>
  alovaInstance.Post('/rest/commands', data);

// Profiles
export const readProfiles = () =>
  alovaInstance.Get<ProfileItem[]>('/rest/profiles', {
    transform(data) {
      return [...(data as Profiles).profiles];
    }
  });
export const writeProfiles = (data: Profiles) =>
  alovaInstance.Post('/rest/profiles', data);

// Alerts
export const readAlerts = () => alovaInstance.Get<Alerts>('/rest/alerts');
export const readAlertItems = () =>
  alovaInstance.Get<AlertItem[]>('/rest/alerts', {
    transform(data) {
      return [...(data as Alerts).alerts];
    }
  });
export const writeAlerts = (data: Alerts) =>
  alovaInstance.Post('/rest/alerts', data);
export const testAlert = (data: { name?: string; channel?: string }) =>
  alovaInstance.Post('/rest/alerts/test', data);

// Spot Price / scenarios
export const readPriceSettings = () =>
  alovaInstance.Get<PriceSettings>('/rest/priceSettings');
export const writePriceSettings = (data: PriceSettings) =>
  alovaInstance.Post('/rest/priceSettings', data);
export const readScenarios = () => alovaInstance.Get<Scenarios>('/rest/scenarios');
export const writeScenarios = (data: Scenarios) =>
  alovaInstance.Post('/rest/scenarios', data);
export const readPrice = () => alovaInstance.Get<PriceStatusPayload>('/rest/price');
export const fetchPrice = () => alovaInstance.Post('/rest/price/fetch');
export const previewScenarios = () =>
  alovaInstance.Post<PricePreview>('/rest/scenarios/preview');
export const runScenarios = (data: { force?: boolean } = {}) =>
  alovaInstance.Post('/rest/scenarios/run', data);

// Modules
export const readModules = () =>
  alovaInstance.Get<ModuleItem[]>('/rest/modules', {
    transform(data) {
      return [...(data as Modules).modules];
    }
  });
export const writeModules = (data: {
  modules: { key: string; enabled: boolean; license: string }[];
}) => alovaInstance.Post('/rest/modules', data);

// CustomEntities
export const readCustomEntities = () =>
  alovaInstance.Get<EntityItem[]>('/rest/customEntities', {
    transform(data) {
      return [...(data as Entities).entities];
    }
  });
export const writeCustomEntities = (data: Entities) =>
  alovaInstance.Post('/rest/customEntities', data);

// What the user moved between Essential and All Values in the Dashboard menu: the key of a value -> its level
export type ViewLevels = Record<string, 1 | 2>;
export const readViewLevels = () =>
  alovaInstance.Get<ViewLevels>('/rest/viewLevels');
export const writeViewLevels = (data: ViewLevels) =>
  alovaInstance.Post('/rest/viewLevels', data);

// Fault code packs stored on the gateway
export interface FaultPackInfo {
  brand: string;
  lang: string;
  version?: string;
  entries?: number;
  size: number;
}
export interface FaultPacksData {
  packs: FaultPackInfo[];
  fs_free: number; // bytes
  max_size: number; // bytes, largest pack (compressed)
}
const FAULTPACK_UPLOAD_TIMEOUT = 60000;
export const readFaultPacks = () =>
  alovaInstance.Get<FaultPacksData>('/rest/faultPacks');
export const readFaultPack = (brand: string, lang: string) =>
  alovaInstance.Get<unknown>('/rest/faultPack', { params: { brand, lang } });
export const uploadFaultPack = (
  file: Blob,
  brand: string,
  lang: string,
  version: string,
  entries: number
) => {
  const formData = new FormData();
  formData.append('file', file, `${brand}.${lang}.json.gz`);
  return alovaInstance.Post('/rest/uploadFaultPack', formData, {
    timeout: FAULTPACK_UPLOAD_TIMEOUT,
    params: { brand, lang, version, entries }
  });
};
export const deleteFaultPack = (data: { brand: string; lang: string }) =>
  alovaInstance.Post('/rest/deleteFaultPack', data);

// Local energy history (midnight snapshots on the gateway)
export type EnergyHistoryPeriod = 'day' | 'month' | 'year';
export interface EnergyHistoryPoint {
  i?: number;
  /** 'today' (day view) or 'month' (running month): open bar up to the live counters */
  t?: string;
  /** YYYYMMDD of the completed day (or today) */
  d?: number;
  /** YYYYMMDD of the previous sample (baseline for Today) - for gap detection */
  p?: number;
  /** true when the bar spans more than one calendar day */
  g?: boolean;
  /** month bar that starts mid-month, where the history begins */
  s?: boolean;
  /** YYYYMMDD the starts and run time of a month bar count from, when they were added after p */
  c?: number;
  /** day hidden by an admin (values are 0) */
  x?: boolean;
  v: (number | null)[];
  cop?: number;
}
export interface EnergyHistory {
  counters: string[];
  /** counter ids with data in the latest sample */
  present?: string[];
  period: string;
  unit: string;
  days?: number;
  months?: number;
  points: EnergyHistoryPoint[];
}
/** Month bars in the Energy and Starts cards: 15 still leave room for the labels and values. */
export const HISTORY_MONTHS = 15;
export const readEnergyHistory = (period: EnergyHistoryPeriod = 'day', n?: number) =>
  alovaInstance.Get<EnergyHistory>('/rest/energyHistory', {
    params: n !== undefined ? { period, n } : { period }
  });
/** The stored days that say something about the house: heat for heating and outdoor mean of each. */
export interface HeatDays {
  /** counters the heat comes from, empty or missing without one or on boards without outdoor history */
  sources?: string[];
  heat: number[]; // kWh
  t_mean: number[]; // °C
}
export const readHeatDays = () =>
  alovaInstance.Get<HeatDays>('/rest/energyHistory', { params: { period: 'heat' } });
export interface TempHistory {
  off?: boolean; // not recorded on this board
  hours?: number; // the range asked for
  step: number; // seconds between values
  end: number; // epoch seconds of the newest value
  series: {
    name: string; // short name of the value, e.g. currtemp
    dev: string; // device type, e.g. thermostat
    tag?: string; // hc1, dhw1
    v: (number | null)[]; // 0.1 °C
  }[];
}
export const readTempHistory = (hours: number) =>
  alovaInstance.Get<TempHistory>('/rest/tempHistory', { params: { hours } });
/** Hide a day from the history, or show it again (admin) */
export const toggleEnergyDay = (ymd: number) =>
  API({ device: 'system', cmd: 'history', id: 0, data: `exclude ${ymd}` });
/** Delete all energy history (admin) */
export const resetEnergyHistory = () =>
  API({ device: 'system', cmd: 'history', id: 0, data: 'reset' });

/** RC300/UI800 switch program - all 7 days from switchraw_ (read-only, no MQTT side-effect) */
export interface SwitchProgramPoint {
  time: string;
  minutes: number;
  mode: string;
  /** Raw RC300 slot 0–5 (gaps possible when a mid-slot is unused) */
  no?: number;
}
export interface SwitchProgramDay {
  day: string;
  points: SwitchProgramPoint[];
  empty: boolean;
}
export interface SwitchProgram {
  hc: number;
  tag?: string;
  /** true when the thermostat is an RC300-family model (firmware isRC300()) */
  rc300?: boolean;
  absolute?: boolean;
  /** RC100 (CR50): fixed heating/setback pattern, only the times can be changed */
  times_only?: boolean;
  /** 1 = A, 2 = B: the program in `days` */
  program?: number;
  /** the program the thermostat follows */
  active?: number;
  /** 1 = the thermostat has no other program (answered empty) */
  programs?: number;
  /** days that have arrived from the thermostat (0-7) */
  loaded?: number;
  complete?: boolean;
  /** hot water and circulation: an own program is in use, so this one applies */
  own?: boolean;
  days: SwitchProgramDay[];
}
export const readSwitchProgram = (
  hc?: number,
  opts: { program?: number; target?: 'dhw' | 'circ' } = {}
) => {
  const params: Record<string, string | number> = {};
  if (hc !== undefined) params.hc = hc;
  if (opts.program !== undefined) params.program = opts.program;
  if (opts.target) params.target = opts.target;
  return alovaInstance.Get<SwitchProgram>('/rest/switchProgram', { params });
};
