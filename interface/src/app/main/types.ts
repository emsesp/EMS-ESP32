export interface Settings {
  system_name: string;
  locale: string;
  tx_mode: number;
  ems_bus_id: number;
  syslog_enabled: boolean;
  syslog_level: number;
  syslog_mark_interval: number;
  syslog_host: string;
  syslog_port: number;
  boiler_heatingoff: boolean;
  remote_timeout_en: boolean;
  remote_timeout: number;
  shower_timer: boolean;
  shower_alert: boolean;
  shower_alert_coldshot: number;
  shower_alert_trigger: number;
  shower_min_duration: number;
  rx_gpio: number;
  tx_gpio: number;
  telnet_enabled: boolean;
  dallas_gpio: number;
  dallas_parasite: boolean;
  led_gpio: number;
  led_type: number;
  hide_led: boolean;
  low_clock: boolean;
  readonly_mode: boolean;
  write_protection: boolean;
  write_limit: number;
  write_limit_refuse: boolean;
  analog_enabled: boolean;
  pbutton_gpio: number;
  trace_raw: boolean;
  board_profile: string;
  bool_format: number;
  bool_dashboard: number;
  enum_format: number;
  fahrenheit: boolean;
  phy_type: number;
  eth_power: number;
  eth_phy_addr: number;
  eth_clock_mode: number;
  platform: string;
  modbus_enabled: boolean;
  modbus_port: number;
  modbus_max_clients: number;
  modbus_timeout: number;
  email_enabled: boolean;
  email_security: number;
  email_server: string;
  email_port: number;
  email_login: string;
  email_pass: string;
  email_sender: string;
  email_recp: string;
  email_subject: string;
  developer_mode: boolean;
  disable_reset: boolean;
  auto_fw_check: boolean;
}

export enum busConnectionStatus {
  BUS_STATUS_CONNECTED = 0,
  BUS_STATUS_TX_ERRORS = 1,
  BUS_STATUS_OFFLINE = 2
}

export interface Stat {
  id: number; // id
  s: number; // success
  f: number; // fail
  q: number; // quality
}

export interface Activity {
  readonly stats: readonly Stat[];
}

export interface Device {
  id: number; // id index
  tn: string; // device type translated name
  t: number; // device type id
  b: string; // brand
  n: string; // name
  d: number; // deviceid
  p: number; // productid
  v: string; // version
  e: number; // total number of entities
  url?: string; // lowercase type name used in API URL
}

// Most devices other than the boiler don't report a brand, so show the boiler's for them.
// `b` stays the device's own brand: fault code packs and Customizations depend on that.
// Custom Entities isn't a real device and its `b` is a placeholder ("n/a"), so it shows none.
export const shownBrand = (d: Device, devices: readonly Device[]): string =>
  d.t === DeviceType.CUSTOM
    ? ''
    : d.b.trim() ||
      (d.t === DeviceType.BOILER
        ? ''
        : (devices.find((x) => x.t === DeviceType.BOILER && x.b.trim())?.b.trim() ??
          ''));

export interface TemperatureSensor {
  id: string; // id string
  n: string; // name/alias
  t?: number; // temp, optional
  o: number; // offset
  u: number; // uom
  s: boolean; // system sensor flag
}

export interface AnalogSensor {
  id: number;
  g: number; // GPIO
  n: string; // name
  v: number; // value
  u: number; // uom
  o: number; // offset
  f: number; // factor
  t: number; // type
  d: boolean; // deleted flag
  s: boolean; // system sensor flag
}

export interface WriteTemperatureSensor {
  id: string;
  name: string;
  offset: number;
  is_system: boolean;
}

export interface SensorData {
  ts: TemperatureSensor[];
  as: AnalogSensor[];
  analog_enabled: boolean;
  available_gpios: number[];
  exclude_types: number[];
  platform: string;
}

export interface CoreData {
  readonly connected: boolean;
  readonly devices: readonly Device[];
}

export interface DashboardItem {
  id: number; // unique index
  t?: number; // type from DeviceType
  n?: string; // name, optional
  dv?: DeviceValue; // device value, optional
  nodes?: DashboardItem[]; // children nodes, optional
  parentNode: DashboardItem; // to stop lint errors
}

export interface DashboardData {
  readonly connected: boolean; // true if connected to EMS bus
  readonly nodes: readonly DashboardItem[];
}

export interface DeviceValue {
  id: string; // index, contains mask+name
  v?: unknown; // value, Number, String or Boolean - can be undefined
  u?: number; // uom, optional
  c?: string; // command, optional
  l?: string[]; // list, optional
  n?: number; // raw enum index, optional (v is the translated text)
  h?: string; // help text, optional
  s?: number | string; // steps for up/down, optional; the firmware sends a number
  m?: number; // min, optional
  x?: number; // max, optional
  [key: string]: unknown;
}

export interface DeviceData {
  readonly nodes: readonly DeviceValue[];
}

export interface DeviceEntity {
  id: string; // shortname
  v?: unknown; // value, in any format, optional
  n?: string; // fullname, optional
  cn?: string; // custom fullname, optional
  t?: string; // tag for name
  m: DeviceEntityMask; // mask
  w: boolean; // writeable
  mi?: number | null; // min value; null means cleared and the original returns after restart
  ma?: number | null; // max value; null means cleared and the original returns after restart
  cl?: number; // which of mi/ma is a custom limit: 1 = min, 2 = max
  c?: boolean; // true when a customization is saved (mask, name, or min/max)
}

export enum DeviceValueUOM {
  NONE = 0,
  DEGREES,
  DEGREES_R,
  PERCENT,
  LMIN,
  KWH,
  WH,
  HOURS,
  MINUTES,
  UA,
  BAR,
  KW,
  W,
  KB,
  SECONDS,
  DBM,
  FAHRENHEIT,
  MV,
  SQM,
  M3,
  L,
  KMIN,
  K,
  VOLTS,
  MBAR,
  LH,
  CTKWH,
  HERTZ
}

export type DeviceValueKind =
  'value' | 'scheduler' | 'command' | 'deviceCommand' | 'deviceEntity';

export function getDeviceValueKind(item: DeviceValue): DeviceValueKind {
  if (!item.c) return 'value';
  if (item.v !== undefined && item.l !== undefined && item.u === undefined)
    return 'scheduler';
  if (item.v === undefined && item.l === undefined) return 'command';
  if (item.u === DeviceValueUOM.NONE) return 'deviceCommand';
  return 'deviceEntity';
}

export const DeviceValueUOM_s = [
  '',
  '°C',
  '°C Rel',
  '%',
  'l/min',
  'kWh',
  'Wh',
  'hours',
  'minutes',
  'µA',
  'bar',
  'kW',
  'W',
  'KB',
  'seconds',
  'dBm',
  '°F',
  'mV',
  'm²',
  'm³',
  'l',
  'K*min',
  'K',
  'V',
  'mbar',
  'l/h',
  'ct/kWh',
  'Hz'
] as const;

export enum AnalogType {
  REMOVED = -1,
  DIGITAL_IN = 1,
  COUNTER = 2,
  ADC = 3,
  TIMER = 4,
  RATE = 5,
  DIGITAL_OUT = 6,
  PWM_0 = 7,
  PWM_1 = 8,
  PWM_2 = 9,
  NTC = 10,
  RGB = 11,
  PULSE = 12,
  FREQ_0 = 13,
  FREQ_1 = 14,
  FREQ_2 = 15,
  CNT_0 = 16,
  CNT_1 = 17,
  CNT_2 = 18
}

export const AnalogTypeNames = [
  'Digital In', // 1
  'Counter', // 2
  'ADC In', // 3
  'Timer', // 4
  'Rate', // 5
  'Digital Out', // 6
  'PWM 0', // 7
  'PWM 1', // 8
  'PWM 2', // 9
  'NTC Temp', // 10
  'RGB Led', // 11
  'Pulse', // 12
  'Freq 0', // 13
  'Freq 1', // 14
  'Freq 2', // 15
  'Counter 0', // 16
  'Counter 1', // 17
  'Counter 2' // 18
] as const;

export const BOARD_PROFILES = {
  S32: 'BBQKees Gateway S32',
  S32S3: 'BBQKees Gateway S3',
  E32: 'BBQKees Gateway E32',
  E32V2: 'BBQKees Gateway E32 V2',
  E32V2_2: 'BBQKees Gateway E32 V2.2',
  NODEMCU: 'NodeMCU 32S',
  'MH-ET': 'MH-ET Live D1 Mini',
  LOLIN: 'Lolin D32',
  OLIMEX: 'Olimex ESP32-EVB',
  OLIMEXPOE: 'Olimex ESP32-POE',
  OLIMEXPOEW: 'Olimex ESP32-POE-ISO WROVER (PSRAM)',
  C3MINI: 'Wemos C3 Mini',
  S2MINI: 'Wemos S2 Mini',
  S3MINI: 'Liligo S3'
} as const;

export type BoardProfileKey = keyof typeof BOARD_PROFILES;

export const boardProfileName = (code?: string) =>
  (code && BOARD_PROFILES[code as BoardProfileKey]) || code || '';

export interface BoardProfile {
  board_profile: string;
  led_gpio: number;
  led_type: number;
  dallas_gpio: number;
  rx_gpio: number;
  tx_gpio: number;
  pbutton_gpio: number;
  phy_type: number;
  eth_power: number;
  eth_phy_addr: number;
  eth_clock_mode: number;
}

export interface APIcall {
  device: string;
  cmd: string;
  id: number;
  data?: string; // optional
}

export interface Action {
  action: string;
  param?: string; // optional
  secrets?: boolean; // export: include passwords and keys
  custom?: boolean; // uploadURL: install even if it isn't an official build
}

export interface WriteAnalogSensor {
  id: number;
  gpio: number;
  name: string;
  factor: number;
  offset: number;
  uom: number;
  type: number;
  deleted: boolean;
  is_system: boolean;
}

export enum DeviceEntityMask {
  DV_DEFAULT = 0,
  DV_WEB_EXCLUDE = 1,
  DV_API_MQTT_EXCLUDE = 2,
  DV_READONLY = 4,
  DV_FAVORITE = 8,
  DV_DELETED = 128
}

export type ScheduleTarget = 'command' | 'profile';

export interface ScheduleItem {
  id: number; // unique index for table
  active: boolean;
  deleted?: boolean;
  flags: number;
  time: string; // also used for Condition and On Change
  months?: number; // weekly only: bit 0 = January .. bit 11 = December, 0 or missing = every month
  mday?: number; // weekly only: day of the month 1-31, 0 or missing = every day
  cmd_name: string; // references a named Command or Profile
  target?: ScheduleTarget; // omitted / 'command' = Command; 'profile' = Profile
  name: string;
}

export interface Schedule {
  readonly schedule: readonly ScheduleItem[];
}

export interface CommandItem {
  id: number;
  cmd: string;
  value: string;
  name: string;
  guest: boolean; // logged-in non-admin users may run it
  deleted?: boolean;
}

export interface Commands {
  readonly commands: readonly CommandItem[];
}

export interface ProfileStep {
  cmd: string;
  value: string;
}

export interface ProfileItem {
  id: number;
  name: string;
  guest: boolean;
  steps: ProfileStep[];
  deleted?: boolean;
}

export interface Profiles {
  readonly profiles: readonly ProfileItem[];
}

export type AlertOp = '<' | '<=' | '>' | '>=' | '==' | '!=';
export type AlertNotifyOn = 'both' | 'triggered' | 'restored';

export interface AlertChannels {
  email: boolean;
  mqtt_message: boolean;
  webhook: boolean;
}

export interface AlertItem {
  id: number;
  name: string;
  active: boolean;
  entity: string;
  op: AlertOp;
  threshold: string;
  hysteresis: string;
  cooldown_min: number;
  notify_on: AlertNotifyOn;
  channels: AlertChannels;
  message_trig: string;
  message_rest: string;
  // runtime (from GET, not edited)
  state?: string;
  last_value?: string;
  last_notify?: number;
  deleted?: boolean;
}

export type WebhookType = 'generic' | 'ntfy' | 'pushover' | 'telegram';

export interface Alerts {
  readonly alerts: readonly AlertItem[];
  webhook_url: string;
  webhook_enabled: boolean;
  webhook_type?: WebhookType;
  webhook_token?: string;
  webhook_user?: string;
}

export type PriceStatus = 'ok' | 'stale' | 'error' | 'disabled';

export interface PriceSettings {
  enabled: boolean;
  region: string;
  vat_percent: number;
  markup: number;
  provider: string;
  shadow: boolean;
  currency: string;
}

export interface PriceStatusPayload {
  enabled: boolean;
  status: PriceStatus;
  region: string;
  currency: string;
  provider: string;
  shadow: boolean;
  date: string;
  unit: string;
  fetched_at: number;
  last_scenario: string;
  last_profile: string;
  current?: number | string | null;
  average?: number | string | null;
  min?: number | string | null;
  max?: number | string | null;
  rank?: number | null;
  next?: number | string | null;
  hours?: (number | string)[];
  fetching?: boolean; // a price fetch is running or about to start
}

export type ScenarioDays = 'always' | 'weekdays' | 'weekend';
export type ScenarioOnMatch = 'stop' | 'continue';

export interface ScenarioCondition {
  entity: string;
  op: string;
  value: string;
}

export interface ScenarioItem {
  id: number;
  name: string;
  active: boolean;
  priority: number;
  on_match: ScenarioOnMatch;
  days: ScenarioDays;
  hours: number[];
  price_under: string | null;
  price_over: string | null;
  pct_over_avg: string | null;
  pct_under_avg: string | null;
  among_lowest_n: string | null;
  among_highest_n: string | null;
  conditions: ScenarioCondition[];
  profile: string;
}

export interface Scenarios {
  readonly scenarios: readonly ScenarioItem[];
}

export interface PricePreviewHour {
  hour: number;
  price: number | string;
  scenario: string | null;
  profile: string | null;
}

export interface PricePreview {
  date: string;
  hours: PricePreviewHour[];
}

export interface ModuleItem {
  id: number; // unique index
  key: string;
  name: string;
  author: string;
  version: string;
  status: number;
  message: string;
  enabled: boolean;
  license: string;
}

export interface Modules {
  readonly modules: readonly ModuleItem[];
}

export enum ScheduleFlag {
  SCHEDULE_SUN = 1,
  SCHEDULE_MON = 2,
  SCHEDULE_TUE = 4,
  SCHEDULE_WED = 8,
  SCHEDULE_THU = 16,
  SCHEDULE_FRI = 32,
  SCHEDULE_SAT = 64,
  // types...
  SCHEDULE_DAY = 0, // no bits set
  SCHEDULE_TIMER = 128, // bit 8
  SCHEDULE_ONCHANGE = 129, // bit 1
  SCHEDULE_CONDITION = 130 // bit 2
}

export interface EntityItem {
  id: number; // unique number
  ram: number;
  name: string;
  device_id: number | string;
  type_id: number | string;
  offset: number;
  factor: number | string;
  uom: number;
  value_type: number;
  value?: unknown;
  writeable: boolean;
  hide: boolean;
  deleted?: boolean;
}

export interface Entities {
  readonly entities: readonly EntityItem[];
}

// matches emsdevice.h DeviceType
export const enum DeviceType {
  SYSTEM = 0,
  TEMPERATURESENSOR = 1,
  ANALOGSENSOR = 2,
  SCHEDULER = 3,
  CUSTOM = 4,
  COMMAND = 5,
  BOILER,
  THERMOSTAT,
  MIXER,
  SOLAR,
  HEATPUMP,
  GATEWAY,
  SWITCH,
  CONTROLLER,
  CONNECT,
  ALERT,
  EXTENSION,
  GENERIC,
  HEATSOURCE,
  VENTILATION,
  WATER,
  POOL,
  PROFILE,
  UNKNOWN
}

// matches emsdevicevalue.h
export const enum DeviceValueType {
  BOOL,
  INT8,
  UINT8,
  INT16,
  UINT16,
  UINT24,
  TIME, // same as UINT24
  UINT32,
  ENUM,
  STRING, // RAW
  CMD
}

export const DeviceValueTypeNames = [
  'BOOL',
  'INT8',
  'UINT8',
  'INT16',
  'UINT16',
  'UINT24',
  'TIME',
  'UINT32',
  'ENUM',
  'RAW',
  'CMD'
] as const;
