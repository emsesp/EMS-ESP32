import { AutoRouter, status } from 'itty-router';

// true when hosted as the public demo (demo.emsesp.org, a Cloudflare Worker), false when run locally with bun.
// The demo is open to anyone without a login, and every visitor served by the same Worker shares the state
// below, so it ignores changes, doesn't log request bodies and turns off the test-only pages
const DEMO = typeof (globalThis as any).Bun === 'undefined';
const DEMO_MAX_UPLOAD_BYTES = 4 * 1024 * 1024;

if (DEMO) {
  console.log = () => {};
}

// Minimal MessagePack encoder, the counterpart of interface/src/api/unpack.ts. Writes the same bytes as
// @msgpack/msgpack's defaults: the smallest integer type, float64 for other numbers and nil for undefined
const textEncoder = new TextEncoder();
const encoder = {
  encode(value: unknown): Uint8Array {
    let buf = new Uint8Array(4096);
    let view = new DataView(buf.buffer);
    let pos = 0;

    const ensure = (size: number) => {
      if (pos + size <= buf.length) return;
      const bigger = new Uint8Array(Math.max(buf.length * 2, pos + size));
      bigger.set(buf);
      buf = bigger;
      view = new DataView(buf.buffer);
    };
    const byte = (b: number) => {
      ensure(1);
      buf[pos++] = b;
    };
    const typed = (type: number, size: number, write: (at: number) => void) => {
      ensure(1 + size);
      buf[pos++] = type;
      write(pos);
      pos += size;
    };
    const bytes = (data: Uint8Array) => {
      ensure(data.length);
      buf.set(data, pos);
      pos += data.length;
    };
    // the header of a str, bin, array or map: fix is the fixed-size type, or -1 if there isn't one
    const header = (
      len: number,
      fix: number,
      fixMax: number,
      t8: number,
      t16: number,
      t32: number
    ) => {
      if (fix >= 0 && len <= fixMax) byte(fix | len);
      else if (t8 >= 0 && len <= 0xff) typed(t8, 1, (at) => view.setUint8(at, len));
      else if (len <= 0xffff) typed(t16, 2, (at) => view.setUint16(at, len));
      else typed(t32, 4, (at) => view.setUint32(at, len));
    };

    const write = (v: unknown) => {
      if (v === null || v === undefined) {
        byte(0xc0);
      } else if (typeof v === 'boolean') {
        byte(v ? 0xc3 : 0xc2);
      } else if (typeof v === 'number') {
        if (!Number.isSafeInteger(v)) {
          typed(0xcb, 8, (at) => view.setFloat64(at, v));
        } else if (v >= 0) {
          if (v < 0x80) byte(v);
          else if (v <= 0xff) typed(0xcc, 1, (at) => view.setUint8(at, v));
          else if (v <= 0xffff) typed(0xcd, 2, (at) => view.setUint16(at, v));
          else if (v <= 0xffffffff) typed(0xce, 4, (at) => view.setUint32(at, v));
          else typed(0xcf, 8, (at) => view.setBigUint64(at, BigInt(v)));
        } else {
          if (v >= -0x20) byte(v & 0xff);
          else if (v >= -0x80) typed(0xd0, 1, (at) => view.setInt8(at, v));
          else if (v >= -0x8000) typed(0xd1, 2, (at) => view.setInt16(at, v));
          else if (v >= -0x80000000) typed(0xd2, 4, (at) => view.setInt32(at, v));
          else typed(0xd3, 8, (at) => view.setBigInt64(at, BigInt(v)));
        }
      } else if (typeof v === 'string') {
        const data = textEncoder.encode(v);
        header(data.length, 0xa0, 0x1f, 0xd9, 0xda, 0xdb);
        bytes(data);
      } else if (v instanceof Uint8Array) {
        header(v.length, -1, 0, 0xc4, 0xc5, 0xc6);
        bytes(v);
      } else if (Array.isArray(v)) {
        header(v.length, 0x90, 0x0f, -1, 0xdc, 0xdd);
        v.forEach(write);
      } else if (typeof v === 'object') {
        const keys = Object.keys(v);
        header(keys.length, 0x80, 0x0f, -1, 0xde, 0xdf);
        for (const key of keys) {
          write(key);
          write((v as Record<string, unknown>)[key]);
        }
      } else {
        throw new Error(`Can't encode ${typeof v} as MessagePack`);
      }
    };

    write(value);
    return buf.subarray(0, pos);
  }
};
const router = AutoRouter({ before: [demoGuard] });

const REST_ENDPOINT_ROOT = '/rest/';
const API_ENDPOINT_ROOT = '/api/';

// HTTP HEADERS for msgpack
const headers = {
  'Access-Control-Allow-Origin': '*',
  'Content-type': 'application/msgpack'
};

// EMS-ESP Application Settings
let settings = {
  system_name: DEMO ? 'demo' : 'standalone',
  locale: 'en',
  tx_mode: 1,
  ems_bus_id: 11,
  syslog_enabled: false,
  syslog_level: 3,
  trace_raw: false,
  syslog_mark_interval: 0,
  syslog_host: '192.168.1.8',
  syslog_port: 514,
  boiler_heatingoff: false,
  remote_timeout: 5,
  remote_timeout_en: false,
  shower_timer: true,
  shower_alert: false,
  shower_alert_coldshot: 10,
  shower_alert_trigger: 7,
  shower_min_duration: 180,
  rx_gpio: 4,
  tx_gpio: 5,
  dallas_gpio: 14,
  dallas_parasite: false,
  led_gpio: 2,
  hide_led: true,
  low_clock: false,
  telnet_enabled: false,
  readonly_mode: false,
  write_protection: true,
  write_limit: 10,
  write_limit_refuse: false,
  analog_enabled: true,
  pbutton_gpio: 34,
  solar_maxflow: 30,
  board_profile: 'E32V2_2',
  fahrenheit: false,
  bool_format: 1,
  bool_dashboard: 1,
  enum_format: 1,
  weblog_level: 6,
  weblog_buffer: 50,
  weblog_compact: true,
  phy_type: 1,
  eth_power: 15,
  eth_phy_addr: 0,
  eth_clock_mode: 1,
  led_type: 0,
  platform: 'ESP32',
  modbus_enabled: false,
  modbus_port: 502,
  modbus_max_clients: 10,
  modbus_timeout: 10000,
  developer_mode: true,
  disable_reset: false,
  auto_fw_check: false,
  email_enabled: false,
  email_security: 2,
  email_server: 'smtp.gmail.com',
  email_port: 587,
  email_login: 'test@emsesp.org',
  email_pass: '', // the device never sends the stored password
  email_sender: 'test@emsesp.org',
  email_recp: 'test@emsesp.org',
  email_subject: 'ems-esp notification'
};

// EMS-ESP System Settings
let system_status = {
  emsesp_version: 'XX.XX.XX', // defined later
  bus_status: 0,
  uptime: 77186,
  bus_uptime: 77121,
  num_devices: 2,
  num_sensors: 1,
  num_analogs: 1,
  free_heap: 143,
  ntp_status: 2,
  ntp_time: '2021-04-01T14:25:42Z',
  mqtt_status: true,
  coredump: '', // set by mock_data. Erased with `call system coredump`
  ap_status: false,
  network_status: 3, // wifi connected
  // network_status: 10, // ethernet connected
  // network_status: 6, // wifi disconnected
  wifi_rssi: -41,
  network_ip: '10.10.10.101', // only when connected over WiFi or Ethernet
  mqtt_host: '192.168.1.4', // only when MQTT is enabled
  mqtt_port: 1883,
  log_errors: 2, // since boot
  log_warnings: 5,
  // newest of each since boot, age in seconds: the error was long ago, the warning is recent
  log_last_error: { age: 200000, text: 'MQTT connection lost' },
  log_last_warning: { age: 1800, text: "Command failed: no 'foo' in system" },
  reset_reason: '', // set by mock_data, why the board last restarted, English text from the firmware
  bus_id: 0x0b,
  tx_mode: 2, // EMS+
  esp_platform: 'ESP32',
  build_flags: 'DEMO',
  cpu_type: 'ESP32-D0WD-V3',
  cpu_rev: 0,
  cpu_cores: 2,
  cpu_freq_mhz: 240,
  max_alloc_heap: 191,
  heap_size: 312, // total heap, in KB
  arduino_version: 'Arduino v3.3.8',
  sdk_version: '5.5.4.260407',
  partition: 'app0',
  official_build: true,
  flash_chip_size: 16384,
  flash_chip_speed: 80000000,
  app_used: 2258,
  app_free: 3438,
  fs_used: 24,
  fs_free: 2024,
  free_caps: 8376,
  psram: true,
  psram_size: 8189,
  free_psram: 8166,
  recovery_version: '' as string | undefined, // set by mock_data, or upload an EMS-ESP-Recovery-*.bin
  recovery_official: undefined as boolean | undefined, // only when a recovery app is installed
  has_partition: true,
  partitions: [
    {
      partition: 'app0', // this one is active
      version: 'XX.XX.XX', // defined later
      install_date: '2025-03-01T13:29:13.999Z',
      size: 4672
    },
    {
      partition: 'app1',
      version: '3.8.3',
      install_date: '2025-03-01T13:29:13.999Z',
      size: 4672
    },
    {
      partition: 'factory',
      version: '3.8.4',
      install_date: '2025-03-01T13:29:13.999Z',
      size: 4672
    }
  ],
  // partitions: [],
  developer_mode: settings.developer_mode,
  disable_reset: settings.disable_reset,
  languages: [
    'en',
    'de',
    'nl',
    'sv',
    'pl',
    'no',
    'fr',
    'tr',
    'it',
    'sk',
    'cs',
    'hu',
    'zh',
    'bg'
  ],
  // languages: ['en', 'de'], // 4MB flash boards
  feature_price: true, // false when built with NO_EMSESP_FEATURE_PRICE
  feature_mail: true, // false when built with NO_EMSESP_FEATURE_MAIL
  feature_modbus: true, // false when built with NO_EMSESP_FEATURE_MODBUS
  model: 'BBQKees Electronics E32V2.2 rev.2.2/2024074',
  board: 'E32V2_2', // from eFuse
  board_profile: settings.board_profile, // active settings profile
  gateway_status: undefined as string | undefined, // set by mock_data
  gateway_model: undefined as string | undefined,
  gateway_mac: undefined as string | undefined,
  status: 0
  // status: 3
};

// Test the versioning, used by the Version page
// Change these defaults, or switch them at runtime by opening /rest/mockData in the browser
// (e.g. http://localhost:3000/rest/mockData). The Web UI reloads via BroadcastChannel when a
// preset or field changes.
interface MockData {
  current: string; // this EMS-ESP version
  stable: string; // latest stable release online
  dev: string; // latest dev release online
  offline: boolean; // no internet, getVersions omits stable and dev
  official: boolean; // official or custom build
  debug: boolean; // built with EMSESP_DEBUG
  recovery: string; // installed recovery app version, '' for not installed, 'noslot' for no factory partition
  recoveryLatest: string; // recovery app in the stable and dev releases online, '' for none
  recoveryOfficial: boolean; // the installed recovery app is an official or custom build
  // .bin uploads return 412 until retried with custom=1 (shows the install-anyway warning)
  refuseUnofficial: boolean;
  flash: string; // flash chip size: '4MB', '16MB' or '32MB'
  psram: boolean; // board has PSRAM
  model: string; // BBQKees eFuse model string, '' when not a BBQKees gateway
  board: string; // eFuse board ID (system status board), independent of settings.board_profile
  gateway: string; // gateway certificate status, '' when the firmware has no key to check with
  // 'heatpump': Compress 7000i with a gas meter (hybrid), 'gas': GB125 with gas meter,
  // 'gas-nrg': GB125 without gas meter (energy calculated from nominal power),
  // 'gas-simple': only a Nefit Trendline and a Moduline 200, no outdoor sensor, gas meter or custom entities
  // 'gas-external': GB192i with a buffer tank, solar and fresh water station, and the heating on an external
  // controller at an EM100 (#3674), 'gas-external-off': the same while the controller asks for no heat,
  // 'gas-external-dhw': the same while the boiler charges the buffer tank and the station is running (#3680)
  heating: string;
  resetReason: string; // last restart reason, one of MOCK_RESET_REASONS
  coredump: boolean; // the last crash left a crash dump
}

// summary of the last crash's dump
const MOCK_COREDUMP =
  'task=loopTask pc=0x4012293f cause=0 vaddr=0x00000000 bt=0x4008d09c 0x4008d065 0x40090856 0x4012293f 0x4018091b 0x40207b4d sha=1e0b55050ab1c3f2 reason=abort() was called at PC 0x4012293f on core 1';

// from System::restart_reason in src/core/system.cpp
const MOCK_RESET_REASONS = [
  'Power on',
  'Reset pin',
  'Software restart',
  'Crash',
  'Interrupt watchdog',
  'Task watchdog',
  'Watchdog',
  'Deep sleep wake-up',
  'Brownout',
  'SDIO reset',
  'USB reset',
  'JTAG reset',
  'Unknown'
];

const MOCK_DATA_PRESETS: { name: string; values: Partial<MockData> }[] = [
  {
    name: 'on latest stable, no updates',
    values: { current: '3.9.0' }
  },
  {
    name: 'on latest dev, no updates',
    values: { current: '3.10.0-dev.1' }
  },
  {
    name: 'older stable, update available',
    values: { current: '3.8.0' }
  },
  {
    name: 'older dev, update available',
    values: { current: '3.10.0-dev.0' }
  },
  {
    name: 'dev, DEBUG custom build',
    values: { current: '3.10.0-dev.1', official: false, debug: true }
  },
  {
    name: 'custom build ahead of GitHub (higher than official)',
    values: { current: '3.10.0-dev.5', official: false }
  },
  {
    name: 'custom DEBUG build ahead of GitHub',
    values: { current: '3.10.0-dev.5', official: false, debug: true }
  },
  {
    name: 'recovery not installed',
    values: { recovery: '' }
  },
  {
    name: 'recovery update available, firmware up to date (yellow dot from the recovery only)',
    values: { recovery: '1.0.0', recoveryLatest: '1.1.0' }
  },
  {
    name: 'firmware and recovery update available',
    values: { current: '3.10.0-dev.0', recovery: '1.0.0', recoveryLatest: '1.2.0' }
  },
  {
    name: 'recovery not found online',
    values: { recovery: '1.0.0', recoveryLatest: '' }
  },
  {
    name: 'custom recovery build',
    values: { recoveryOfficial: false }
  },
  {
    name: 'firmware upload skips unofficial warning',
    values: { refuseUnofficial: false }
  },
  {
    name: 'no factory partition (no recovery row)',
    values: { recovery: 'noslot' }
  },
  {
    name: 'offline',
    values: { offline: true }
  },
  {
    name: '4MB board, no PSRAM (EN/DE Web UI, no price, email or Modbus)',
    values: { flash: '4MB', psram: false }
  },
  {
    name: '4MB board with PSRAM, S2 mini (EN/DE Web UI, keeps price, email and Modbus)',
    values: { flash: '4MB', psram: true, model: '', board: '' }
  },
  {
    name: '16MB board, no PSRAM',
    values: { flash: '16MB', psram: false }
  },
  {
    name: '32MB board with PSRAM',
    values: { flash: '32MB', psram: true }
  },
  {
    name: 'no model set (generic board, not BBQKees)',
    values: { model: '', board: 'CUSTOM' }
  },
  {
    name: 'gateway certificate: verified',
    values: { gateway: 'verified' }
  },
  {
    name: 'gateway certificate: unregistered (BBQKees eFuse ID, no certificate)',
    values: { gateway: 'unregistered' }
  },
  {
    name: 'gateway certificate: unverified (no eFuse ID, no certificate)',
    values: { gateway: 'unverified', model: '', board: 'CUSTOM' }
  },
  {
    name: 'gas boiler with gas meter, no heat pump (Energy card Gas tab)',
    values: { heating: 'gas' }
  },
  {
    name: 'gas boiler without gas meter (calculated energy)',
    values: { heating: 'gas-nrg' }
  },
  {
    name: 'simple gas system: Nefit Trendline + Moduline 200 only, no outdoor sensor',
    values: { heating: 'gas-simple' }
  },
  {
    name: 'heating on an external controller (EM100) asking for heat, buffer tank, solar, fresh water station #3674',
    values: { heating: 'gas-external' }
  },
  {
    name: 'heating on an external controller (EM100) asking for no heat #3674',
    values: { heating: 'gas-external-off' }
  },
  {
    name: 'heating on an external controller (EM100), charging the buffer tank, fresh water station running #3680',
    values: { heating: 'gas-external-dhw' }
  },
  {
    name: 'restarted after a crash, with a crash dump',
    values: { resetReason: 'Crash', coredump: true }
  },
  {
    name: 'normal restart, no crash dump',
    values: { resetReason: 'Software restart', coredump: false }
  }
];

const MOCK_DATA_DEFAULT: MockData = {
  current: '3.10.0-dev.1',
  stable: '3.9.0',
  dev: '3.10.0-dev.1',
  offline: false,
  official: true,
  debug: false,
  recovery: '1.1.0',
  recoveryLatest: '1.1.0',
  recoveryOfficial: true,
  // local standalone: on so a .bin upload shows the install-anyway warning; off on the public demo
  refuseUnofficial: !DEMO,
  flash: '16MB',
  psram: true,
  model: 'BBQKees Electronics E32V2.2 rev.2.2/2024073',
  board: 'E32V2_2',
  gateway: '',
  heating: 'heatpump',
  resetReason: 'Software restart',
  coredump: true
};

// matches interface BOARD_PROFILES keys, plus CUSTOM
const MOCK_BOARD_PROFILES = [
  'S32',
  'S32S3',
  'E32',
  'E32V2',
  'E32V2_2',
  'NODEMCU',
  'MH-ET',
  'LOLIN',
  'OLIMEX',
  'OLIMEXPOE',
  'OLIMEXPOEW',
  'C3MINI',
  'S2MINI',
  'S3MINI',
  'CUSTOM'
];

// from System::load_board_profile in src/core/system.cpp, in its order:
// led, dallas, rx, tx, button, phy_type, eth_power, eth_phy_addr, eth_clock_mode, led_type
const BOARD_GPIOS: Record<string, number[]> = {
  S32: [2, 18, 23, 5, 0, 0, 0, 0, 0, 0],
  E32: [2, 4, 5, 17, 33, 1, 16, 1, 0, 0],
  E32V2: [2, 14, 4, 5, 34, 1, 15, 0, 1, 0],
  E32V2_2: [32, 14, 4, 5, 34, 1, 15, 0, 1, 1],
  'MH-ET': [2, 18, 23, 5, 0, 0, 0, 0, 0, 0],
  NODEMCU: [2, 18, 23, 5, 0, 0, 0, 0, 0, 0],
  LOLIN: [2, 18, 17, 16, 0, 0, 0, 0, 0, 0],
  OLIMEX: [0, 0, 36, 4, 34, 1, -1, 0, 0, 0],
  OLIMEXPOE: [0, 0, 36, 4, 34, 1, 12, 0, 3, 0],
  OLIMEXPOEW: [0, 0, 36, 4, 34, 1, 12, 0, 1, 0],
  C3MINI: [7, 1, 4, 5, 9, 0, 0, 0, 0, 1],
  S2MINI: [15, 7, 11, 12, 0, 0, 0, 0, 0, 0],
  S3MINI: [17, 18, 8, 5, 0, 0, 0, 0, 0, 0],
  S32S3: [2, 18, 5, 17, 0, 0, 0, 0, 0, 0]
};

// sizes in KB from the partitions/esp32_partition_*.csv files
const MOCK_FLASH_LAYOUTS: Record<
  string,
  { flash: number; app: number; app_used: number; fs: number }
> = {
  '4MB': { flash: 4096, app: 1984, app_used: 1850, fs: 64 },
  '16MB': { flash: 16384, app: 4672, app_used: 2258, fs: 2048 },
  '32MB': { flash: 32768, app: 9472, app_used: 2258, fs: 4096 }
};

let mock_data: MockData = { ...MOCK_DATA_DEFAULT };

// true if version a is newer than b, a prerelease like 1.1.0-dev.1 is older than the release 1.1.0
function isNewerVersion(a: string, b: string) {
  const parse = (v: string) => {
    const dash = v.indexOf('-');
    const numbers = (text: string) =>
      text.split(/[.-]/).map((n) => Number.parseInt(n, 10) || 0);
    return {
      main: numbers(dash < 0 ? v : v.slice(0, dash)),
      pre: dash < 0 ? [] : numbers(v.slice(dash + 1).replace(/^[a-z]+[.-]?/i, '')),
      isPre: dash >= 0
    };
  };
  const x = parse(a);
  const y = parse(b);
  for (let i = 0; i < Math.max(x.main.length, y.main.length); i++) {
    const diff = (x.main[i] ?? 0) - (y.main[i] ?? 0);
    if (diff !== 0) return diff > 0;
  }
  if (x.isPre !== y.isPre) return !x.isPre;
  for (let i = 0; i < Math.max(x.pre.length, y.pre.length); i++) {
    const diff = (x.pre[i] ?? 0) - (y.pre[i] ?? 0);
    if (diff !== 0) return diff > 0;
  }
  return false;
}

function applyMockData() {
  const v = mock_data;
  system_status.emsesp_version = v.current;
  system_status.partitions[0].version = v.current; // app0
  system_status.official_build = v.official;
  system_status.build_flags = v.debug ? 'DEBUG' : '';
  system_status.recovery_version = v.recovery === 'noslot' ? undefined : v.recovery;
  system_status.recovery_official =
    v.recovery && v.recovery !== 'noslot' ? v.recoveryOfficial : undefined;

  const layout = MOCK_FLASH_LAYOUTS[v.flash] ?? MOCK_FLASH_LAYOUTS['16MB']!;
  system_status.flash_chip_size = layout.flash;
  system_status.app_used = layout.app_used;
  system_status.app_free = layout.app - layout.app_used;
  system_status.fs_free = layout.fs - system_status.fs_used;
  // 4MB boards have no factory partition
  system_status.partitions = system_status.partitions
    .filter((p) => p.partition !== 'factory' || layout.flash > 4096)
    .map((p) => ({ ...p, size: layout.app }));
  if (
    layout.flash > 4096 &&
    !system_status.partitions.some((p) => p.partition === 'factory')
  ) {
    system_status.partitions.push({
      partition: 'factory',
      version: '3.8.4',
      install_date: '2025-03-01T13:29:13.999Z',
      size: layout.app
    });
  }
  system_status.languages =
    layout.flash > 4096
      ? [
          'en',
          'de',
          'nl',
          'sv',
          'pl',
          'no',
          'fr',
          'tr',
          'it',
          'sk',
          'cs',
          'hu',
          'zh',
          'bg'
        ]
      : ['en', 'de']; // EMSESP_EN_DE_ONLY
  // match firmware: NO_EMSESP_FEATURE_PRICE, _MAIL and _MODBUS on most 4MB boards (not s2_4M_P)
  system_status.feature_price = layout.flash > 4096 || v.psram;
  system_status.feature_mail = system_status.feature_price;
  system_status.feature_modbus = system_status.feature_price;

  const psram_size = system_status.esp_platform === 'ESP32' ? 4096 : 8189;
  system_status.psram = v.psram;
  system_status.psram_size = v.psram ? psram_size : 0;
  system_status.free_psram = v.psram ? psram_size - 23 : 0;
  system_status.model = v.model;
  system_status.board = v.board; // eFuse only; board_profile comes from Application settings
  system_status.board_profile = settings.board_profile;
  system_status.gateway_status = v.gateway || undefined;
  system_status.gateway_model = v.gateway
    ? v.gateway === 'verified'
      ? 'E32V2.2'
      : ''
    : undefined;
  system_status.gateway_mac = v.gateway ? '3C:61:05:03:AB:2C' : undefined;
  system_status.reset_reason = v.resetReason;
  system_status.coredump = v.coredump ? MOCK_COREDUMP : '';
}

// set the ESP platform - using ESP32 will disable OTA and automatic version downloading
let emulate_esp: string;
// emulate_esp = 'ESP32S3';
emulate_esp = 'ESP32';

switch (emulate_esp) {
  // ESP32, flash size and PSRAM are set by mock_data
  case 'ESP32':
    system_status.esp_platform = 'ESP32';
    system_status.cpu_type = 'ESP32-D0WD-V3';
    system_status.arduino_version = 'Arduino v3.3.8';
    system_status.sdk_version = '5.5.4.260407';
    mock_data.model = 'BBQKees Electronics E32V2.2 rev.2.2/2024073';
    mock_data.board = 'E32V2_2';
    break;

  // ESP32 S3
  case 'ESP32S3':
  default:
    system_status.esp_platform = 'ESP32S3';
    system_status.cpu_type = 'ESP32-S3';
    system_status.arduino_version = 'Arduino v3.3.8';
    system_status.sdk_version = '5.5.4.260407';
    mock_data.model = 'BBQKees Electronics S32';
    mock_data.board = 'S32S3';
    break;
}

applyMockData();

// simulate different ESP32 chips

// GLOBAL VARIABLES
let countWifiScanPoll = 0; // wifi network scan
let countHardwarePoll = 0; // for during an upload
let pendingFirmwareMd5 = false; // set by a .md5 upload, cleared by the next .bin

const VALID_UPLOAD_EXTENSIONS = new Set(['bin', 'json', 'md5']);

function parseMd5Digest(text: string): string | null {
  const token = text.trim().split(/\s+/)[0];
  if (/^[0-9a-fA-F]{32}$/.test(token)) {
    return token.toLowerCase();
  }
  return null;
}

// DeviceTypes
const enum ScheduleFlag {
  SCHEDULE_SUN = 1,
  SCHEDULE_MON = 2,
  SCHEDULE_TUE = 4,
  SCHEDULE_WED = 8,
  SCHEDULE_THU = 16,
  SCHEDULE_FRI = 32,
  SCHEDULE_SAT = 64,
  SCHEDULE_DAY = 0,
  SCHEDULE_TIMER = 128,
  SCHEDULE_ONCHANGE = 129,
  SCHEDULE_CONDITION = 130
}

const enum DeviceType {
  SYSTEM = 0,
  TEMPERATURESENSOR,
  ANALOGSENSOR,
  SCHEDULER,
  CUSTOM,
  COMMAND,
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

const enum DeviceTypeUniqueID {
  PROFILE_UID = 94,
  COMMAND_UID = 95,
  SCHEDULER_UID = 96,
  ANALOGSENSOR_UID = 97,
  TEMPERATURESENSOR_UID = 98,
  CUSTOM_UID = 99 // always 99
}

function updateMask(entity: any, de: any, dd: any) {
  const current_mask = parseInt(entity.slice(0, 2), 16);

  // strip of any min/max ranges, written as |name>min<max, each part optional
  const shortname_with_customname = entity.slice(2).split(/[<>]/)[0];
  const shortname = shortname_with_customname.split('|')[0];
  const new_custom_name = shortname_with_customname.split('|')[1];
  const min_match = entity.match(/>(-?\d+)/);
  const max_match = entity.match(/<(\d+)/);

  // find in de
  const de_objIndex = de.findIndex((obj: any) => obj.id === shortname);
  let fullname = '';
  let new_fullname = '';
  if (de_objIndex !== -1) {
    // get current name
    if (de[de_objIndex].cn) {
      fullname = de[de_objIndex].cn;
    } else {
      fullname = de[de_objIndex].n;
    }

    // find in dd, either looking for fullname or custom name
    // console.log('looking for ' + fullname + ' in ' + dd.nodes);
    const dd_objIndex = dd.nodes.findIndex(
      (obj: any) => obj.id.slice(2) === fullname
    );
    if (dd_objIndex !== -1) {
      let changed = new Boolean(false);

      // see if the mask has changed
      const old_mask = parseInt(dd.nodes[dd_objIndex].id.slice(0, 2), 16);
      if (old_mask !== current_mask) {
        changed = true;
        console.log('mask has changed to ' + current_mask.toString(16));
      }

      // see if the custom name has changed
      const old_custom_name = dd.nodes[dd_objIndex].cn;
      console.log(
        'comparing names, old (' +
          old_custom_name +
          ') with new (' +
          new_custom_name +
          ')'
      );
      if (old_custom_name !== new_custom_name) {
        changed = true;
        new_fullname = new_custom_name;
        console.log('name has changed to ' + new_custom_name);
      } else {
        new_fullname = fullname;
      }

      // see if min or max has changed
      // get current min/max values if they exist
      const current_min = dd.nodes[dd_objIndex].min;
      const current_max = dd.nodes[dd_objIndex].max;
      const new_min = min_match ? parseInt(min_match[1]) : current_min;
      const new_max = max_match ? parseInt(max_match[1]) : current_max;
      // like the firmware: 1 = custom min, 2 = custom max
      const new_cl = (min_match ? 1 : 0) | (max_match ? 2 : 0);
      if (
        current_min !== new_min ||
        current_max !== new_max ||
        (de[de_objIndex].cl ?? 0) !== new_cl
      ) {
        changed = true;
        console.log('min/max has changed to ' + new_min + '/' + new_max);
      }

      if (changed === true) {
        de[de_objIndex].m = current_mask;
        de[de_objIndex].cn = new_fullname;
        if (new_min !== undefined) {
          de[de_objIndex].mi = new_min;
        }
        if (new_max !== undefined) {
          de[de_objIndex].ma = new_max;
        }
        if (new_cl) {
          de[de_objIndex].cl = new_cl;
        } else {
          delete de[de_objIndex].cl;
        }
        dd.nodes[dd_objIndex].id =
          current_mask.toString(16).padStart(2, '0') + new_fullname;
        dd.nodes[dd_objIndex].cn = new_fullname;
      }
    }
  }
}

// called by Action endpoint
function export_data(type: string) {
  console.log('exporting ' + type + '...');
  switch (type) {
    case 'settings':
      return emsesp_info;
    case 'customizations':
      return emsesp_deviceentities_2; // fixed for one device
    case 'entities':
      return emsesp_customentities;
    case 'schedule':
      return emsesp_schedule;
    case 'commands':
      return emsesp_commands;
    case 'profiles':
      return emsesp_profiles;
    case 'alerts':
      return emsesp_alerts;
    case 'price':
      return emsesp_price_settings;
    case 'scenarios':
      return emsesp_scenarios;
    case 'modules':
      return emsesp_modules;
    case 'allvalues':
      return emsesp_allvalues;
    case 'heatingbackup':
      return emsesp_heatingbackup;
    case 'systembackup':
      return emsesp_systembackup;
    default:
      return status(404);
  }
}

// called by Action endpoint
function custom_support() {
  // return {};
  return {
    type: 'custom_support',
    Support: {
      html: [
        'This product is installed and managed by:',
        '',
        '<b>Bosch Installer Example</b>',
        '',
        'Nefit Road 12',
        '1234 AB Amsterdam',
        'Phone: +31 123 456 789',
        'email: support@boschinstaller.nl',
        '',
        "For help and questions please <a target='_blank' href='https://emsesp.org'>contact</a> your installer."
      ],
      img_url: 'https://emsesp.org/media/images/designer.png'
      // img_url: 'https://picsum.photos/200/300'
    }
  };
}

// run a command
function executeCommand(name: string) {
  console.log('executing command', name);
  return status(200);
}

function executeProfile(name: string) {
  console.log('executing profile', name);
  return status(200);
}

// called by Action endpoint upgradeImportantMessages, like WebStatusService::upgradeImportantMessages
// 0 = no message, 2 = major version upgrade, 3 = upgrade across the 3.10 security changes
// version is like 3.9.0 or a file name like EMS-ESP-3_8_2-dev_13-ESP32-16MB+.bin
function upgradeImportantMessages(version: string) {
  let latest = version;
  if (version.includes('.bin') || version.includes('.md')) {
    const m = /EMS-ESP-(\d+)_(\d+)_(\d+)-/.exec(version);
    latest = m ? `${m[1]}.${m[2]}.${m[3]}` : '';
  } else if (version.includes('.json')) {
    latest = '';
  }
  const current = mock_data.current;
  const security = '3.10.0-dev.0';
  const major = (v: string) => Number.parseInt(v, 10);
  const type =
    !latest || !isNewerVersion(latest, current)
      ? 0
      : major(current) < major(latest)
        ? 2
        : isNewerVersion(security, current) && !isNewerVersion(security, latest)
          ? 3
          : 0;
  console.log('upgradeImportantMessageType: version=' + version + ' type=' + type);
  return { upgradeImportantMessageType: type };
}

// called by Action endpoint getVersions, using mock_data
// Set to true to show the "API access tokens were reset" banner, until dismissed
let MOCK_TOKENS_RESET = false;
// let MOCK_TOKENS_RESET = true;
function get_versions() {
  const v = mock_data;
  const isDev = v.current.includes('dev');
  const stableUpgradeable = isNewerVersion(v.stable, v.current);
  const devUpgradeable = isNewerVersion(v.dev, v.current);

  const data: {
    system_name: string;
    current: {
      version: string;
      type: 'stable' | 'dev';
      date: string;
      upgradeable: boolean;
      recovery?: string;
    };
    stable?: {
      version: string;
      date: string;
      upgradeable: boolean;
      recovery?: string;
    };
    dev?: { version: string; date: string; upgradeable: boolean; recovery?: string };
    tokens_reset?: boolean;
    telnet_enabled?: boolean;
  } = {
    system_name: settings.system_name,
    current: {
      version: v.current,
      type: isDev ? 'dev' : 'stable',
      date: '2026-04-25T12:00:00',
      upgradeable: !v.offline && (isDev ? devUpgradeable : stableUpgradeable)
    }
  };

  // like the device, only when a recovery app is installed. 4MB boards have no factory partition
  if (v.recovery && v.recovery !== 'noslot' && v.flash !== '4MB') {
    data.current.recovery = v.recovery;
  }

  if (MOCK_TOKENS_RESET) {
    data.tokens_reset = true;
  }

  if (settings.telnet_enabled) {
    data.telnet_enabled = true;
  }

  if (!v.offline) {
    data.stable = {
      version: v.stable,
      date: '2026-04-25',
      upgradeable: stableUpgradeable
    };
    data.dev = {
      version: v.dev,
      date: '2026-04-25',
      upgradeable: devUpgradeable
    };
    // the recovery app version in each release, the Web UI builds the download URL from it
    if (v.recoveryLatest) {
      data.stable.recovery = v.recoveryLatest;
      data.dev.recovery = v.recoveryLatest;
    }
  }

  console.log(
    'getVersions: current=' +
      v.current +
      ' stable=' +
      v.stable +
      ' (upgradeable=' +
      (stableUpgradeable ? 'YES' : 'NO') +
      ') dev=' +
      v.dev +
      ' (upgradeable=' +
      (devUpgradeable ? 'YES' : 'NO') +
      ') recovery=' +
      (v.recovery || 'not installed') +
      ' recoveryLatest=' +
      (v.recoveryLatest || 'not found') +
      (v.offline ? ' [offline]' : '')
  );
  return data;
}

// GET /rest/mockData, a page to switch the version scenario at runtime
// takes ?preset=N, ?reset, or any MockData field like ?current=3.8.0&debug=true
function mock_data_page(request: Request) {
  const query = new URL(request.url).searchParams;
  if (query.has('reset')) {
    mock_data = { ...MOCK_DATA_DEFAULT };
  }
  const preset = MOCK_DATA_PRESETS[Number(query.get('preset'))];
  if (query.has('preset') && preset) {
    mock_data = { ...MOCK_DATA_DEFAULT, ...preset.values };
  }
  for (const key of Object.keys(MOCK_DATA_DEFAULT) as (keyof MockData)[]) {
    const value = query.get(key);
    if (value === null) continue;
    if (typeof MOCK_DATA_DEFAULT[key] === 'boolean') {
      (mock_data[key] as boolean) = value === 'true' || value === '1';
    } else {
      (mock_data[key] as string) = value;
    }
  }
  applyMockData();
  console.log('mock data set to', mock_data);

  const v = mock_data;
  // the values come from the query string
  const escape = (text: unknown) =>
    String(text).replace(
      /[&<>"']/g,
      (c) =>
        ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;' })[c]!
    );
  const link = (key: string, value: unknown, text: string) =>
    `<a href="?${key}=${encodeURIComponent(String(value))}">${escape(text)}</a>`;
  const toggle = (key: keyof MockData) =>
    `<li>${key}: <b>${escape(v[key])}</b> ${link(key, !v[key], 'toggle')}</li>`;
  const empty = '<none>';
  const choices = (key: keyof MockData, options: string[]) =>
    `<li>${key}: <b>${escape(v[key] || empty)}</b> ` +
    options.map((o) => link(key, o, o || empty)).join(' | ') +
    '</li>';

  const html = `<!doctype html><html><head><title>Mock Data</title>
<style>body{font-family:sans-serif;background:#1e1e1e;color:#ddd;padding:1em}a{color:lightblue}li{margin:4px 0}
a.app{display:inline-block;margin:0.5em 0 1em;padding:14px 28px;font-size:1.2em;font-weight:bold;color:#fff;background:#2196f3;border-radius:8px;text-decoration:none}
a.app:hover{background:#1976d2}
a.app.gallery{margin-left:0.5em;background:#455a64}a.app.gallery:hover{background:#37474f}</style>
</head><body>
<h2>Mock Data</h2>
<p>Change the scenario here. The Web UI reloads automatically if it is open.</p>
<a class="app" href="/">Web UI</a><a class="app gallery" href="/ui">Component gallery</a>
<h3>Presets</h3>
<ol start="0">${MOCK_DATA_PRESETS.map((p, i) => `<li>${link('preset', i, p.name)}</li>`).join('')}</ol>
<p>${link('reset', '', 'reset to defaults')}</p>
<h3>Current settings</h3>
<ul>
${choices('current', ['3.8.0', '3.9.0', '3.10.0-dev.0', '3.10.0-dev.1', '3.10.0-dev.2'])}
${choices('stable', ['3.9.0', '3.9.1'])}
${choices('dev', ['3.10.0-dev.1', '3.10.0-dev.2'])}
${toggle('offline')}
${toggle('official')}
${toggle('debug')}
${choices('recovery', ['', '1.0.0', '1.1.0', 'noslot'])}
${choices('recoveryLatest', ['', '1.0.0', '1.1.0', '1.2.0'])}
${toggle('recoveryOfficial')}
${toggle('refuseUnofficial')}
</ul>
<h3>Board</h3>
<ul>
${choices('flash', Object.keys(MOCK_FLASH_LAYOUTS))}
${toggle('psram')}
${choices('model', ['', 'BBQKees Electronics E32V2.2 rev.2.2/2024073', 'BBQKees Electronics S32'])}
${choices('board', MOCK_BOARD_PROFILES)}
${choices('gateway', ['', 'verified', 'unregistered', 'unverified'])}
</ul>
<p>Board profile is set in Application settings (not here).</p>
<h3>Last restart</h3>
<ul>
${choices('resetReason', MOCK_RESET_REASONS)}
${toggle('coredump')}
</ul>
<h3>Heating system</h3>
<ul>
${choices('heating', ['heatpump', 'gas', 'gas-nrg', 'gas-simple', 'gas-external', 'gas-external-off', 'gas-external-dhw'])}
</ul>
<h3>User</h3>
<p>Signed in as: <b id="user">?</b> <a href="#" data-token="admin">admin</a> | <a href="#" data-token="guest">guest</a></p>
<p id="origin" style="color:orange;display:none">The Web UI keeps its login per address, so open this page through the Web UI's address, e.g. http://localhost:3000/rest/mockData</p>
<script>
const tokens = ${JSON.stringify({ admin: admin_signin.access_token, guest: guest_signin.access_token })};
const show = () => {
  const token = localStorage.getItem('access_token');
  let user = 'not signed in';
  try {
    const me = JSON.parse(atob(token.split('.')[1]));
    user = me.username + (me.admin ? ' (admin)' : ' (guest)');
  } catch {}
  document.getElementById('user').textContent = user;
  document.getElementById('origin').style.display = token ? 'none' : '';
};
document.querySelectorAll('[data-token]').forEach((a) =>
  a.addEventListener('click', (e) => {
    e.preventDefault();
    localStorage.setItem('access_token', tokens[a.dataset.token]);
    show();
  })
);
show();
// Notify the Web UI tab to reload after a preset or field change
if (location.search) {
  try {
    new BroadcastChannel('emsesp-mock-data').postMessage('changed');
  } catch {}
}
</script>
</body></html>`;

  return new Response(html, { headers: { 'Content-Type': 'text/html' } });
}

// LOG
const LOG_SETTINGS_ENDPOINT = REST_ENDPOINT_ROOT + 'logSettings';
let log_settings = {
  level: 6,
  max_messages: 50,
  compact: true,
  psram: true,
  developer_mode: settings.developer_mode
};

// NTP
const NTP_STATUS_ENDPOINT = REST_ENDPOINT_ROOT + 'ntpStatus';
const NTP_SETTINGS_ENDPOINT = REST_ENDPOINT_ROOT + 'ntpSettings';
const TIME_ENDPOINT = REST_ENDPOINT_ROOT + 'time';
let ntp_settings = {
  enabled: true,
  server: 'time.google.com',
  tz_label: 'Europe/Amsterdam',
  tz_format: 'CET-1CEST,M3.5.0,M10.5.0/3',
  thermostat_sync: 0,
  tz_label_t: 'Europe/Amsterdam',
  tz_format_t: 'CET-1CEST,M3.5.0,M10.5.0/3'
};
let ntp_status = {
  status: 2, // 0 = disabled, 1 = inactive, 2 = active; same as system_status.ntp_status
  utc_time: '2021-04-01T14:25:42Z',
  local_time: '2021-04-01T16:25:42',
  server: 'time.google.com',
  uptime: 856
};

// AP
const AP_SETTINGS_ENDPOINT = REST_ENDPOINT_ROOT + 'apSettings';
const AP_STATUS_ENDPOINT = REST_ENDPOINT_ROOT + 'apStatus';
let ap_settings = {
  provision_mode: 1,
  ssid: 'ems-esp',
  password: 'ems-esp-neo',
  local_ip: '192.168.4.1',
  gateway_ip: '192.168.4.1',
  subnet_mask: '255.255.255.0',
  channel: 1,
  ssid_hidden: true,
  max_clients: 4
};
const ap_status = {
  status: 0, // active - an inactive AP reports no address at all
  ip_address: '192.168.4.1',
  mac_address: '3C:61:05:03:AB:2D',
  station_num: 0
};

// NETWORK
const NETWORK_SETTINGS_ENDPOINT = REST_ENDPOINT_ROOT + 'networkSettings';
const NETWORK_STATUS_ENDPOINT = REST_ENDPOINT_ROOT + 'networkStatus';
const SCAN_NETWORKS_ENDPOINT = REST_ENDPOINT_ROOT + 'scanNetworks';
const LIST_NETWORKS_ENDPOINT = REST_ENDPOINT_ROOT + 'listNetworks';
let network_settings = {
  ssid: 'myWifi',
  password: 'myPassword',
  hostname: 'ems-esp',
  nosleep: true,
  tx_power: 0,
  bandwidth20: false,
  static_ip_config: false,
  enableMDNS: true,
  enableCORS: false,
  CORSOrigin: '',
  allowed_hosts: '',
  eth_10mbit: false,
  local_ip: '',
  gateway_ip: '',
  subnet_mask: '',
  dns_ip_1: '',
  dns_ip_2: ''
};
const network_status = {
  status: 3,
  local_ip: '10.10.10.101',
  ipv6: [
    { address: '2001:db8:1234:5678::a1b2', scope: 'global' },
    { address: 'fd00:1234:5678::a1b2', scope: 'unique local' },
    { address: 'fe80::3e61:5ff:fe03:ab2c', scope: 'link local' }
  ],
  mac_address: '3C:61:05:03:AB:2C',
  rssi: -41,
  ssid: 'home',
  bssid: '06:ED:DA:FE:B4:68',
  channel: 11,
  subnet_mask: '255.255.255.0',
  gateway_ip: '10.10.10.1',
  gateway_ipv6: ['fe80::1', 'fe80::2'],
  dns: ['10.10.10.1', 'fd00:1234:5678::1'],
  hostname: 'ems-esp',
  reconnect_count: 1
};
const list_networks = {
  networks: [
    {
      rssi: -40,
      ssid: '',
      bssid: 'FC:EC:DA:FD:B4:68',
      channel: 11,
      encryption_type: 3
    },
    {
      rssi: -41,
      ssid: 'home',
      bssid: '02:EC:DA:FD:B4:68',
      channel: 11,
      encryption_type: 3
    },
    {
      rssi: -42,
      ssid: '',
      bssid: '06:EC:DA:FD:B4:68',
      channel: 11,
      encryption_type: 3
    },
    {
      rssi: -73,
      ssid: '',
      bssid: 'FC:EC:DA:17:D4:7E',
      channel: 1,
      encryption_type: 3
    },
    {
      rssi: -73,
      ssid: 'office',
      bssid: '02:EC:DA:17:D4:7E',
      channel: 1,
      encryption_type: 3
    },
    {
      rssi: -75,
      ssid: 'Erica',
      bssid: 'C8:D7:19:9A:88:BD',
      channel: 2,
      encryption_type: 3
    },
    {
      rssi: -75,
      ssid: '',
      bssid: 'C6:C9:E3:FF:A5:DE',
      channel: 2,
      encryption_type: 3
    },
    {
      rssi: -76,
      ssid: 'Bruin',
      bssid: 'C0:C9:E3:FF:A5:DE',
      channel: 2,
      encryption_type: 3
    }
  ]
};

// MQTT
const MQTT_SETTINGS_ENDPOINT = REST_ENDPOINT_ROOT + 'mqttSettings';
const MQTT_STATUS_ENDPOINT = REST_ENDPOINT_ROOT + 'mqttStatus';
let mqtt_settings = {
  enabled: true,
  host: '192.168.1.4',
  port: 1883,
  base: 'ems-esp',
  username: '',
  password: '',
  client_id: 'ems-esp',
  keep_alive: 60,
  clean_session: true,
  entity_format: 1,
  ha_number_mode: 0,
  publish_time_boiler: 10,
  publish_time_thermostat: 10,
  publish_time_solar: 10,
  publish_time_mixer: 10,
  publish_time_other: 10,
  publish_time_sensor: 10,
  publish_time_heartbeat: 60,
  publish_time_water: 60,
  mqtt_qos: 0,
  mqtt_retain: false,
  ha_enabled: true,
  nested_format: 1,
  discovery_type: 0,
  discovery_prefix: 'homeassistant',
  send_response: true,
  mqtt_commands: 1,
  publish_single: false,
  enableTLS: true,
  rootCA: ''
};
const mqtt_status = {
  enabled: true,
  connected: true,
  client_id: 'ems-esp',
  disconnect_reason: 0,
  host: '192.168.1.4', // broker, from the MQTT settings
  port: 1883,
  mqtt_fails: 0,
  mqtt_queued: 1,
  connect_count: 2
};
// seconds since connect and since the last lost connection, counted from mock start
const mqtt_start = Date.now();
const mqtt_connected_for = 5 * 86400 + 3600;
const mqtt_last_disconnect_ago = 5 * 86400 + 3660;
const mqttStatus = () => {
  const secs = Math.trunc((Date.now() - mqtt_start) / 1000);
  return {
    ...mqtt_status,
    base: mqtt_settings.base,
    ...(mqtt_status.connected && { connected_for: mqtt_connected_for + secs }),
    last_disconnect_ago: mqtt_last_disconnect_ago + secs,
    last_disconnect_reason: 7 // TCP disconnected
  };
};

// STATUS
const ACTIVITY_ENDPOINT = REST_ENDPOINT_ROOT + 'activity';

// SETTINGS
const SYSTEM_STATUS_ENDPOINT = REST_ENDPOINT_ROOT + 'systemStatus';
const COREDUMP_ENDPOINT = REST_ENDPOINT_ROOT + 'coredump';
const SECURITY_SETTINGS_ENDPOINT = REST_ENDPOINT_ROOT + 'securitySettings';

// SYSTEM SIGNIN
const VERIFY_AUTHORIZATION_ENDPOINT = REST_ENDPOINT_ROOT + 'verifyAuthorization';
const SIGN_IN_ENDPOINT = REST_ENDPOINT_ROOT + 'signIn';
const API_KEYS_ENDPOINT = REST_ENDPOINT_ROOT + 'apiKeys';
const SETUP_ENDPOINT = REST_ENDPOINT_ROOT + 'setup';
const CONFIRM_PASSWORD_ENDPOINT = REST_ENDPOINT_ROOT + 'confirmPassword';

// the password entered again, counts for 5 minutes. The mock doesn't ask for it with 428
let password_confirmed_until = 0;

// which factory passwords are still in use. Set admin to true to test the setup screen
let setup_state = { admin: false, ap: false, ap_required: false };

let security_settings = {
  users: [
    { username: 'admin', password: 'admin', admin: true },
    { username: 'guest', password: 'guest', admin: false }
  ]
};

const verify_authentication = { access_token: '1234' };

// signed with 'ems-esp-mock-not-a-device-key'. Never sign these with a key a device has used (like the old
// factory key 'ems-esp-neo'), or the public demo would hand out admin tokens that work on real devices
const admin_signin = {
  access_token:
    'eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.eyJ1c2VybmFtZSI6ImFkbWluIiwiYWRtaW4iOnRydWUsInZlcnNpb24iOiIzLjAuMmIwIn0.YK19vdCyiQYmPv0ZzHeGpWceplwQ3PPFgBZjAAq4r3A'
};
const guest_signin = {
  access_token:
    'eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9.eyJ1c2VybmFtZSI6Imd1ZXN0IiwiYWRtaW4iOmZhbHNlfQ.ZyLvq8RXQymLgR1qpF9q5CZjCJ2ZQtd6fPFdLYW7Yew'
};

// modify here to simulate admin and guest logins
const signin = admin_signin;
// const signin = guest_signin;

let api_keys: { id: string; label: string; write: boolean; created: number }[] = [
  { id: 'a1b2c3d4', label: 'Home Assistant', write: true, created: 1761900000 }
];

const EMSESP_SETTINGS_ENDPOINT = REST_ENDPOINT_ROOT + 'settings';
const EMSESP_CORE_DATA_ENDPOINT = REST_ENDPOINT_ROOT + 'coreData';
const EMSESP_SENSOR_DATA_ENDPOINT = REST_ENDPOINT_ROOT + 'sensorData';

const EMSESP_DEVICEDATA_ENDPOINT1 = REST_ENDPOINT_ROOT + 'deviceData';
const EMSESP_DEVICEDATA_ENDPOINT2 = REST_ENDPOINT_ROOT + 'deviceData/:id?';
const EMSESP_DEVICEENTITIES_ENDPOINT1 = REST_ENDPOINT_ROOT + 'deviceEntities';
const EMSESP_DEVICEENTITIES_ENDPOINT2 = REST_ENDPOINT_ROOT + 'deviceEntities/:id?';

const EMSESP_ENERGY_HISTORY_ENDPOINT = REST_ENDPOINT_ROOT + 'energyHistory';
// `api/system/history exclude <ymd>` and `reset`, kept until the mock restarts
const energyExcludedDays = new Set<number>();
let energyHistoryCleared = false;
const EMSESP_SWITCH_PROGRAM_ENDPOINT = REST_ENDPOINT_ROOT + 'switchProgram';

const EMSESP_BOARDPROFILE_ENDPOINT = REST_ENDPOINT_ROOT + 'boardProfile';

const EMSESP_WRITE_DEVICEVALUE_ENDPOINT = REST_ENDPOINT_ROOT + 'writeDeviceValue';
const EMSESP_WRITE_DEVICENAME_ENDPOINT = REST_ENDPOINT_ROOT + 'writeDeviceName';
const EMSESP_WRITE_TEMPSENSOR_ENDPOINT =
  REST_ENDPOINT_ROOT + 'writeTemperatureSensor';
const EMSESP_WRITE_ANALOGSENSOR_ENDPOINT = REST_ENDPOINT_ROOT + 'writeAnalogSensor';
const EMSESP_CUSTOMIZATION_ENTITIES_ENDPOINT =
  REST_ENDPOINT_ROOT + 'customizationEntities';
const EMSESP_RESET_CUSTOMIZATIONS_ENDPOINT =
  REST_ENDPOINT_ROOT + 'resetCustomizations';

const EMSESP_SCHEDULE_ENDPOINT = REST_ENDPOINT_ROOT + 'schedule';
const EMSESP_COMMANDS_ENDPOINT = REST_ENDPOINT_ROOT + 'commands';
const EMSESP_PROFILES_ENDPOINT = REST_ENDPOINT_ROOT + 'profiles';
const EMSESP_ALERTS_ENDPOINT = REST_ENDPOINT_ROOT + 'alerts';
const EMSESP_ALERTS_TEST_ENDPOINT = REST_ENDPOINT_ROOT + 'alerts/test';
const EMSESP_PRICE_SETTINGS_ENDPOINT = REST_ENDPOINT_ROOT + 'priceSettings';
const EMSESP_SCENARIOS_ENDPOINT = REST_ENDPOINT_ROOT + 'scenarios';
const EMSESP_PRICE_ENDPOINT = REST_ENDPOINT_ROOT + 'price';
const EMSESP_PRICE_FETCH_ENDPOINT = REST_ENDPOINT_ROOT + 'price/fetch';
const EMSESP_SCENARIOS_PREVIEW_ENDPOINT = REST_ENDPOINT_ROOT + 'scenarios/preview';
const EMSESP_SCENARIOS_RUN_ENDPOINT = REST_ENDPOINT_ROOT + 'scenarios/run';
const EMSESP_CUSTOMENTITIES_ENDPOINT = REST_ENDPOINT_ROOT + 'customEntities';
const EMSESP_MODULES_ENDPOINT = REST_ENDPOINT_ROOT + 'modules';
const EMSESP_ACTION_ENDPOINT = REST_ENDPOINT_ROOT + 'action';
const EMSESP_UPLOAD_FILE_ENDPOINT = REST_ENDPOINT_ROOT + 'uploadFile';
const EMSESP_VIEWLEVELS_ENDPOINT = REST_ENDPOINT_ROOT + 'viewLevels';

// what the user moved between Essential and All Values in the Dashboard menu, like /viewlevels.json on the gateway
let viewLevels: Record<string, number> = {};

const EMSESP_FAULTPACKS_ENDPOINT = REST_ENDPOINT_ROOT + 'faultPacks';
const EMSESP_FAULTPACK_ENDPOINT = REST_ENDPOINT_ROOT + 'faultPack';
const EMSESP_FAULTPACK_UPLOAD_ENDPOINT = REST_ENDPOINT_ROOT + 'uploadFaultPack';
const EMSESP_FAULTPACK_DELETE_ENDPOINT = REST_ENDPOINT_ROOT + 'deleteFaultPack';

// fault code packs installed on the mock gateway, like the files the firmware keeps in /faults.
// The files are kept as they were uploaded (gzip)
const FAULTPACK_MAX_SIZE = 256 * 1024;
const FAULTPACK_FS_FREE = 1800 * 1024;
const FAULTPACK_MIN_FS_KB = 512; // like the firmware: 4MB boards (64 KB file system) get no packs
const faultPacksSupported = () =>
  (MOCK_FLASH_LAYOUTS[mock_data.flash]?.fs ?? 0) >= FAULTPACK_MIN_FS_KB;
const faultPacks = new Map<
  string,
  { brand: string; lang: string; version: string; entries: number; data: Uint8Array }
>();
const faultName = /^[a-z0-9-]{1,24}$/;
const faultVersion = /^[A-Za-z0-9._-]{1,32}$/;

// these are used in the API calls only
const EMSESP_SYSTEM_INFO_ENDPOINT = API_ENDPOINT_ROOT + 'system/info';

const emsesp_info = {
  System: {
    version: mock_data.current,
    uptime: '001+06:40:34.018',
    'uptime (seconds)': 110434,
    freemem: 131,
    'reset reason': 'Software reset CPU / Software reset CPU',
    'Dallas sensors': 3
  },
  Network: {
    connection: 'Ethernet',
    hostname: 'ems-esp',
    MAC: 'A8:03:2A:62:64:CF',
    'IPv4 address': '192.168.1.134/255.255.255.0',
    'IPv4 gateway': '192.168.1.1',
    'IPv4 nameserver': '192.168.1.1'
  },
  Status: {
    'bus status': 'connected',
    'bus protocol': 'Buderus',
    'telegrams received': 84986,
    'read requests sent': 14748,
    'write requests sent': 3,
    'incomplete telegrams': 8,
    'tx fails': 0,
    'rx line quality': 100,
    'tx line quality': 100,
    MQTT: 'connected',
    'MQTT publishes': 46336,
    'MQTT publish fails': 0,
    'Dallas reads': 22086,
    'Dallas fails': 0
  },
  Devices: [
    {
      type: 'Boiler',
      name: 'Nefit Trendline HRC30 (DeviceID:0x08 ProductID:123, Version:06.01)',
      handlers:
        '0x10 0x11 0xC2 0x14 0x15 0x1C 0x18 0x19 0x1A 0x35 0x16 0x33 0x34 0x26 0x2A 0xD1 0xE3 0xE4 0xE5 0xE6 0xE9 0xEA'
    },
    {
      type: 'Thermostat',
      name: 'RC20 (DeviceID:0x17, ProductID:77, Version:03.03)',
      handlers: '0xA3 0x06 0xA2 0x12 0x91 0xA8'
    }
  ]
};

const emsesp_systembackup = {};

// heating settings backup: the writeable values per EMS device, keyed by command name
// API writes to these devices update the values, so a restore can be checked against a new export
const emsesp_heatingbackup = {
  type: 'heatingbackup',
  version: '3.10.0-dev.5',
  fahrenheit: false,
  devices: [
    {
      type: 'boiler',
      name: 'Nefit Trendline HRC30/Generic Heatronic 3',
      deviceId: 8,
      productId: 123,
      version: '06.01',
      values: {
        heatingoff: false,
        heatingactivated: true,
        heatingtemp: 70,
        burnmaxpower: 100,
        burnminpower: 30,
        burnpowerlimit: 100,
        boilhyston: -5,
        boilhystoff: 5,
        burnminperiod: 10,
        pumpmodmax: 100,
        pumpmodmin: 30,
        pumpdelay: 2,
        pumpmode: 'auto',
        selflowtemp: 75,
        'dhw/tapactivated': true,
        'dhw/settemp': 55,
        'dhw/comfort': 'hot',
        'dhw/disinfectiontemp': 70,
        'dhw/circpump': false
      }
    },
    {
      type: 'thermostat',
      name: 'RC35',
      deviceId: 24,
      productId: 86,
      version: '04.01',
      values: {
        minexttemp: -12,
        building: 'medium',
        damping: true,
        'hc1/mode': 'auto',
        'hc1/daytemp': 21,
        'hc1/nighttemp': 16,
        'hc1/holidaytemp': 15,
        'hc1/designtemp': 60,
        'hc1/offsettemp': 0,
        'hc1/minflowtemp': 25,
        'hc1/maxflowtemp': 75,
        'hc1/summertemp': 18,
        'hc1/summermode': 'auto',
        'hc1/heatingtype': 'radiator',
        'hc1/program': 'own 1',
        'hc1/pause': 0,
        'hc1/party': 0,
        'hc2/mode': 'night',
        'hc2/daytemp': 22.5,
        'hc2/nighttemp': 17,
        'hc2/designtemp': 45,
        'hc2/heatingtype': 'floor',
        'dhw/mode': 'own',
        'dhw/circmode': 'off',
        'dhw/settemp': 52
      }
    },
    {
      type: 'mixer',
      name: 'MM10',
      deviceId: 32,
      productId: 69,
      version: '01.01',
      values: {
        'hc2/flowsettemp': 38,
        'hc2/setvalvetime': 120
      }
    },
    {
      type: 'solar',
      name: 'SM10',
      deviceId: 48,
      productId: 73,
      version: '01.02',
      values: {
        collectormaxtemp: 120,
        tankmaxtemp: 80,
        solarpumpmode: 'PWM'
      }
    }
  ]
};

// the boiler refuses this write, so the restore shows a failure
const MOCK_REJECTED_WRITES = ['boiler/pumpmodmax'];

function write_heating_value(device: string, cmd: string, data: unknown) {
  const dev = emsesp_heatingbackup.devices.find((d) => d.type === device);
  const values = dev?.values as Record<string, unknown> | undefined;
  if (!values || !(cmd in values)) {
    return status(404);
  }
  if (MOCK_REJECTED_WRITES.includes(device + '/' + cmd)) {
    return new Response(JSON.stringify({ message: 'write refused by device' }), {
      status: 400,
      headers: { 'Content-Type': 'application/json' }
    });
  }
  const text = String(data);
  const old = values[cmd];
  if (!DEMO) {
    values[cmd] =
      typeof old === 'number'
        ? Number(text)
        : typeof old === 'boolean'
          ? ['true', 'on', '1'].includes(text.toLowerCase())
          : text;
  }
  console.log('write ' + device + '/' + cmd + ' = ' + text);
  return {};
}

const emsesp_allvalues = {
  'Boiler Nefit Trendline HRC30 (DeviceID:0x08, ProductID:123, Version:06.01)': {
    'force heating off': 'off',
    'heating active': 'off',
    'tapwater active': 'off',
    'selected flow temperature': 5,
    'heating pump modulation': 0,
    'current flow temperature': 41.4,
    'return temperature': 37.7,
    'system pressure': 1.3,
    'actual boiler temperature': 44.2,
    gas: 'off',
    'gas stage 2': 'off',
    'flame current': 0,
    fan: 'off',
    ignition: 'off',
    'oil preheating': 'off',
    'burner min power': 0,
    'burner max power': 50,
    'burner min period': 10,
    'hysteresis on temperature': -6,
    'hysteresis off temperature': 6,
    'heating activated': 'on',
    'heating temperature': 70,
    'heating pump': 'off',
    'boiler pump max power': 70,
    'boiler pump min power': 50,
    'boiler pump mode': 'proportional',
    'pump delay': 2,
    'burner selected max power': 0,
    'burner current power': 0,
    'burner starts': 394602,
    'total burner operating time': '480 days 4 hours 23 minutes',
    'burner stage 2 operating time': '0 days 0 hours 0 minutes',
    'total heat operating time': '395 days 2 hours 14 minutes',
    'burner starts heating': 46245,
    'total UBA operating time': '3932 days 23 hours 58 minutes',
    'last error code': '2E(207) 100.75.2000 65:00 (0 min)',
    'service code': '0H',
    'service code number': 203,
    'maintenance message': 'H00',
    'maintenance scheduled': 'manual',
    'time to next maintenance': 6000,
    'next maintenance date': '01.01.2012',
    'dhw turn on/off': 'on',
    'dhw set temperature': 62,
    'dhw selected temperature': 60,
    'dhw type': 'flow',
    'dhw comfort': 'hot',
    'dhw flow temperature offset': 40,
    'dhw max power': 100,
    'dhw circulation pump available': 'off',
    'dhw charging type': '3-way valve',
    'dhw hysteresis on temperature': -5,
    'dhw hysteresis off temperature': 0,
    'dhw disinfection temperature': 70,
    'dhw circulation pump mode': 'off',
    'dhw circulation active': 'off',
    'dhw current intern temperature': 33.5,
    'dhw current tap water flow': 0,
    'dhw storage intern temperature': 33.5,
    'dhw activated': 'on',
    'dhw one time charging': 'off',
    'dhw disinfecting': 'off',
    'dhw charging': 'off',
    'dhw recharging': 'off',
    'dhw temperature ok': 'on',
    'dhw active': 'off',
    'dhw 3-way valve active': 'on',
    'dhw set pump power': 0,
    'dhw starts': 348357,
    'dhw active time': '85 days 2 hours 9 minutes',
    'nominal Power': 30,
    'total energy': 3088.69,
    'energy heating': 2532.94,
    'dhw energy': 555.75
  },
  'Thermostat RC20 (DeviceID:0x17, ProductID:77, Version:03.03)': {
    'date/time': '10.12.2023 13:49',
    'hc1 how hot lounge should be': 19,
    'hc1 current room temp': 19.5,
    'hc1 mqtt discovery current room temperature': 'roomTemp',
    'hc1 mode': 'auto',
    'hc1 manual temperature': 21.5,
    'hc1 temperature when mode is off': 7,
    'hc1 day temperature T2': 20,
    'hc1 day temperature T3': 20,
    'hc1 day temperature T4': 20,
    'hc1 night temperature T1': 15,
    'hc1 program switchtime': '00 mo 00:00 T1'
  },
  'Controller Module BC10 (DeviceID:0x09, ProductID:190, Version:01.03)': {},
  'Custom Entities': {
    boiler_flowtemp: 5,
    nominalpower: 30,
    minmodulation: 23,
    maxmodulation: 115
  },
  'Analog Sensors': {},
  'Temperature Sensors': {
    zolder: 18.3
  }
};

const emsesp_coredata = {
  connected: true,
  // connected: false,
  // devices: [],
  devices: [
    {
      id: 7,
      t: 6,
      tn: 'Boiler',
      b: 'Nefit',
      n: 'Nefit Trendline HRC30/Generic Heatronic 3',
      d: 8,
      p: 123,
      v: '06.01',
      e: 69,
      url: 'boiler'
    },
    {
      id: 3,
      t: 6,
      tn: 'Boiler',
      b: 'Buderus',
      n: 'Buderus GB125',
      d: 8,
      p: 123,
      v: '06.01',
      e: 73,
      url: 'boiler'
    },
    {
      id: 1,
      t: 7,
      tn: 'Thermostat',
      b: 'Buderus',
      n: 'RC35',
      d: 24,
      p: 86,
      v: '04.01',
      e: 57,
      url: 'thermostat'
    },
    {
      id: 2,
      t: 7,
      tn: 'Thermostat',
      b: '',
      n: 'RC20',
      d: 23,
      p: 77,
      v: '03.03',
      e: 6,
      url: 'thermostat'
    },
    {
      id: 4,
      t: 7,
      tn: 'Thermostat',
      b: 'Nefit',
      n: 'Moduline 1000',
      d: 16,
      p: 165,
      v: '04.01',
      e: 3,
      url: 'thermostat'
    },
    {
      id: 5,
      t: 8,
      tn: 'Mixer Module',
      b: 'Buderus',
      n: 'MM10',
      d: 32,
      p: 69,
      v: '01.01',
      e: 6,
      url: 'mixer'
    },
    {
      id: 6,
      t: 9,
      tn: 'Solar Module',
      b: 'Buderus',
      n: 'SM10',
      d: 48,
      p: 73,
      v: '01.02',
      e: 22,
      url: 'solar'
    },
    {
      id: 8,
      // EMS plus heat pumps are a boiler device; HP values (hp*, nrg*) live there
      tn: 'Boiler',
      t: 6,
      b: 'Bosch',
      n: 'Bosch Compress 7000i AW Heat Pump',
      d: 8,
      p: 172,
      v: '01.20',
      e: 152,
      url: 'boiler'
    },
    {
      id: 9,
      tn: 'Thermostat',
      t: 7,
      b: '',
      n: 'RC100H',
      d: 56,
      p: 200,
      v: '40.07',
      e: 4,
      url: 'thermostat'
    },
    {
      id: 10,
      tn: 'Thermostat',
      t: 7,
      b: '',
      n: 'RC310',
      d: 16,
      p: 158,
      v: '73.03',
      e: 63,
      url: 'thermostat'
    },
    {
      id: 11,
      tn: 'Ventilation',
      t: 19,
      b: '',
      n: 'Vent4000CC',
      d: 81,
      p: 231,
      v: '53.02',
      e: 10,
      url: 'ventilation'
    },
    {
      id: 12,
      tn: 'Gateway',
      t: 11,
      b: '',
      n: 'KM300',
      d: 72,
      p: 231,
      v: '01.20',
      e: 0,
      url: 'gateway'
    },
    {
      id: 13,
      tn: 'Connect',
      t: 12,
      b: '',
      n: 'Easy Connect',
      d: 2,
      p: 206,
      v: '12.34',
      e: 0,
      url: 'connect'
    },
    {
      id: 14,
      t: 7,
      tn: 'Thermostat',
      b: 'Nefit',
      n: 'Moduline 200',
      d: 23,
      p: 80,
      v: '02.01',
      e: 3,
      url: 'thermostat'
    },
    {
      id: 15,
      tn: 'Gateway',
      t: 11,
      b: '',
      n: 'MX400',
      d: 75,
      p: 17,
      v: '16.00',
      e: 5,
      url: 'gateway'
    },
    {
      id: 16,
      tn: 'Boiler',
      t: 6,
      b: 'Buderus',
      n: 'Condens 5000i, Greenstar 8000/GC9800IW, GB192i*2',
      d: 8,
      p: 195,
      v: '05.06',
      e: 0, // counted from the device data
      url: 'boiler'
    },
    {
      id: 17,
      tn: 'Thermostat',
      t: 7,
      b: 'Buderus',
      n: 'UI800, BC400',
      d: 16,
      p: 4,
      v: '49.04',
      e: 0, // counted from the device data
      url: 'thermostat'
    },
    {
      id: 18,
      tn: 'Solar Module',
      t: 9,
      b: 'Buderus',
      n: 'SM200, MS200',
      d: 48,
      p: 164,
      v: '25.06',
      e: 0, // counted from the device data
      url: 'solar'
    },
    {
      id: 19,
      tn: 'Extension Module',
      t: 16,
      b: 'Buderus',
      n: 'EM10, EM100',
      d: 21,
      p: 243,
      v: '04.06',
      e: 0, // counted from the device data
      url: 'extension'
    },
    {
      id: 20,
      tn: 'Water Module',
      t: 20,
      b: 'Buderus',
      n: 'SM100, MS100',
      d: 42,
      p: 163,
      v: '27.09',
      e: 0, // counted from the device data
      url: 'water'
    }
  ]
};

const emsesp_coredata_custom = {
  id: 99,
  t: 4,
  tn: 'Custom',
  b: '',
  n: 'Custom Entities',
  d: 1,
  p: 1,
  v: '',
  e: 2,
  url: 'custom'
};

const emsesp_sensordata = {
  // ts: [],
  ts: [
    { id: '28-233D-9497-0C03', n: 'Dallas_1', t: 25.7, o: 1.2, u: 1, s: false },
    {
      id: '28-243D-7437-1E3A',
      n: 'Dallas_2_outside',
      t: 26.1,
      o: 0,
      u: 1,
      s: false
    },
    { id: '28-243E-7437-1E3B', n: 'Zolder', t: 27.1, o: 0, u: 1, s: false },
    { id: '28-183D-1892-0C33', n: 'Roof', o: 2, u: 1, s: false }, // no temperature
    {
      id: '28_1767_7B13_2502',
      n: 'gateway_temperature',
      t: 28.1,
      o: 0,
      u: 1,
      s: true
    } // internal system temp
  ],
  // as: [],
  as: [
    { id: 1, g: 35, n: 'motor', v: 0, u: 0, o: 17, f: 0, t: 7, d: false, s: false },
    {
      id: 2,
      g: 34,
      n: 'External_switch',
      v: 13,
      u: 0,
      o: 17,
      f: 0,
      t: 1,
      d: false,
      s: false
    },
    {
      id: 3,
      g: 37,
      n: 'Pulse_count',
      v: 144,
      u: 0,
      o: 0,
      f: 0,
      t: 2,
      d: false,
      s: false
    },
    {
      id: 4,
      g: 23,
      n: 'Pressure',
      v: 16,
      u: 17,
      o: 0,
      f: 0,
      t: 3,
      d: false,
      s: false
    },
    // system sensors of an E32V2.2, see AnalogSensor::start in src/core/analogsensor.cpp
    { id: 5, g: 2, n: 'led', v: 0, u: 0, o: 0, f: 1, t: 6, d: false, s: true },
    {
      id: 6,
      g: 39,
      n: 'core_voltage',
      v: 3.34,
      u: 23,
      o: 0,
      f: 0.003771,
      t: 3,
      d: false,
      s: true
    },
    {
      id: 7,
      g: 36,
      n: 'supply_voltage',
      v: 12.21,
      u: 23,
      o: 0,
      f: 0.017,
      t: 3,
      d: false,
      s: true
    }
  ],
  analog_enabled: true,
  available_gpios: [] as number[],
  exclude_types: [] as number[],
  platform: 'ESP32'
};

const activity = {
  stats: [
    { id: 0, s: 56506, f: 11, q: 100 },
    { id: 1, s: 9026, f: 0, q: 100 },
    { id: 2, s: 33, f: 2, q: 95 },
    { id: 3, s: 56506, f: 11, q: 100 },
    { id: 4, s: 0, f: 0, q: 100 },
    { id: 5, s: 12, f: 10, q: 20 },
    { id: 6, s: 0, f: 0, q: 0 }
  ]
};

// Dashboard data
// 1 - RC35 thermostat
// 2 - RC20 thermostat
// 3 - Buderus GB125 boiler
// 4 - Moduline 1000 thermostat
// 5 - MM10 mixer
// 6 - SM10 solar
// 7 - Nefit Trendline boiler
// 8 - Bosch Compress 7000i AW Heat Pump
// 9 - RC100H thermostat
// 10 - Thermostat RC310
// 11 - Ventilation
// 99 - Custom

const emsesp_devicedata_1 = {
  nodes: [
    {
      v: '22(816) 01.05.2023 13:07 (1 min)',
      u: 0,
      id: '00last error code'
    },
    {
      v: '05.05.2023 09:44',
      u: 0,
      id: '00date/time',
      c: 'datetime',
      h: '< NTP | dd.mm.yyyy-hh:mm:ss-day(0-6)-dst(0/1) >'
    },
    {
      v: -2.4,
      u: 2,
      id: '00internal temperature offset',
      c: 'intoffset',
      m: -5,
      x: 5,
      s: 0.1
    },
    {
      v: -11,
      u: 1,
      id: '00minimal external temperature',
      c: 'minexttemp',
      m: -30,
      x: 0,
      s: 1
    },
    {
      v: 29.5,
      u: 1,
      id: '00temperature sensor 1'
    },
    {
      v: 32.5,
      u: 1,
      id: '00temperature sensor 2'
    },
    {
      v: 'on',
      u: 0,
      id: '00damping outdoor temperature',
      c: 'damping',
      l: ['off', 'on']
    },
    {
      v: 13,
      u: 1,
      id: '00damped outdoor temperature'
    },
    {
      v: 'medium',
      u: 0,
      id: '00building type',
      c: 'building',
      l: ['light', 'medium', 'heavy']
    },
    {
      v: 'auto',
      u: 0,
      id: '00dhw mode',
      c: 'dhw/mode',
      l: ['off', 'on', 'auto']
    },
    {
      v: 'off',
      u: 0,
      id: '08dhw circulation pump mode',
      c: 'dhw/circmode',
      l: ['off', 'on', 'auto']
    },
    {
      v: 'std prog',
      u: 0,
      id: '00dhw program',
      c: 'dhw/progmode',
      l: ['std prog', 'own prog']
    },
    {
      v: 'std prog',
      u: 0,
      id: '00dhw circulation program',
      c: 'dhw/circprog',
      l: ['std prog', 'own prog']
    },
    {
      v: 'off',
      u: 0,
      id: '00dhw automatic disinfection',
      c: 'dhw/disinfecting',
      l: ['off', 'on']
    },
    {
      v: 'tu',
      u: 0,
      id: '00dhw disinfection day',
      c: 'dhw/disinfectday',
      l: ['mo', 'tu', 'we', 'th', 'fr', 'sa', 'su', 'all']
    },
    {
      v: 1,
      u: 0,
      id: '00dhw disinfection hour',
      c: 'dhw/disinfecthour',
      m: 0,
      x: 23,
      s: 1
    },
    {
      v: 60,
      u: 1,
      id: '00dhw maximmu temperature',
      c: 'dhw/maxtemp',
      m: 60,
      x: 80,
      s: 1
    },
    {
      v: 'on',
      u: 0,
      id: '00dhw one time key function',
      c: 'dhw/onetimekey',
      l: ['off', 'on']
    },
    {
      v: '01.01.2000-01.01.2000',
      u: 0,
      id: '00dhw holiday dates',
      c: 'dhw/holidays',
      h: 'dd.mm.yyyy-dd.mm.yyyy'
    },
    {
      v: '01.01.2019-12.01.2019',
      u: 0,
      id: '00dhw vacation dates',
      c: 'dhw/vacations',
      h: 'dd.mm.yyyy-dd.mm.yyyy'
    },
    {
      v: 21,
      u: 1,
      id: '00hc2 selected room temperature',
      c: 'hc2/seltemp',
      m: 0,
      x: 30,
      s: 0.5
    },
    {
      v: 'auto',
      u: 0,
      id: '00hc2 mode',
      c: 'hc2/mode',
      l: ['night', 'day', 'auto']
    },
    {
      v: 'day',
      u: 0,
      id: '00hc2 mode type'
    },
    {
      v: 21,
      u: 1,
      id: '00hc2 day temperature',
      c: 'hc2/daytemp',
      m: 5,
      x: 30,
      s: 0.5
    },
    {
      v: 17,
      u: 1,
      id: '00hc2 night temperature',
      c: 'hc2/nighttemp',
      m: 5,
      x: 30,
      s: 0.5
    },
    {
      v: 58,
      u: 1,
      id: '00hc2 design temperature',
      c: 'hc2/designtemp',
      m: 30,
      x: 90,
      s: 1
    },
    {
      v: 0,
      u: 2,
      id: '00hc2 offset temperature',
      c: 'hc2/offsettemp',
      m: -5,
      x: 5,
      s: 0.5
    },
    {
      v: 15,
      u: 1,
      id: '00hc2 holiday temperature',
      c: 'hc2/holidaytemp',
      m: 5,
      x: 30,
      s: 0.5
    },
    {
      v: 34,
      u: 1,
      id: '00hc2 target flow temperature'
    },
    {
      v: 17,
      u: 1,
      id: '00hc2 summer temperature',
      c: 'hc2/summertemp',
      m: 9,
      x: 25,
      s: 1
    },
    {
      v: 'winter',
      u: 0,
      id: '00hc2 summer mode'
    },
    {
      v: 'off',
      u: 0,
      id: '00hc2 holiday mode'
    },
    {
      v: -10,
      u: 1,
      id: '00hc2 nofrost temperature',
      c: 'hc2/nofrosttemp',
      m: -20,
      x: 10,
      s: 1
    },
    {
      v: 'outdoor',
      u: 0,
      id: '00hc2 nofrost mode',
      c: 'hc2/nofrostmode',
      l: ['off', 'outdoor', 'room']
    },
    {
      v: 0,
      u: 2,
      id: '00hc2 room influence',
      c: 'hc2/roominfluence',
      m: 0,
      x: 10,
      s: 1
    },
    {
      v: 15,
      u: 1,
      id: '00hc2 min flow temperature',
      c: 'hc2/minflowtemp',
      m: 5,
      x: 70,
      s: 1
    },
    {
      v: 85,
      u: 1,
      id: '00hc2 max flow temperature',
      c: 'hc2/maxflowtemp',
      m: 30,
      x: 90,
      s: 1
    },
    {
      v: 0,
      u: 2,
      id: '00hc2 flow temperature offset for mixer',
      c: 'hc2/flowtempoffset',
      m: 0,
      x: 20,
      s: 1
    },
    {
      v: 'radiator',
      u: 0,
      id: '00hc2 heating type',
      c: 'hc2/heatingtype',
      l: ['off', 'radiator', 'convector', 'floor']
    },
    {
      v: 'outdoor',
      u: 0,
      id: '00hc2 reduce mode',
      c: 'hc2/reducemode',
      l: ['nofrost', 'reduce', 'room', 'outdoor']
    },
    {
      v: 'outdoor',
      u: 0,
      id: '00hc2 control mode',
      c: 'hc2/controlmode',
      l: ['outdoor', 'room']
    },
    {
      v: 'RC3x',
      u: 0,
      id: '00hc2 control device',
      c: 'hc2/control',
      l: ['off', 'RC20', 'RC3x']
    },
    {
      v: '01.01.2000-01.01.2000',
      u: 0,
      id: '00hc2 holiday dates',
      c: 'hc2/holidays',
      h: 'dd.mm.yyyy-dd.mm.yyyy'
    },
    {
      v: '01.01.2020-12.01.2020',
      u: 0,
      id: '00hc2 vacation dates',
      c: 'hc2/vacations',
      h: 'dd.mm.yyyy-dd.mm.yyyy'
    },
    {
      v: 'own 1',
      u: 0,
      id: '00hc2 program',
      c: 'hc2/program',
      l: [
        'own 1',
        'family',
        'morning',
        'evening',
        'am',
        'pm',
        'midday',
        'singles',
        'seniors',
        'new',
        'own 2'
      ]
    },
    {
      v: 0,
      u: 7,
      id: '00hc2 pause time',
      c: 'hc2/pause',
      m: 0,
      x: 99,
      s: 1
    },
    {
      v: 0,
      u: 7,
      id: '00hc2 party time',
      c: 'hc2/party',
      m: 0,
      x: 99,
      s: 1
    },
    {
      v: 0,
      u: 1,
      id: '00hc2 temporary set temperature automode',
      c: 'hc2/tempautotemp',
      m: 0,
      x: 30,
      s: 0.5
    },
    {
      v: -20,
      u: 1,
      id: '00hc2 no reduce below temperature',
      c: 'hc2/noreducetemp',
      m: -30,
      x: 10,
      s: 1
    },
    {
      v: 8,
      u: 1,
      id: '00hc2 off/reduce switch temperature',
      c: 'hc2/reducetemp',
      m: -20,
      x: 10,
      s: 1
    },
    {
      v: 5,
      u: 1,
      id: '00hc2 vacations off/reduce switch temperature',
      c: 'hc2/vacreducetemp',
      m: -20,
      x: 10,
      s: 1
    },
    {
      v: 'outdoor',
      u: 0,
      id: '00hc2 vacations reduce mode',
      c: 'hc2/vacreducemode',
      l: ['nofrost', 'reduce', 'room', 'outdoor']
    },
    {
      v: 'off',
      u: 0,
      id: '00hc2 dhw priority',
      c: 'hc2/wwprio',
      l: ['off', 'on']
    },
    {
      v: '00 mo 05:50 on',
      u: 0,
      id: '00hc2 own1 program switchtime',
      c: 'hc2/switchtime1',
      h: '<nn> [ not_set | day hh:mm on|off ]'
    },
    {
      v: '00 mo 06:30 on',
      u: 0,
      id: '00hc2 own2 program switchtime',
      c: 'hc2/switchtime2',
      h: '<nn> [ not_set | day hh:mm on|off ]'
    }
  ]
};

const emsesp_devicedata_2 = {
  nodes: [
    {
      v: '(0)',
      u: 0,
      id: '08my custom error code'
    },
    {
      v: '14:54:39 06/06/2021',
      u: 0,
      id: '00date/time'
    },
    {
      v: 18.2,
      u: 1,
      id: '08Chosen Room Temperature',
      c: 'hc1/seltemp',
      m: 5,
      x: 52,
      s: 0.5
    },
    {
      v: 22.6,
      u: 1,
      id: '08hc1 current room temperature'
    },
    {
      v: 'auto',
      u: 0,
      id: '00hc1 mode',
      c: 'hc1/mode',
      l: ['off', 'manual', 'auto']
    }
  ]
};

const emsesp_devicedata_3 = {
  nodes: [
    {
      v: '',
      u: 0,
      id: '08reset',
      c: 'reset',
      l: ['-', 'maintenance', 'error']
    },
    {
      v: 34,
      u: 1,
      id: '08selected flow temperature',
      c: 'selflowtemp',
      m: 0,
      x: 90,
      s: 1
    },
    {
      v: 30.7,
      u: 1,
      id: '08current flow temperature'
    },
    {
      v: 176544,
      u: 0,
      id: '08burner starts'
    },
    {
      v: '6L(517) 18.01.2023 10:18 (0 min)',
      u: 0,
      id: '08last error code'
    },
    {
      v: '',
      u: 0,
      id: '00error code'
    },
    {
      v: 'off',
      u: 0,
      id: '00force heating off',
      c: 'heatingoff',
      l: ['off', 'on']
    },
    {
      v: 'off',
      u: 0,
      id: '00heating active'
    },
    {
      v: 'off',
      u: 0,
      id: '00tapwater active'
    },
    {
      v: 0,
      u: 3,
      id: '00heating pump modulation'
    },
    {
      v: 15,
      u: 1,
      id: '00outside temperature'
    },
    {
      v: 30.7,
      u: 1,
      id: '00actual boiler temperature'
    },
    {
      v: 29,
      u: 1,
      id: '00exhaust temperature'
    },
    {
      v: 'off',
      u: 0,
      id: '00gas'
    },
    {
      v: 'off',
      u: 0,
      id: '00gas stage 2'
    },
    {
      v: 0,
      u: 9,
      id: '00flame current'
    },
    {
      v: 'off',
      u: 0,
      id: '00heating pump'
    },
    {
      v: 'off',
      u: 0,
      id: '00fan'
    },
    {
      v: 'off',
      u: 0,
      id: '00ignition'
    },
    {
      v: 'off',
      u: 0,
      id: '00oil preheating'
    },
    {
      v: 'on',
      u: 0,
      id: '00heating activated',
      c: 'heatingactivated',
      l: ['off', 'on']
    },
    {
      v: 90,
      u: 1,
      id: '00heating temperature',
      c: 'heatingtemp',
      m: 0,
      x: 90,
      s: 1
    },
    {
      v: 100,
      u: 3,
      id: '00boiler pump max power',
      c: 'pumpmodmax',
      m: 0,
      x: 100,
      s: 1
    },
    {
      v: 100,
      u: 3,
      id: '00boiler pump min power',
      c: 'pumpmodmin',
      m: 0,
      x: 100,
      s: 1
    },
    {
      v: 'deltaP-2',
      u: 0,
      id: '00boiler pump mode',
      c: 'pumpmode',
      l: ['proportional', 'deltaP-1', 'deltaP-2', 'deltaP-3', 'deltaP-4']
    },
    {
      v: 'pressure3',
      u: 0,
      id: '00boiler pump characteristic',
      c: 'pumpcharacter',
      l: [
        'proportional',
        'pressure1',
        'pressure2',
        'pressure3',
        'pressure4',
        'pressure5',
        'pressure6'
      ]
    },
    {
      v: 6,
      u: 8,
      id: '00pump delay',
      c: 'pumpdelay',
      m: 0,
      x: 60,
      s: 1
    },
    {
      v: 15,
      u: 8,
      id: '00burner min period',
      c: 'burnminperiod',
      m: 0,
      x: 120,
      s: 1
    },
    {
      v: 0,
      u: 3,
      id: '00burner min power',
      c: 'burnminpower',
      m: 0,
      x: 100,
      s: 1
    },
    {
      v: 100,
      u: 3,
      id: '00burner power limit',
      c: 'burnpowerlimit',
      m: 0,
      x: 100,
      s: 1
    },
    {
      v: 100,
      u: 3,
      id: '00burner max power',
      c: 'burnmaxpower',
      m: 0,
      x: 254,
      s: 1
    },
    {
      v: -8,
      u: 2,
      id: '00hysteresis on temperature',
      c: 'boilhyston',
      m: -20,
      x: 0,
      s: 1
    },
    {
      v: 15,
      u: 2,
      id: '00hysteresis off temperature',
      c: 'boilhystoff',
      m: 0,
      x: 20,
      s: 1
    },
    {
      v: -8,
      u: 2,
      id: '00hysteresis stage 2 on temperature',
      c: 'boil2hyston',
      m: -20,
      x: 0,
      s: 1
    },
    {
      v: 8,
      u: 2,
      id: '00hysteresis stage 2 off temperature',
      c: 'boil2hystoff',
      m: 0,
      x: 20,
      s: 1
    },
    {
      v: 34,
      u: 1,
      id: '00set flow temperature'
    },
    {
      v: 100,
      u: 3,
      id: '00burner set power'
    },
    {
      v: 100,
      u: 3,
      id: '00burner selected max power',
      c: 'selburnpow',
      m: 0,
      x: 254,
      s: 1
    },
    {
      v: 0,
      u: 3,
      id: '00burner current power'
    },
    {
      v: 822273,
      u: 8,
      id: '00total burner operating time'
    },
    {
      v: 0,
      u: 8,
      id: '00burner stage 2 operating time'
    },
    {
      v: 787124,
      u: 8,
      id: '00total heat operating time'
    },
    {
      v: 173700,
      u: 0,
      id: '00burner starts heating'
    },
    {
      v: 5495341,
      u: 8,
      id: '00total UBA operating time'
    },
    {
      v: '0Y',
      u: 0,
      id: '00service code'
    },
    {
      v: 0,
      u: 0,
      id: '00service code number'
    },
    {
      v: 'H00',
      u: 0,
      id: '00maintenance message'
    },
    {
      v: 'date',
      u: 0,
      id: '00maintenance scheduled',
      c: 'maintenance',
      l: ['off', 'time', 'date', 'manual']
    },
    {
      v: 6000,
      u: 7,
      id: '00time to next maintenance',
      c: 'maintenancetime',
      m: 0,
      x: 31999,
      s: 1
    },
    {
      v: '30.06.2023',
      u: 0,
      id: '00next maintenance date',
      c: 'maintenancedate',
      h: 'dd.mm.yyyy'
    },
    {
      v: 46,
      u: 1,
      id: '08dhw set temperature'
    },
    {
      v: 47,
      u: 1,
      id: '00dhw selected temperature',
      c: 'dhw/seltemp',
      m: 0,
      x: 254,
      s: 1
    },
    {
      v: 'buffer',
      u: 0,
      id: '00dhw type'
    },
    {
      v: 'hot',
      u: 0,
      id: '08dhw comfort',
      c: 'dhw/comfort',
      l: ['hot', 'eco', 'intelligent']
    },
    {
      v: 40,
      u: 2,
      id: '00dhw flow temperature offset',
      c: 'dhw/flowtempoffset',
      m: 0,
      x: 100,
      s: 1
    },
    {
      v: 'on',
      u: 0,
      id: '00dhw circulation pump available',
      c: 'dhw/circpump',
      l: ['off', 'on']
    },
    {
      v: 'chargepump',
      u: 0,
      id: '00dhw charging type'
    },
    {
      v: -5,
      u: 2,
      id: '00dhw hysteresis on temperature',
      c: 'dhw/hyston',
      m: -126,
      x: 126,
      s: 1
    },
    {
      v: -1,
      u: 2,
      id: '00dhw hysteresis off temperature',
      c: 'dhw/hystoff',
      m: -126,
      x: 126,
      s: 1
    },
    {
      v: 70,
      u: 1,
      id: '00dhw disinfection temperature',
      c: 'dhw/disinfectiontemp',
      m: 0,
      x: 254,
      s: 1
    },
    {
      v: 'continuous',
      u: 0,
      id: '00dhw circulation pump mode',
      c: 'dhw/circmode',
      l: [
        'off',
        '1x3min',
        '2x3min',
        '3x3min',
        '4x3min',
        '5x3min',
        '6x3min',
        'continuous'
      ]
    },
    {
      v: 'off',
      u: 0,
      id: '00dhw circulation active',
      c: 'dhw/circ',
      l: ['off', 'on']
    },
    {
      v: 60.7,
      u: 1,
      id: '00dhw current intern temperature'
    },
    {
      v: 0,
      u: 4,
      id: '00dhw current tap water flow'
    },
    {
      v: 60.7,
      u: 1,
      id: '00dhw storage intern temperature'
    },
    {
      v: 'on',
      u: 0,
      id: '00dhw activated',
      c: 'dhw/activated',
      l: ['off', 'on']
    },
    {
      v: 'off',
      u: 0,
      id: '00dhw one time charging',
      c: 'dhw/onetime',
      l: ['off', 'on']
    },
    {
      v: 'off',
      u: 0,
      id: '00dhw disinfecting',
      c: 'dhw/disinfecting',
      l: ['off', 'on']
    },
    {
      v: 'off',
      u: 0,
      id: '00dhw charging'
    },
    {
      v: 'off',
      u: 0,
      id: '00dhw recharging'
    },
    {
      v: 'on',
      u: 0,
      id: '00dhw temperature ok'
    },
    {
      v: 'off',
      u: 0,
      id: '00dhw active'
    },
    {
      v: 'off',
      u: 0,
      id: '00dhw 3-way valve active'
    },
    {
      v: 0,
      u: 3,
      id: '00dhw set pump power'
    },
    {
      v: 6976,
      u: 0,
      id: '00dhw starts'
    },
    {
      v: 80644,
      u: 8,
      id: '00dhw active time'
    }
  ]
};

const emsesp_devicedata_4 = {
  nodes: [
    {
      v: 16,
      u: 1,
      id: '08hc2 selected room temperature',
      c: 'hc2/seltemp'
    },
    {
      v: 18.6,
      u: 1,
      id: '02hc2 current room temperature',
      c: ''
    },
    {
      v: 'off',
      u: 0,
      id: '03hc2 mode',
      c: 'hc2/mode',
      l: ['off', 'on', 'auto']
    }
  ]
};

const emsesp_devicedata_5 = {
  nodes: [
    {
      v: 30,
      u: 1,
      id: '00hc2 flow temperature (TC1)'
    },
    {
      v: 100,
      u: 3,
      id: '00hc2 mixing valve actuator (VC1)'
    },
    {
      v: 34,
      u: 1,
      id: '00hc2 setpoint flow temperature',
      c: 'hc2/flowsettemp',
      m: 0,
      x: 254,
      s: 1
    },
    {
      v: 'off',
      u: 0,
      id: '00hc2 pump status (PC1)',
      c: 'hc2/pumpstatus',
      l: ['off', 'on']
    },
    {
      v: 'on',
      u: 0,
      id: '00hc2 activated',
      c: 'hc2/activated',
      l: ['off', 'on']
    },
    {
      v: 120,
      u: 14,
      id: '00hc2 time to set valve',
      c: 'hc2/valvesettime',
      m: 10,
      x: 120,
      s: 10
    }
  ]
};

const emsesp_devicedata_6 = {
  nodes: [
    {
      v: 43.9,
      u: 1,
      id: '00collector temperature (TS1)'
    },
    {
      v: 28.3,
      u: 1,
      id: '00cylinder bottom temperature (TS2)'
    },
    {
      v: 'on',
      u: 0,
      id: '00pump (PS1)'
    },
    {
      v: 181884,
      u: 8,
      id: '00pump working time'
    },
    {
      v: 90,
      u: 1,
      id: '00maximum cylinder temperature',
      c: 'cylmaxtemp',
      m: 0,
      x: 254,
      s: 1
    },
    {
      v: 'off',
      u: 0,
      id: '00collector shutdown'
    },
    {
      v: 'off',
      u: 0,
      id: '00cyl heated'
    },
    {
      v: 32,
      u: 3,
      id: '00pump modulation (PS1)'
    },
    {
      v: 30,
      u: 3,
      id: '00minimum pump modulation',
      c: 'pumpminmod',
      m: 0,
      x: 100,
      s: 1
    },
    {
      v: 10,
      u: 2,
      id: '00pump turn on difference',
      c: 'turnondiff',
      m: 0,
      x: 254,
      s: 1
    },
    {
      v: 5,
      u: 2,
      id: '00pump turn off difference',
      c: 'turnoffdiff',
      m: 0,
      x: 254,
      s: 1
    },
    {
      v: 899,
      u: 12,
      id: '00actual solar power'
    },
    {
      v: 12,
      u: 5,
      id: '00total energy today'
    },
    {
      v: 1840,
      u: 5,
      id: '00total energy'
    },
    {
      v: 94,
      u: 6,
      id: '00energy last hour'
    },
    {
      v: 3,
      u: 4,
      id: '00maximum solar flow',
      c: 'maxflow',
      m: 0,
      x: 25,
      s: 0.1
    },
    {
      v: 37,
      u: 1,
      id: '00dhw minimum temperature',
      c: 'dhwmintemp',
      m: 0,
      x: 254,
      s: 1
    },
    {
      v: 'on',
      u: 0,
      id: '00solarmodule enabled',
      c: 'solarenabled',
      l: ['off', 'on']
    },
    {
      v: 11,
      u: 0,
      id: '00unknown setting 3',
      c: 'setting3',
      m: 0,
      x: 254,
      s: 1
    },
    {
      v: 2,
      u: 0,
      id: '00unknown setting 4',
      c: 'setting4',
      m: 0,
      x: 254,
      s: 1
    },
    {
      v: 0,
      u: 0,
      id: '00unknown datafield 11'
    },
    {
      v: 1,
      u: 0,
      id: '00unknown datafield 12'
    },
    {
      v: 0,
      u: 0,
      id: '00unknown datafield 1'
    },
    {
      v: 0,
      u: 0,
      id: '00unknown datafield 0'
    }
  ]
};

const emsesp_devicedata_7 = {
  nodes: [
    { v: '', u: 0, id: '08reset', c: 'reset', l: ['-', 'maintenance', 'error'] },
    { v: 'off', u: 0, id: '08heating active' },
    { v: 'off', u: 0, id: '04tapwater active' },
    { v: 5, u: 1, id: '04selected flow temperature', c: 'selflowtemp' },
    { v: 0, u: 3, id: '0Eburner selected max power', c: 'selburnpow' },
    { v: 0, u: 3, id: '00heating pump modulation' },
    { v: 53.4, u: 1, id: '00current flow temperature' },
    { v: 52.7, u: 1, id: '00return temperature' },
    { v: 1.3, u: 10, id: '00system pressure' },
    { v: 54.9, u: 1, id: '00actual boiler temperature' },
    { v: 'off', u: 0, id: '00gas' },
    { v: 'off', u: 0, id: '00gas stage 2' },
    { v: 0, u: 9, id: '00flame current' },
    { v: 'off', u: 0, id: '00heating pump' },
    { v: 'off', u: 0, id: '00fan' },
    { v: 'off', u: 0, id: '00ignition' },
    { v: 'off', u: 0, id: '00oil preheating' },
    {
      v: 'on',
      u: 0,
      id: '00heating activated',
      c: 'heatingactivated',
      l: ['off', 'on']
    },
    { v: 80, u: 1, id: '00heating temperature', c: 'heatingtemp' },
    { v: 70, u: 3, id: '00burner pump max power', c: 'pumpmodmax' },
    { v: 30, u: 3, id: '00burner pump min power', c: 'pumpmodmin' },
    { v: 1, u: 8, id: '00pump delay', c: 'pumpdelay' },
    { v: 10, u: 8, id: '00burner min period', c: 'burnminperiod' },
    { v: 0, u: 3, id: '00burner min power', c: 'burnminpower' },
    { v: 100, u: 3, id: '00burner power limit', c: 'burnpowerlimit' },
    { v: 50, u: 3, id: '00burner max power', c: 'burnmaxpower' },
    { v: -6, u: 2, id: '00hysteresis on temperature', c: 'boilhyston' },
    { v: 6, u: 2, id: '00hysteresis off temperature', c: 'boilhystoff' },
    { v: 0, u: 1, id: '00set flow temperature' },
    { v: 0, u: 3, id: '00burner set power' },
    { v: 0, u: 3, id: '00burner current power' },
    { v: 326323, u: 0, id: '00burner starts' },
    { v: 553437, u: 8, id: '00total burner operating time' },
    { v: 451286, u: 8, id: '00total heat operating time' },
    { v: 4672173, u: 8, id: '00total UBA operating time' },
    { v: '1C(210) 06.06.2020 12:07 (0 min)', u: 0, id: '00last error code' },
    { v: '0H', u: 0, id: '00service code' },
    { v: 203, u: 0, id: '00service code number' },
    { v: 'H00', u: 0, id: '00maintenance message' },
    {
      v: 'manual',
      u: 0,
      id: '00maintenance scheduled',
      c: 'maintenance',
      l: ['off', 'time', 'date', 'manual']
    },
    { v: 6000, u: 7, id: '00time to next maintenance', c: 'maintenancetime' },
    {
      v: '01.01.2012',
      u: 0,
      id: '00next maintenance date',
      c: 'maintenancedate',
      h: 'dd.mm.yyyy'
    },
    {
      v: 'on',
      u: 0,
      id: '00dhw turn on/off',
      c: 'dhw/tapactivated',
      l: ['off', 'on']
    },
    { v: 62, u: 1, id: '00dhw set temperature' },
    { v: 60, u: 1, id: '00dhw selected temperature', c: 'dhw/seltemp' },
    { v: 'flow', u: 0, id: '00dhw type' },
    {
      v: 'hot',
      u: 0,
      id: '00dhw comfort',
      c: 'dhw/comfort',
      l: ['hot', 'eco', 'intelligent']
    },
    { v: 40, u: 2, id: '00dhw flow temperature offset', c: 'dhw/flowtempoffset' },
    { v: 100, u: 3, id: '00dhw max power', c: 'dhw/maxpower' },
    {
      v: 'off',
      u: 0,
      id: '00dhw circulation pump available',
      c: 'dhw/circpump',
      l: ['off', 'on']
    },
    { v: '3-way valve', u: 0, id: '00dhw charging type' },
    { v: -5, u: 2, id: '00dhw hysteresis on temperature', c: 'dhw/hyston' },
    { v: 0, u: 2, id: '00dhw hysteresis off temperature', c: 'dhw/hystoff' },
    { v: 70, u: 1, id: '00dhw disinfection temperature', c: 'dhw/disinfectiontemp' },
    {
      v: 'off',
      u: 0,
      id: '00dhw circulation pump mode',
      c: 'dhw/circmode',
      l: [
        'off',
        '1x3min',
        '2x3min',
        '3x3min',
        '4x3min',
        '5x3min',
        '6x3min',
        'continuous'
      ]
    },
    {
      v: 'off',
      u: 0,
      id: '00dhw circulation active',
      c: 'dhw/circ',
      l: ['off', 'on']
    },
    { v: 47.3, u: 1, id: '00dhw current intern temperature' },
    { v: 0, u: 4, id: '00dhw current tap water flow' },
    { v: 47.3, u: 1, id: '00dhw storage intern temperature' },
    { v: 'on', u: 0, id: '00dhw activated', c: 'dhw/activated', l: ['off', 'on'] },
    {
      v: 'off',
      u: 0,
      id: '00dhw one time charging',
      c: 'dhw/onetime',
      l: ['off', 'on']
    },
    {
      v: 'off',
      u: 0,
      id: '00dhw disinfecting',
      c: 'dhw/disinfecting',
      l: ['off', 'on']
    },
    { v: 'off', u: 0, id: '00dhw charging' },
    { v: 'off', u: 0, id: '00dhw recharging' },
    { v: 'on', u: 0, id: '00dhw temperature ok' },
    { v: 'off', u: 0, id: '00dhw active' },
    { v: 'on', u: 0, id: '00dhw 3way valve active' },
    { v: 0, u: 3, id: '00dhw set pump power' },
    { v: 288768, u: 0, id: '00dhw starts' },
    { v: 102151, u: 8, id: '00dhw active time' }
  ]
};

const emsesp_devicedata_8 = {
  nodes: [
    {
      v: '',
      u: 0,
      id: '00reset',
      c: 'reset',
      l: [
        '-',
        'maintenance',
        'error',
        'history',
        'message',
        'hp error',
        'burner starts',
        'factory'
      ]
    },
    {
      v: 'off',
      u: 0,
      id: '00force heating off',
      c: 'heatingoff',
      l: ['off', 'on']
    },
    {
      v: 'off',
      u: 0,
      id: '00heating active'
    },
    {
      v: 'off',
      u: 0,
      id: '00tapwater active'
    },
    {
      v: 19,
      u: 1,
      id: '00selected flow temperature',
      c: 'selflowtemp',
      m: 0,
      x: 90,
      s: '1'
    },
    {
      v: 0,
      u: 3,
      id: '00heating pump modulation'
    },
    {
      v: 4.29,
      u: 1,
      id: '00outside temperature'
    },
    {
      v: 18.7,
      u: 1,
      id: '00current flow temperature'
    },
    {
      v: 21.39,
      u: 1,
      id: '00return temperature'
    },
    {
      v: 18.7,
      u: 1,
      id: '00low loss header'
    },
    {
      v: 'on',
      u: 0,
      id: '00heating activated',
      c: 'heatingactivated',
      l: ['off', 'on']
    },
    {
      v: 85,
      u: 1,
      id: '00heating temperature',
      c: 'heatingtemp',
      m: 0,
      x: 90,
      s: '1'
    },
    {
      v: 'on',
      u: 0,
      id: '00heating pump'
    },
    {
      v: 44,
      u: 3,
      id: '00burner selected max power',
      c: 'selburnpow',
      m: 0,
      x: 254,
      s: '1'
    },
    {
      v: 45,
      u: 3,
      id: '00burner current power'
    },
    {
      v: 0,
      u: 0,
      id: '00burner starts'
    },
    {
      v: 0,
      u: 8,
      id: '00total burner operating time'
    },
    {
      v: 0,
      u: 8,
      id: '00burner stage 2 operating time'
    },
    {
      v: 0,
      u: 8,
      id: '00total heat operating time'
    },
    {
      v: 0,
      u: 0,
      id: '00burner starts heating'
    },
    {
      v: 764598,
      u: 8,
      id: '00total UBA operating time'
    },
    {
      v: 'A01(5453) 01.06.2023 09:23 - 01.06.2023 09:31',
      u: 0,
      id: '00last error code'
    },
    {
      v: ' 0H',
      u: 0,
      id: '00service code'
    },
    {
      v: 203,
      u: 0,
      id: '00service code number'
    },
    {
      v: 'off',
      u: 0,
      id: '00emergency operation',
      c: 'emergencyops',
      l: ['off', 'on']
    },
    {
      v: 0,
      u: 1,
      id: '00emergency temperature',
      c: 'emergencytemp',
      m: 0,
      x: 70,
      s: '1'
    },
    {
      v: 763575,
      u: 8,
      id: '00heatpump total uptime'
    },
    {
      v: 309983,
      u: 8,
      id: '00total operating time heat'
    },
    {
      v: 203673,
      u: 8,
      id: '00operating time compressor heating'
    },
    {
      v: 29682,
      u: 8,
      id: '00operating time compressor cooling'
    },
    {
      v: 76627,
      u: 8,
      id: '00dhw operating time compressor'
    },
    {
      v: 0,
      u: 8,
      id: '00operating time compressor pool'
    },
    {
      v: 2054,
      u: 0,
      id: '00total compressor control starts'
    },
    {
      v: 1287,
      u: 0,
      id: '00heating control starts'
    },
    {
      v: 160,
      u: 0,
      id: '00cooling control starts'
    },
    {
      v: 607,
      u: 0,
      id: '00dhw control starts2'
    },
    {
      v: 0,
      u: 0,
      id: '00pool control starts'
    },
    {
      v: 5368,
      u: 5,
      id: '00total energy consumption'
    },
    {
      v: 5336,
      u: 5,
      id: '00total energy consumption compressor'
    },
    {
      v: 2977,
      u: 5,
      id: '00energy consumption compressor heating'
    },
    {
      v: 2047,
      u: 5,
      id: '00dhw energy consumption compressor'
    },
    {
      v: 295,
      u: 5,
      id: '00energy consumption compressor cooling'
    },
    {
      v: 0,
      u: 5,
      id: '00energy consumption compressor pool'
    },
    {
      v: 32,
      u: 5,
      id: '00total aux elec. heater energy consumption'
    },
    {
      v: 0,
      u: 5,
      id: '00aux elec. heater energy consumption heating'
    },
    {
      v: 32,
      u: 5,
      id: '00dhw aux elec. heater energy consumption'
    },
    {
      v: 0,
      u: 5,
      id: '00aux elec. heater energy consumption pool'
    },
    {
      v: 19052,
      u: 5,
      id: '00total energy supplied'
    },
    {
      v: 11053,
      u: 5,
      id: '00total energy supplied heating'
    },
    {
      v: 5978,
      u: 5,
      id: '00dhw total energy warm supplied'
    },
    {
      v: 2019,
      u: 5,
      id: '00total energy supplied cooling'
    },
    {
      v: 0,
      u: 5,
      id: '00total energy supplied pool'
    },
    // hybrid demo: gas boiler side, so the Energy card shows the Gas tab
    {
      v: 8420.5,
      u: 5,
      id: '00gas meter heating'
    },
    {
      v: 2310.2,
      u: 5,
      id: '00dhw gas meter'
    },
    {
      v: 4.5,
      u: 11,
      id: '00compressor power output'
    },
    {
      v: 1250,
      u: 12,
      id: '00compressor current power'
    },
    {
      v: 100,
      u: 3,
      id: '00compressor max power',
      c: 'hpmaxpower',
      m: 0,
      x: 100,
      s: '1'
    },
    {
      v: 'on',
      u: 0,
      id: '00hp compressor'
    },
    {
      v: 'heating',
      n: 1,
      u: 0,
      id: '00compressor activity'
    },
    {
      v: 0,
      u: 3,
      id: '00brine pump speed'
    },
    {
      v: 'off',
      u: 0,
      id: '00switch valve'
    },
    {
      v: 45,
      u: 3,
      id: '00compressor speed'
    },
    {
      v: 62,
      u: 3,
      id: '00fan speed'
    },
    {
      v: 33,
      u: 3,
      id: '00circulation pump speed'
    },
    {
      v: 0,
      u: 1,
      id: '00brine in/evaporator'
    },
    {
      v: 0,
      u: 1,
      id: '00brine out/condenser'
    },
    {
      v: 30.1,
      u: 1,
      id: '00heat carrier return (TC0)'
    },
    {
      v: 35.4,
      u: 1,
      id: '00heat carrier forward (TC1)'
    },
    {
      v: 18,
      u: 1,
      id: '00condenser temperature (TC3)'
    },
    {
      v: 51.59,
      u: 1,
      id: '00compressor temperature (TR1)'
    },
    {
      v: 14.6,
      u: 1,
      id: '00refrigerant temperature liquid side (condenser output) (TR3)'
    },
    {
      v: 37,
      u: 1,
      id: '00evaporator inlet temperature (TR4)'
    },
    {
      v: 20.2,
      u: 1,
      id: '00compressor inlet temperature (TR5)'
    },
    {
      v: 54.59,
      u: 1,
      id: '00compressor outlet temperature (TR6)'
    },
    {
      v: 29.6,
      u: 1,
      id: '00air inlet temperature (TL2)'
    },
    {
      v: 13.89,
      u: 1,
      id: '00low pressure side temperature (PL1)'
    },
    {
      v: 37.79,
      u: 1,
      id: '00high pressure side temperature (PH1)'
    },
    {
      v: 25.6,
      u: 1,
      id: '00drain pan temp (TA4)'
    },
    {
      v: 58.5,
      u: 1,
      id: '00reservoir temp (TW1)'
    },
    {
      v: 28,
      u: 1,
      id: '00pool set temperature',
      c: 'poolsettemp',
      m: 0,
      x: 127,
      s: '0.5'
    },
    {
      v: 'cooling & defrost',
      u: 0,
      id: '004-way valve (VR4)'
    },
    {
      v: 'on',
      u: 0,
      id: '00input 1 state'
    },
    {
      // inv=0, pv bit set - live PV signal for the schematic
      v: '000000000100000',
      u: 0,
      id: '00input 1 options',
      c: 'hpin1opt',
      h: '<inv>[<evu1><evu2><evu3><comp><aux><cool><heat><dhw><pv>]'
    },
    {
      v: 'off',
      u: 0,
      id: '00input 2 state'
    },
    {
      v: '000000000000000',
      u: 0,
      id: '00input 2 options',
      c: 'hpin2opt',
      h: '<inv>[<evu1><evu2><evu3><comp><aux><cool><heat><dhw><pv>]'
    },
    {
      v: 'off',
      u: 0,
      id: '00input 3 state'
    },
    {
      v: '000000000000000',
      u: 0,
      id: '00input 3 options',
      c: 'hpin3opt',
      h: '<inv>[<evu1><evu2><evu3><comp><aux><cool><heat><dhw><pv>]'
    },
    {
      v: 'off',
      u: 0,
      id: '00input 4 state'
    },
    {
      v: '000000000000',
      u: 0,
      id: '00input 4 options',
      c: 'hpin4opt',
      h: '<inv>[<comp><aux><cool><heat><dhw><pv>]'
    },
    {
      v: '6 kW',
      u: 0,
      id: '00heat limit compressor',
      c: 'maxheatcomp',
      l: ['0 kW', '2 kW', '3 kW', '4 kW', '6 kW', '9 kW']
    },
    {
      v: '9 kW',
      u: 0,
      id: '00heat limit heating',
      c: 'maxheatheat',
      l: ['0 kW', '2 kW', '3 kW', '4 kW', '6 kW', '9 kW']
    },
    {
      v: '9 kW',
      u: 0,
      id: '00dhw heat limit',
      c: 'dhw/maxheat',
      l: ['0 kW', '2 kW', '3 kW', '4 kW', '6 kW', '9 kW']
    },
    {
      v: 'off',
      u: 0,
      id: '00defrost possible'
    },
    {
      v: 'off',
      u: 0,
      id: '00manual defrost',
      c: 'mandefrost',
      l: ['off', 'on']
    },
    {
      v: 'off',
      u: 0,
      id: '00cooling only with PV',
      c: 'pvcooling',
      l: ['off', 'on']
    },
    {
      v: 'off',
      u: 0,
      id: '00aux heater only',
      c: 'auxheateronly',
      l: ['off', 'on']
    },
    {
      v: 'off',
      u: 0,
      id: '00disable aux heater',
      c: 'auxheateroff',
      l: ['off', 'on']
    },
    {
      v: 'heating',
      n: 1,
      u: 0,
      id: '00aux heater status'
    },
    {
      v: 500,
      u: 21,
      id: '00aux heater on delay',
      c: 'auxheaterdelay',
      m: 10,
      x: 1000,
      s: '10'
    },
    {
      v: 0,
      u: 22,
      id: '00aux heater max limit',
      c: 'auxmaxlimit',
      m: 0,
      x: 10,
      s: '0.1'
    },
    {
      v: 0.1,
      u: 22,
      id: '00aux heater limit start',
      c: 'auxlimitstart',
      m: 0,
      x: 10,
      s: '0.1'
    },
    {
      v: 'eco',
      u: 0,
      id: '00aux heater mode',
      c: 'auxheatrmode',
      l: ['eco', 'comfort']
    },
    {
      v: 0,
      u: 21,
      id: '00on/off hyst heat',
      c: 'hphystheat',
      m: 0,
      x: 1500,
      s: '5'
    },
    {
      v: 0,
      u: 21,
      id: '00on/off hyst cool',
      c: 'hphystcool',
      m: 0,
      x: 1500,
      s: '5'
    },
    {
      v: 1125,
      u: 21,
      id: '00on/off hyst pool',
      c: 'hphystpool',
      m: 50,
      x: 1500,
      s: '5'
    },
    {
      v: 'auto',
      u: 0,
      id: '00silent mode',
      c: 'silentmode',
      l: ['off', 'auto', 'on']
    },
    {
      v: 1320,
      u: 8,
      id: '00silent mode from',
      c: 'silentfrom',
      m: 0,
      x: 3810,
      s: '15'
    },
    {
      v: 360,
      u: 8,
      id: '00silent mode to',
      c: 'silentto',
      m: 0,
      x: 3810,
      s: '15'
    },
    {
      v: -10,
      u: 1,
      id: '00min outside temp for silent mode',
      c: 'mintempsilent',
      m: -126,
      x: 126,
      s: '1'
    },
    {
      v: -5,
      u: 1,
      id: '00outside temp parallel mode',
      c: 'tempparmode',
      m: -126,
      x: 126,
      s: '1'
    },
    {
      v: 0,
      u: 3,
      id: '00aux heater mixing valve'
    },
    {
      v: 7,
      u: 22,
      id: '00temp diff TC3/TC0 heat',
      c: 'tempdiffheat',
      m: 2,
      x: 10,
      s: '0.1'
    },
    {
      v: 3,
      u: 22,
      id: '00temp diff TC3/TC0 cool',
      c: 'tempdiffcool',
      m: 2,
      x: 10,
      s: '0.1'
    },
    {
      v: 'off',
      u: 0,
      id: '00valve/pump cooling',
      c: 'vpcooling',
      l: ['off', 'on']
    },
    {
      v: 'off',
      u: 0,
      id: '00heating cable',
      c: 'heatcable',
      l: ['off', 'on']
    },
    {
      v: 'off',
      u: 0,
      id: '00VC0 valve',
      c: 'vc0valve',
      l: ['off', 'on']
    },
    {
      v: 'off',
      u: 0,
      id: '00primary heatpump',
      c: 'primepump',
      l: ['off', 'on']
    },
    {
      v: 0,
      u: 3,
      id: '00primary heatpump modulation',
      c: 'primepumpmod',
      m: 0,
      x: 100,
      s: '1'
    },
    {
      v: 'off',
      u: 0,
      id: '003-way valve',
      c: 'hp3way',
      l: ['off', 'on']
    },
    {
      v: 'off',
      u: 0,
      id: '00el. heater step 1',
      c: 'elheatstep1',
      l: ['off', 'on']
    },
    {
      v: 'off',
      u: 0,
      id: '00el. heater step 2',
      c: 'elheatstep2',
      l: ['off', 'on']
    },
    {
      v: 'off',
      u: 0,
      id: '00el. heater step 3',
      c: 'elheatstep3',
      l: ['off', 'on']
    },
    {
      v: 'off',
      u: 0,
      id: '00condensate reservoir heating (EA0)'
    },
    {
      v: 'auto',
      u: 0,
      id: '00primary heating pump mode',
      c: 'hppumpmode',
      l: ['auto', 'continuous']
    },
    {
      v: '',
      u: 0,
      id: '00shutdown',
      c: 'shutdown',
      l: ['off', 'on']
    },
    {
      v: 'on',
      u: 0,
      id: '00dhw alternating operation',
      c: 'dhw/alternatingop',
      l: ['off', 'on']
    },
    {
      v: 35,
      u: 8,
      id: '00dhw prioritise heating during dhw',
      c: 'dhw/altopprioheat',
      m: 20,
      x: 120,
      s: '1'
    },
    {
      v: 45,
      u: 8,
      id: '00dhw prioritise dhw during heating',
      c: 'dhw/altopprio',
      m: 30,
      x: 120,
      s: '1'
    },
    {
      v: 57,
      u: 1,
      id: '00dhw comfort switch off',
      c: 'dhw/comfoff',
      m: 15,
      x: 65,
      s: '1'
    },
    {
      v: 54,
      u: 1,
      id: '00dhw eco switch off',
      c: 'dhw/ecooff',
      m: 15,
      x: 65,
      s: '1'
    },
    {
      v: 50,
      u: 1,
      id: '00dhw eco+ switch off',
      c: 'dhw/ecoplusoff',
      m: 48,
      x: 63,
      s: '1'
    },
    {
      v: 'off',
      u: 0,
      id: '00dhw circulation pump available during dhw',
      c: 'dhw/hpcircpump',
      l: ['off', 'on']
    },
    {
      v: 54,
      u: 1,
      id: '00dhw set temperature'
    },
    {
      v: 45,
      u: 1,
      id: '00dhw selected temperature',
      c: 'dhw/seltemp',
      m: 0,
      x: 254,
      s: '1'
    },
    {
      v: 42,
      u: 1,
      id: '00dhw selected lower temperature',
      c: 'dhw/seltemplow',
      m: 0,
      x: 254,
      s: '1'
    },
    {
      v: 65,
      u: 1,
      id: '00dhw single charge temperature',
      c: 'dhw/seltempsingle',
      m: 0,
      x: 254,
      s: '1'
    },
    {
      v: 'high comfort',
      u: 0,
      id: '00dhw comfort mode',
      c: 'dhw/comfort1',
      l: ['high comfort', 'eco']
    },
    {
      v: 25,
      u: 2,
      id: '00dhw flow temperature offset',
      c: 'dhw/flowtempoffset',
      m: 0,
      x: 100,
      s: '1'
    },
    {
      v: 56,
      u: 1,
      id: '00dhw maximum temperature',
      c: 'dhw/maxtemp',
      m: 0,
      x: 80,
      s: '1'
    },
    {
      v: 'on',
      u: 0,
      id: '00dhw circulation pump available',
      c: 'dhw/circpump',
      l: ['off', 'on']
    },
    {
      v: -2,
      u: 2,
      id: '00dhw hysteresis on temperature',
      c: 'dhw/hyston',
      m: -126,
      x: 126,
      s: '1'
    },
    {
      v: 0,
      u: 2,
      id: '00dhw hysteresis off temperature',
      c: 'dhw/hystoff',
      m: -126,
      x: 126,
      s: '1'
    },
    {
      v: 65,
      u: 1,
      id: '00dhw disinfection temperature',
      c: 'dhw/disinfectiontemp',
      m: 60,
      x: 80,
      s: '1'
    },
    {
      v: '3x3min',
      u: 0,
      id: '00dhw circulation pump mode',
      c: 'dhw/circmode',
      l: [
        'off',
        '1x3min',
        '2x3min',
        '3x3min',
        '4x3min',
        '5x3min',
        '6x3min',
        'continuous'
      ]
    },
    {
      v: 'off',
      u: 0,
      id: '00dhw circulation active',
      c: 'dhw/circ',
      l: ['off', 'on']
    },
    {
      v: 58.7,
      u: 1,
      id: '00dhw current intern temperature'
    },
    {
      v: 58.5,
      u: 1,
      id: '00dhw current extern temperature'
    },
    {
      v: 0,
      u: 4,
      id: '00dhw current tap water flow'
    },
    {
      v: 'on',
      u: 0,
      id: '00dhw activated',
      c: 'dhw/activated',
      l: ['off', 'on']
    },
    {
      v: 'off',
      u: 0,
      id: '00dhw one time charging',
      c: 'dhw/onetime',
      l: ['off', 'on']
    },
    {
      v: 'off',
      u: 0,
      id: '00dhw disinfecting',
      c: 'dhw/disinfecting',
      l: ['off', 'on']
    },
    {
      v: 'off',
      u: 0,
      id: '00dhw charging'
    },
    {
      v: 'off',
      u: 0,
      id: '00dhw recharging'
    },
    {
      v: 'off',
      u: 0,
      id: '00dhw temperature ok'
    },
    {
      v: 'off',
      u: 0,
      id: '00dhw 3-way valve active'
    },
    {
      v: 0,
      u: 0,
      id: '00dhw starts'
    },
    {
      v: 0,
      u: 8,
      id: '00dhw active time'
    }
  ]
};

const emsesp_devicedata_9 = {
  nodes: [
    {
      v: 24,
      u: 1,
      id: '00hc1 room temperature from remote'
    },
    {
      v: 14,
      u: 1,
      id: '00hc1 dew point temperature'
    },
    {
      v: 46,
      u: 3,
      id: '00hc1 relative air humidity'
    },
    {
      v: 0,
      u: 2,
      id: '00hc1 internal temperature offset',
      c: 'hc1/intoffset',
      m: -12,
      x: 12,
      s: '0.1'
    }
  ]
};

// RC310 hc1 week program for the Dashboard schedule editor (one day shown at a time)
const hc1WeekPrograms: Record<string, string> = {
  mo: 'mo 06:00 comfort, 08:00 eco, 17:00 comfort, 22:00 eco',
  tu: 'tu 06:00 comfort, 08:00 eco, 17:00 comfort, 22:00 eco',
  we: 'we 06:00 comfort, 08:00 eco, 17:00 comfort, 22:00 eco',
  th: 'th 06:00 comfort, 08:00 eco, 17:00 comfort, 22:00 eco',
  fr: 'fr 06:00 comfort, 08:00 eco, 17:00 comfort, 22:00 eco',
  sa: 'sa 08:00 comfort, 22:00 eco',
  su: 'su 08:00 comfort, 22:00 eco'
};
// RC310 hot water and circulation: today's day, the same points as /rest/switchProgram?target=dhw|circ
const dhwDayProgram = (day: string) =>
  day === 'sa' || day === 'su'
    ? `${day} 07:00 on, 22:30 off`
    : `${day} 05:30 on, 08:00 off, 17:00 on, 22:00 off`;
const hc1WeekDay = () =>
  (['mo', 'tu', 'we', 'th', 'fr', 'sa', 'su'] as const)[
    (new Date().getDay() + 6) % 7
  ]!;

const applyHc1SwitchtimeWrite = (value: string) => {
  const v = value.trim();
  const dayOnly = /^(mo|tu|we|th|fr|sa|su)$/i.exec(v);
  const point = /^(mo|tu|we|th|fr|sa|su)\s+([0-5])\s+(\d{1,2}:\d{2})\s+(\S+)$/i.exec(
    v
  );
  const clear = /^(mo|tu|we|th|fr|sa|su)\s+([0-5])\s+not_set$/i.exec(v);
  const day = (dayOnly?.[1] || point?.[1] || clear?.[1] || '').toLowerCase();
  if (!day || !(day in hc1WeekPrograms)) return;
  if (point || clear) {
    // rebuild that day's list from a simple parse of the current string
    const cur = hc1WeekPrograms[day] ?? `${day} not_set`;
    const parts = cur
      .replace(new RegExp(`^${day}\\s*`), '')
      .split(/,\s*/)
      .filter(Boolean);
    const points = parts
      .map((p) => {
        const m = /^(\d{1,2}:\d{2})\s+(\S+)$/.exec(p.trim());
        return m ? { time: m[1]!, mode: m[2]! } : null;
      })
      .filter((p): p is { time: string; mode: string } => !!p);
    const idx = Number((point ?? clear)![2]);
    if (clear) {
      if (idx < points.length) points.splice(idx, 1);
    } else if (point) {
      const next = { time: point[3]!, mode: point[4]! };
      if (idx < points.length) points[idx] = next;
      else points.push(next);
    }
    points.sort((a, b) => a.time.localeCompare(b.time));
    hc1WeekPrograms[day] =
      points.length === 0
        ? `${day} not_set`
        : `${day} ${points.map((p) => `${p.time} ${p.mode}`).join(', ')}`;
  }
  const node = emsesp_devicedata_10.nodes.find((n) => n.c === 'hc1/switchtime');
  if (node) node.v = hc1WeekPrograms[day];
};

const emsesp_devicedata_10 = {
  nodes: [
    {
      v: '26.06.2024 14:49',
      u: 0,
      id: '00date/time',
      c: 'datetime',
      h: 'NTP | dd.mm.yyyy-hh:mm:ss-day(0-6)-dst(0/1)'
    },
    {
      v: 0,
      u: 2,
      id: '00internal temperature offset',
      c: 'intoffset',
      m: -12,
      x: 12,
      s: '0.1'
    },
    {
      v: 'off',
      u: 0,
      id: '00floor drying'
    },
    {
      v: 4.300000190734863,
      u: 1,
      id: '00damped outdoor temperature'
    },
    {
      v: 0,
      u: 1,
      id: '00floor drying temperature'
    },
    {
      v: 'heavy',
      u: 0,
      id: '00building type',
      c: 'building',
      l: ['light', 'medium', 'heavy']
    },
    {
      v: -12,
      u: 1,
      id: '00minimal external temperature',
      c: 'minexttemp',
      m: -126,
      x: 126,
      s: '1'
    },
    {
      v: 'off',
      u: 0,
      id: '00damping outdoor temperature',
      c: 'damping',
      l: ['off', 'on']
    },
    {
      v: 3.299999952316284,
      u: 0,
      id: '00energy cost ratio',
      c: 'energycostratio',
      m: 0,
      x: 20,
      s: '0.1'
    },
    {
      v: 'off',
      u: 0,
      id: '00enable raise dhw',
      c: 'pvenabledhw',
      l: ['off', 'on']
    },
    {
      v: 3,
      u: 22,
      id: '00raise heating with PV',
      c: 'pvraiseheat',
      m: 0,
      x: 5,
      s: '1'
    },
    {
      v: 0,
      u: 22,
      id: '00lower cooling with PV',
      c: 'pvlowercool',
      m: -5,
      x: 0,
      s: '1'
    },
    {
      v: 21,
      u: 1,
      id: '00hc1 selected room temperature',
      c: 'hc1/seltemp',
      m: 0,
      x: 30,
      s: '0.5'
    },
    {
      v: 24,
      u: 1,
      id: '00hc1 current room temperature'
    },
    {
      v: 'roomTemp',
      u: 0,
      id: '00hc1 mqtt discovery current room temperature'
    },
    {
      v: 'manual',
      u: 0,
      id: '00hc1 mode',
      c: 'hc1/mode',
      l: ['manual', 'auto']
    },
    {
      v: 'comfort',
      u: 0,
      id: '00hc1 mode type'
    },
    {
      v: 15,
      u: 1,
      id: '00hc1 eco temperature',
      c: 'hc1/ecotemp',
      m: 0,
      x: 127,
      s: '0.5'
    },
    {
      v: 22.5,
      u: 1,
      id: '00hc1 manual temperature',
      c: 'hc1/manualtemp',
      m: 0,
      x: 127,
      s: '0.5'
    },
    {
      v: 19,
      u: 1,
      id: '00hc1 comfort temperature',
      c: 'hc1/comforttemp',
      m: 0,
      x: 127,
      s: '0.5'
    },
    {
      v: 11,
      u: 1,
      id: '00hc1 summer temperature',
      c: 'hc1/summertemp',
      m: 10,
      x: 30,
      s: '1'
    },
    {
      v: 35,
      u: 1,
      id: '00hc1 design temperature',
      c: 'hc1/designtemp',
      m: 0,
      x: 254,
      s: '1'
    },
    {
      v: 0,
      u: 2,
      id: '00hc1 offset temperature',
      c: 'hc1/offsettemp',
      m: -126,
      x: 126,
      s: '1'
    },
    {
      v: 22,
      u: 1,
      id: '00hc1 min flow temperature',
      c: 'hc1/minflowtemp',
      m: 0,
      x: 254,
      s: '1'
    },
    {
      v: 60,
      u: 1,
      id: '00hc1 max flow temperature',
      c: 'hc1/maxflowtemp',
      m: 0,
      x: 254,
      s: '1'
    },
    {
      v: 0,
      u: 2,
      id: '00hc1 room influence',
      c: 'hc1/roominfluence',
      m: 0,
      x: 254,
      s: '1'
    },
    {
      v: 4,
      u: 0,
      id: '00hc1 room influence factor',
      c: 'hc1/roominflfactor',
      m: 0,
      x: 25,
      s: '0.1'
    },
    {
      v: 0,
      u: 2,
      id: '00hc1 current room influence'
    },
    {
      v: 'outdoor',
      u: 0,
      id: '00hc1 nofrost mode',
      c: 'hc1/nofrostmode',
      l: ['off', 'room', 'outdoor', 'room outdoor']
    },
    {
      v: 2,
      u: 1,
      id: '00hc1 nofrost temperature',
      c: 'hc1/nofrosttemp',
      m: -126,
      x: 126,
      s: '1'
    },
    {
      v: 29,
      u: 1,
      id: '00hc1 target flow temperature'
    },
    {
      v: 'floor',
      u: 0,
      id: '00hc1 heating type',
      c: 'hc1/heatingtype',
      l: ['off', 'radiator', 'convector', 'floor']
    },
    {
      v: 'auto',
      u: 0,
      id: '00hc1 heatpump operating mode',
      c: 'hc1/hpoperatingmode',
      l: ['off', 'auto', 'heating', 'cooling']
    },
    {
      v: 'cooling',
      u: 0,
      id: '00hc1 heatpump operating state'
    },
    {
      v: 'weather compensated',
      u: 0,
      id: '00hc1 control mode',
      c: 'hc1/controlmode',
      l: [
        'weather compensated',
        'outside basepoint',
        'n/a',
        'room',
        'power',
        'constant'
      ]
    },
    {
      v: 'prog 1',
      u: 0,
      id: '00hc1 program',
      c: 'hc1/program',
      l: ['prog 1', 'prog 2']
    },
    {
      v: 'level',
      u: 0,
      id: '00hc1 switch program mode',
      c: 'hc1/switchprogmode',
      l: ['level', 'absolute']
    },
    {
      // one day of the RC300 program; write "tu" to select another day (see hc1WeekPrograms)
      v: hc1WeekPrograms[hc1WeekDay()],
      u: 0,
      id: '00hc1 program switchtime',
      c: 'hc1/switchtime',
      h: '<day> | <day> <0-5> <hh:mm> <off|eco|eco+|comfort|on> | <day> <0-5> not_set'
    },
    {
      v: -1,
      u: 1,
      id: '00hc1 temporary set temperature automode',
      c: 'hc1/tempautotemp',
      m: -1,
      x: 30,
      s: '0.5'
    },
    {
      v: 21,
      u: 1,
      id: '00hc1 temporary set temperature from remote'
    },
    {
      v: 0,
      u: 3,
      id: '00hc1 fast heatup',
      c: 'hc1/fastheatup',
      m: 0,
      x: 100,
      s: '1'
    },
    {
      v: 'off',
      u: 0,
      id: '00hc1 switch-on optimization',
      c: 'hc1/switchonoptimization',
      l: ['off', 'on']
    },
    {
      v: 'reduce',
      u: 0,
      id: '00hc1 reduce mode',
      c: 'hc1/reducemode',
      l: ['outdoor', 'room', 'reduce']
    },
    {
      v: -31,
      u: 1,
      id: '00hc1 no reduce below temperature',
      c: 'hc1/noreducetemp',
      m: -126,
      x: 126,
      s: '1'
    },
    {
      v: 5,
      u: 1,
      id: '00hc1 off/reduce switch temperature',
      c: 'hc1/reducetemp',
      m: -126,
      x: 126,
      s: '1'
    },
    {
      v: 'off',
      u: 0,
      id: '00hc1 dhw priority',
      c: 'hc1/dhwprio',
      l: ['off', 'on']
    },
    {
      v: 'on',
      u: 0,
      id: '00hc1 cooling'
    },
    {
      v: 'heating&cooling',
      u: 0,
      id: '00hc1 HP Mode',
      c: 'hc1/hpmode',
      l: ['heating', 'cooling', 'heating&cooling']
    },
    {
      v: 5,
      u: 22,
      id: '00hc1 dew point offset',
      c: 'hc1/dewoffset',
      m: 2,
      x: 10,
      s: '1'
    },
    {
      v: 1,
      u: 22,
      id: '00hc1 room temp difference',
      c: 'hc1/roomtempdiff',
      m: 0,
      x: 254,
      s: '1'
    },
    {
      v: 11,
      u: 1,
      id: '00hc1 HP min. flow temp.',
      c: 'hc1/hpminflowtemp',
      m: 0,
      x: 254,
      s: '1'
    },
    {
      v: 'RC100H',
      u: 0,
      id: '00hc1 control device',
      c: 'hc1/control',
      l: ['RC310', 'RC200', 'RC100', 'RC100H', 'TC100']
    },
    {
      v: 1,
      u: 7,
      id: '00hc1 heat-on delay',
      c: 'hc1/heatondelay',
      m: 1,
      x: 48,
      s: '1'
    },
    {
      v: 1,
      u: 7,
      id: '00hc1 heat-off delay',
      c: 'hc1/heatoffdelay',
      m: 1,
      x: 48,
      s: '1'
    },
    {
      v: 1,
      u: 22,
      id: '00hc1 instant start',
      c: 'hc1/instantstart',
      m: 1,
      x: 10,
      s: '1'
    },
    {
      v: 'own prog',
      u: 0,
      id: '00dhw mode',
      c: 'dhw/mode',
      l: ['off', 'normal', 'comfort', 'auto', 'own prog', 'eco+']
    },
    {
      v: 'off',
      u: 0,
      id: '00dhw circulation pump mode',
      c: 'dhw/circmode',
      l: ['off', 'on', 'auto', 'own prog']
    },
    {
      v: dhwDayProgram(hc1WeekDay()),
      u: 0,
      id: '00dhw program switchtime',
      c: 'dhw/switchtime',
      h: '<day> | <day> <0-5> <hh:mm> <on|off> | <day> <0-5> not_set'
    },
    {
      v: dhwDayProgram(hc1WeekDay()),
      u: 0,
      id: '00dhw circulation program switchtime',
      c: 'dhw/circswitchtime',
      h: '<day> | <day> <0-5> <hh:mm> <on|off> | <day> <0-5> not_set'
    },
    {
      v: 15,
      u: 8,
      id: '00dhw charge duration',
      c: 'dhw/chargeduration',
      m: 0,
      x: 3810,
      s: '15'
    },
    {
      v: 'off',
      u: 0,
      id: '00dhw charge',
      c: 'dhw/charge',
      l: ['off', 'on']
    },
    {
      v: 0,
      u: 1,
      id: '08dhw extra'
    },
    {
      v: 'off',
      u: 0,
      id: '00dhw automatic disinfection',
      c: 'dhw/disinfecting',
      l: ['off', 'on']
    },
    {
      v: 'tu',
      u: 0,
      id: '00dhw disinfection day',
      c: 'dhw/disinfectday',
      l: ['mo', 'tu', 'we', 'th', 'fr', 'sa', 'su', 'all']
    },
    {
      v: 120,
      u: 8,
      id: '00dhw disinfection time',
      c: 'dhw/disinfecttime',
      m: 0,
      x: 1431,
      s: '15'
    },
    {
      v: 'off',
      u: 0,
      id: '00dhw daily heating',
      c: 'dhw/dailyheating',
      l: ['off', 'on']
    },
    {
      v: 120,
      u: 8,
      id: '00dhw daily heating time',
      c: 'dhw/dailyheattime',
      m: 0,
      x: 1431,
      s: '15'
    },
    {
      v: false,
      u: 0,
      id: '00absent',
      c: 'absent'
    },
    {
      v: '24.12.2026-02.01.2027',
      u: 0,
      id: '00vacation dates 1',
      c: 'vacations1',
      h: 'dd.mm.yyyy-dd.mm.yyyy'
    },
    {
      v: '01.01.2000-01.01.2000',
      u: 0,
      id: '00vacation dates 2',
      c: 'vacations2',
      h: 'dd.mm.yyyy-dd.mm.yyyy'
    },
    {
      v: '01.01.2000-01.01.2000',
      u: 0,
      id: '00vacation dates 3',
      c: 'vacations3',
      h: 'dd.mm.yyyy-dd.mm.yyyy'
    },
    {
      v: '01.01.2000-01.01.2000',
      u: 0,
      id: '00vacation dates 4',
      c: 'vacations4',
      h: 'dd.mm.yyyy-dd.mm.yyyy'
    },
    {
      v: '01.01.2000-01.01.2000',
      u: 0,
      id: '00vacation dates 5',
      c: 'vacations5',
      h: 'dd.mm.yyyy-dd.mm.yyyy'
    },
    {
      v: '01.01.2000-01.01.2000',
      u: 0,
      id: '00vacation dates 6',
      c: 'vacations6',
      h: 'dd.mm.yyyy-dd.mm.yyyy'
    },
    {
      v: '01.01.2000-01.01.2000',
      u: 0,
      id: '00vacation dates 7',
      c: 'vacations7',
      h: 'dd.mm.yyyy-dd.mm.yyyy'
    },
    {
      v: '01.01.2000-01.01.2000',
      u: 0,
      id: '00vacation dates 8',
      c: 'vacations8',
      h: 'dd.mm.yyyy-dd.mm.yyyy'
    },
    {
      v: '01.01.2000-01.01.2000',
      u: 0,
      id: '00hc1 holiday dates',
      c: 'hc1/holidays',
      h: 'dd.mm.yyyy-dd.mm.yyyy'
    },
    {
      v: 48,
      u: 3,
      id: '00hc1 relative air humidity'
    },
    {
      v: '',
      u: 0,
      id: '00error code'
    }
  ]
};

// 11 - Ventilation: MV200 (Bosch Vent 5000 C), sample values from PR #3547
const emsesp_devicedata_11 = {
  nodes: [
    {
      v: 6.3,
      u: 1,
      id: '00outdoor fresh air'
    },
    {
      v: 20.2,
      u: 1,
      id: '00indoor fresh air'
    },
    {
      v: 8.1,
      u: 1,
      id: '00outdoor exhaust air'
    },
    {
      v: 21.8,
      u: 1,
      id: '00indoor exhaust air'
    },
    {
      v: 57,
      u: 3,
      id: '00in blower speed'
    },
    {
      v: 57,
      u: 3,
      id: '00out blower speed'
    },
    {
      v: 96,
      u: 0,
      id: '00supply airflow (m³/h)'
    },
    {
      v: 96,
      u: 0,
      id: '00extract airflow (m³/h)'
    },
    {
      v: 85,
      u: 3,
      id: '00outdoor fresh air humidity'
    },
    {
      v: 30,
      u: 3,
      id: '00indoor fresh air humidity'
    },
    {
      v: 64,
      u: 3,
      id: '00outdoor exhaust air humidity'
    },
    {
      v: 38,
      u: 3,
      id: '00indoor exhaust air humidity (unit sensor)'
    },
    {
      v: 942,
      u: 0,
      id: '00supply fan speed'
    },
    {
      v: 1373,
      u: 0,
      id: '00exhaust fan speed'
    },
    {
      v: 472,
      u: 12,
      id: '00heat recovery power'
    },
    {
      v: 20,
      u: 12,
      id: '00electrical power'
    },
    {
      v: 465120,
      u: 8,
      id: '00filter remaining time'
    },
    {
      v: 'auto L2',
      u: 0,
      id: '00ventilation mode',
      c: 'ventmode',
      l: [
        'auto',
        'off',
        'L1',
        'L2',
        'L3',
        'L4',
        'demand',
        'sleep',
        'intense',
        'bypass',
        'party',
        'fireplace',
        'auto off',
        'auto L1',
        'auto L2',
        'auto L3',
        'auto L4',
        'auto demand'
      ]
    },
    {
      v: 'off',
      u: 0,
      id: '00bypass',
      c: 'bypass',
      l: ['off', 'on']
    },
    {
      v: 'off',
      u: 0,
      id: '00external electric preheater'
    },
    {
      v: 780,
      u: 0,
      id: '00air quality (voc)'
    },
    {
      v: 38,
      u: 3,
      id: '00relative air humidity'
    },
    {
      v: 5.3,
      u: 23,
      id: '00exhaust fan voltage'
    },
    {
      v: 5.3,
      u: 23,
      id: '00supply fan voltage'
    },
    {
      v: 100,
      u: 3,
      id: '00volume flow balance exhaust',
      c: 'ventbalance'
    },
    {
      v: 30,
      u: 3,
      id: '00level L1',
      c: 'level1pct'
    },
    {
      v: 70,
      u: 3,
      id: '00level L2',
      c: 'level2pct'
    },
    {
      v: 130,
      u: 3,
      id: '00level L4',
      c: 'level4pct'
    }
  ]
};

const emsesp_devicedata_99 = {
  nodes: [
    {
      v: 5,
      u: 1,
      id: '00boiler_flowtemp',
      c: 'boiler_flowtemp'
    },
    {
      v: 0,
      u: 0,
      id: '00Extra1'
    }
  ]
};

// CUSTOM ENTITIES
let emsesp_customentities = {
  // entities: []
  entities: [
    {
      id: 0,
      ram: 0,
      device_id: 8,
      type_id: 24,
      offset: 0,
      factor: 1,
      name: 'boiler_flowtemp',
      uom: 1,
      value_type: 1,
      writeable: true,
      value: 30
    },
    {
      id: 1,
      ram: 0,
      device_id: 16,
      type_id: 797,
      offset: 0,
      factor: 1,
      name: 'Extra1',
      uom: 0,
      value_type: 0,
      writeable: false,
      value: 0
    },
    {
      id: 2,
      ram: 1,
      device_id: 0,
      type_id: 0,
      offset: 0,
      factor: 1,
      name: 'setpoint',
      uom: 1,
      value_type: 0,
      writeable: true,
      value: 21
    },
    {
      id: 0,
      ram: 1,
      device_id: 0,
      type_id: 0,
      offset: 0,
      factor: 1,
      name: 'message',
      uom: 0,
      value_type: 9,
      writeable: true,
      hide: false,
      value:
        '{"stable":{"version":"3.8.3","date":"2026-08-01"},"dev":{"version":"3.9.0-dev.0","date":"2026-08-01T09:55:29Z"}}'
    }
  ]
};

// PROFILES
let emsesp_profiles = {
  profiles: [
    {
      id: 1,
      name: 'eco_high_price',
      guest: false,
      steps: [
        { cmd: 'thermostat/hc1/seltemp', value: '19.5' },
        { cmd: 'boiler/heatingactivated', value: 'off' }
      ]
    },
    {
      id: 2,
      name: 'baseline',
      guest: false,
      steps: [
        { cmd: 'thermostat/hc1/seltemp', value: '21' },
        { cmd: 'boiler/heatingactivated', value: 'on' }
      ]
    }
  ]
};

// ALERTS
let emsesp_alerts = {
  alerts: [
    {
      id: 1,
      name: 'indoor_low',
      active: true,
      entity: 'thermostat/hc1/currtemp',
      op: '<',
      threshold: '15',
      hysteresis: '1',
      cooldown_min: 30,
      notify_on: 'both',
      channels: { email: true, mqtt_message: true, webhook: false },
      message_trig: '',
      message_rest: '',
      state: 'ok',
      last_value: '20.5'
    },
    {
      id: 2,
      name: 'outdoor_frost',
      active: true,
      entity: 'boiler/outdoortemp',
      op: '<',
      threshold: '-5',
      hysteresis: '1',
      cooldown_min: 60,
      notify_on: 'triggered',
      channels: { email: true, mqtt_message: false, webhook: false },
      message_trig: '',
      message_rest: '',
      state: 'ok',
      last_value: '3.2'
    }
  ],
  webhook_url: '',
  webhook_enabled: false,
  webhook_type: 'generic',
  webhook_token: '',
  webhook_user: ''
};

// SPOT PRICE
let emsesp_price_settings = {
  enabled: true,
  region: 'NL',
  vat_percent: 25,
  markup: 0,
  provider: 'energy-charts',
  shadow: false,
  currency: 'EUR'
};

const mock_price_hours = [
  0.18, 0.16, 0.15, 0.14, 0.13, 0.15, 0.22, 0.35, 0.42, 0.4, 0.3, 0.2, 0.08, -0.02,
  0.1, 0.24, 0.35, 0.45, 0.55, 0.5, 0.4, 0.3, 0.25, 0.2
];

// each region gets its own level, so a changed region shows other prices. The base prices include 25% VAT
const mock_region_prices = () => {
  const { region, vat_percent, markup } = emsesp_price_settings;
  const level =
    region === 'NL'
      ? 1
      : 0.7 + ([...region].reduce((n, c) => n + c.charCodeAt(0), 0) % 60) / 100;
  return mock_price_hours.map((p) =>
    Number(((p * level * (1 + vat_percent / 100)) / 1.25 + markup).toFixed(4))
  );
};

// like the firmware: the prices belong to the region they were fetched for, a fetch takes a moment
const MOCK_PRICE_FETCH_MS = 2000;
let mock_price_region = 'NL';
let mock_price_fetch_until = 0;

const mockPriceFetch = () => {
  mock_price_fetch_until = Date.now() + MOCK_PRICE_FETCH_MS;
};

const mockPriceFetching = () => {
  if (!mock_price_fetch_until) return false;
  if (Date.now() < mock_price_fetch_until) return true;
  mock_price_fetch_until = 0;
  mock_price_region = emsesp_price_settings.region;
  emsesp_price.fetched_at = Math.floor(Date.now() / 1000);
  return false;
};

const mockPrice = () => {
  const fetching = mockPriceFetching();
  const { enabled, region } = emsesp_price_settings;
  if (mock_price_region !== region) {
    const { current, average, min, max, rank, next, hours, ...rest } = emsesp_price;
    return {
      ...rest,
      enabled,
      status: enabled ? 'stale' : 'disabled',
      date: '',
      fetched_at: 0,
      fetching
    };
  }
  const hours = mock_region_prices();
  // like the firmware: now, next and rank follow the clock (rank 1 = cheapest, a tie goes to the earlier hour)
  const h = new Date().getHours();
  const cur = hours[h] ?? 0;
  const rank =
    1 + hours.filter((p, i) => i !== h && (p < cur || (p === cur && i < h))).length;
  const average = hours.reduce((a, b) => a + b, 0) / hours.length;
  // the scenario the preview would pick for this hour
  const [last_scenario, last_profile] =
    cur < 0.2
      ? ['cheap', 'baseline']
      : cur > average * 1.4
        ? ['expensive', 'eco_high_price']
        : ['baseline', 'baseline'];
  return {
    ...emsesp_price,
    enabled,
    status: enabled ? 'ok' : 'disabled',
    current: cur,
    average: Number(average.toFixed(4)),
    min: Math.min(...hours),
    max: Math.max(...hours),
    rank,
    next: h < 23 ? hours[h + 1] : null,
    hours,
    last_scenario: enabled ? last_scenario : '',
    last_profile: enabled ? last_profile : '',
    fetching
  };
};

let emsesp_price = {
  enabled: true,
  status: 'ok',
  region: 'NL',
  currency: 'EUR',
  provider: 'energy-charts',
  shadow: false,
  date: '2026-03-04',
  unit: 'per_kWh',
  fetched_at: 1735689600,
  last_scenario: '',
  last_profile: '',
  current: 0.42,
  average: 0.31,
  min: 0.13,
  max: 0.55,
  rank: 19,
  next: 0.4,
  hours: mock_price_hours
};

let emsesp_scenarios = {
  scenarios: [
    {
      id: 1,
      name: 'cheap',
      active: true,
      priority: 0,
      on_match: 'stop',
      days: 'always',
      hours: [],
      price_under: '0.20',
      price_over: null,
      pct_over_avg: null,
      pct_under_avg: null,
      among_lowest_n: null,
      among_highest_n: null,
      conditions: [{ entity: 'thermostat/hc1/currtemp', op: '>=', value: '18' }],
      profile: 'baseline'
    },
    {
      id: 2,
      name: 'expensive',
      active: true,
      priority: 1,
      on_match: 'stop',
      days: 'always',
      hours: [],
      price_under: null,
      price_over: null,
      pct_over_avg: '40',
      pct_under_avg: null,
      among_lowest_n: null,
      among_highest_n: null,
      conditions: [{ entity: 'boiler/outdoortemp', op: '>', value: '-20' }],
      profile: 'eco_high_price'
    },
    {
      id: 3,
      name: 'baseline',
      active: true,
      priority: 99,
      on_match: 'stop',
      days: 'always',
      hours: [],
      price_under: null,
      price_over: null,
      pct_over_avg: null,
      pct_under_avg: null,
      among_lowest_n: null,
      among_highest_n: null,
      conditions: [],
      profile: 'baseline'
    }
  ]
};

// COMMANDS
let emsesp_commands = {
  commands: [
    {
      id: 1,
      cmd: 'hc1/mode',
      value: 'day',
      name: 'set_day_mode'
    },
    {
      id: 2,
      cmd: 'hc1/mode',
      value: 'night',
      name: 'set_night_mode'
    },
    {
      id: 3,
      cmd: 'thermostat/hc2/seltemp',
      value: '20',
      name: 'set_temp_20'
    },
    {
      id: 4,
      cmd: 'system/restart',
      value: '',
      name: 'restart_system'
    },
    {
      id: 5,
      cmd: 'boiler/selflowtemp',
      value: '(custom/setpoint - boiler/outdoortemp) * 2.8 + 3',
      name: 'heatingcurve'
    },
    {
      id: 6,
      cmd: 'system/message',
      value: '"hello world"',
      name: 'send_message'
    },
    {
      id: 7,
      cmd: 'custom/message',
      value: '{"url":"http://emsesp.org/versions.json"}',
      name: 'get_versions'
    },
    {
      id: 8,
      cmd: 'system/sendmail',
      value: '"test email with version " + custom/message',
      name: 'sendmail'
    }
  ]
};

// SCHEDULE
let emsesp_schedule = {
  schedule: [
    {
      id: 1,
      active: true,
      flags: 6,
      time: '07:30',
      cmd_name: 'set_day_mode',
      name: 'day_mode'
    },
    {
      id: 2,
      active: true,
      flags: 31,
      time: '23:00',
      cmd_name: 'set_night_mode',
      name: 'night_mode'
    },
    {
      id: 3,
      active: true,
      flags: 10,
      time: '00:00',
      cmd_name: 'set_temp_20',
      name: 'temp_20'
    },
    {
      id: 4,
      active: false,
      flags: ScheduleFlag.SCHEDULE_TIMER,
      time: '04:00',
      cmd_name: 'restart_system',
      name: 'auto_restart'
    },
    {
      id: 5,
      active: false,
      flags: ScheduleFlag.SCHEDULE_CONDITION,
      time: 'system/network/rssi < -70',
      cmd_name: 'restart_system',
      name: 'bad_wifi'
    },
    {
      id: 6,
      active: false,
      flags: ScheduleFlag.SCHEDULE_ONCHANGE,
      time: 'boiler/outdoortemp',
      cmd_name: 'heatingcurve',
      name: 'heatingcurve'
    },
    {
      id: 7,
      active: true,
      flags: ScheduleFlag.SCHEDULE_TIMER,
      time: '',
      cmd_name: 'send_message',
      name: 'on_boot'
    },
    {
      id: 8,
      active: false,
      flags: 127,
      time: '00:05',
      months: 0x400, // November
      mday: 1,
      cmd_name: 'send_message',
      name: 'winter_start'
    }
  ]
};

// MODULES
let emsesp_modules = {
  // 'modules': []
  modules: [
    {
      id: 1,
      key: 'ModuleTest1',
      name: 'Module Test 1',
      author: 'proddy',
      version: '1.0.0',
      enabled: true,
      status: 1,
      message: 'Running',
      license: '1234567890'
    },
    {
      id: 2,
      key: 'ModuleTest2',
      name: 'Module Test 2',
      author: 'proddy',
      version: '1.0.0',
      enabled: true,
      status: 2,
      message: 'Running',
      license: 'ABCDEFGHIJKL'
    }
  ]
};

// CUSTOMIZATION
const dummy_deviceentities = [
  {
    v: 'unknown',
    n: 'sorry, no demo entities for this device!',
    id: 'unknown',
    m: 0,
    w: false
  }
];

// build entity lists from device data so every Dashboard value can be favorited in the mock.
// shortNames maps the English display label to the firmware short id (and optional tag/),
// which the Dashboard catalogue and tiles look up.
const entitiesFromData = (
  dd: {
    nodes: { id: string; v?: unknown; c?: string }[];
  },
  shortNames?: Readonly<Record<string, string>>
) =>
  (dd.nodes ?? []).map((node) => {
    const n = node.id.slice(2);
    return {
      v: node.v,
      n,
      id: node.c || shortNames?.[n] || n,
      m: parseInt(node.id.slice(0, 2), 16),
      w: !!node.c
    };
  });

// EEBUS gateway: a search finds two devices after some seconds, one can be paired. Made-up SKIs
const EEBUS_DEVICES = [
  { ski: '0102030405060708090A0B0C0D0E0F1011121314', name: 'Demo-ControlBox-1' },
  { ski: 'A1A2A3A4A5A6A7A8A9AAABACADAEAFB0B1B2B3B4', name: 'Demo-EnergyManager-2' }
];
const EEBUS_COMMANDS = [
  '-',
  ...[1, 2, 3, 4, 5].map((n) => `pair ${n}`),
  'search',
  'unpair'
];
const eebus = { paired: null as (typeof EEBUS_DEVICES)[0] | null, searched: 0 };
const eebusValues = (): { id: string; short: string; [key: string]: unknown }[] => {
  const { paired, searched } = eebus;
  const found = searched && Date.now() - searched > 8000 ? EEBUS_DEVICES : [];
  return [
    {
      id: '00EEBUS status',
      short: 'eebusstatus',
      v: paired ? 'connected' : 'not paired',
      n: paired ? 1 : 0,
      u: 0
    },
    { id: '00EEBUS SKI', short: 'eebusski', v: paired?.ski ?? '', u: 0 },
    { id: '00EEBUS name', short: 'eebusname', v: paired?.name ?? '', u: 0 },
    {
      id: '00EEBUS power limitation',
      short: 'eebuslpcstate',
      v: paired ? 'limited' : 'not paired',
      n: paired ? 2 : 5,
      u: 0
    },
    {
      id: '00EEBUS power limit',
      short: 'eebuslpclimit',
      v: paired ? 4200 : 65535,
      u: 12
    },
    {
      id: '00EEBUS limited since',
      short: 'eebuslpcsince',
      v: paired ? '22.12.2026 22:48' : '',
      u: 0
    },
    {
      id: '00EEBUS failsafe limit',
      short: 'eebusfailsafelimit',
      v: paired ? 4200 : 0,
      u: 12
    },
    {
      id: '00EEBUS failsafe duration',
      short: 'eebusfailsafetime',
      v: paired ? 120 : 0,
      u: 8
    },
    {
      id: '00EEBUS pairing',
      short: 'eebuspairing',
      v: '',
      u: 0,
      c: 'eebuspairing',
      l: EEBUS_COMMANDS
    },
    ...found.flatMap((d, i) => [
      {
        id: `00EEBUS found SKI ${i + 1}`,
        short: `eebusfoundski${i + 1}`,
        v: d.ski,
        u: 0
      },
      {
        id: `00EEBUS found name ${i + 1}`,
        short: `eebusfoundname${i + 1}`,
        v: d.name,
        u: 0
      }
    ])
  ].filter((d) => d.v !== '' || d.c);
};
const emsesp_devicedata_15 = {
  get nodes() {
    return eebusValues().map(({ short, ...node }) => node);
  }
};
// all names, as the web UI reads them only once
const emsesp_deviceentities_15 = [
  ['EEBUS status', 'eebusstatus'],
  ['EEBUS SKI', 'eebusski'],
  ['EEBUS name', 'eebusname'],
  ['EEBUS power limitation', 'eebuslpcstate'],
  ['EEBUS power limit', 'eebuslpclimit'],
  ['EEBUS limited since', 'eebuslpcsince'],
  ['EEBUS failsafe limit', 'eebusfailsafelimit'],
  ['EEBUS failsafe duration', 'eebusfailsafetime'],
  ['EEBUS pairing', 'eebuspairing'],
  ...[1, 2, 3, 4, 5].flatMap((n) => [
    [`EEBUS found SKI ${n}`, `eebusfoundski${n}`],
    [`EEBUS found name ${n}`, `eebusfoundname${n}`]
  ])
].map(([n, id]) => ({ n, id, m: 0, w: id === 'eebuspairing' }));
// false when the firmware refuses it
const eebusCommand = (value: string): boolean => {
  if (value === 'search') {
    eebus.searched = Date.now();
    return true;
  }
  if (value === 'unpair') {
    const ok = !!eebus.paired;
    eebus.paired = null;
    return ok;
  }
  const device = EEBUS_DEVICES[Number(value.slice(5)) - 1];
  if (!eebus.searched || eebus.paired || !device) return false;
  eebus.paired = device;
  return true;
};

const emsesp_deviceentities_1 = entitiesFromData(emsesp_devicedata_1);
const emsesp_deviceentities_3 = entitiesFromData(emsesp_devicedata_3);
const emsesp_deviceentities_5 = entitiesFromData(emsesp_devicedata_5);
// the short names are the ones of the firmware, as the Dashboard tiles look the values up by them
const demoEntities = (list: [string, string][]) =>
  list.map(([n, id]) => ({ v: '', n, id, m: 0, w: false }));
const emsesp_deviceentities_6 = demoEntities([
  ['collector temperature (TS1)', 'collectortemp'],
  ['cylinder bottom temperature (TS2)', 'cylbottomtemp'],
  ['pump (PS1)', 'solarpump'],
  ['pump modulation (PS1)', 'solarpumpmod'],
  ['actual solar power', 'solarpower'],
  ['total energy today', 'energytoday'],
  ['total energy', 'energytotal'],
  ['pump working time', 'pumpworktime']
]);
// Compress 7000i AW: read-only HP/energy labels → firmware short names used by the catalogue
const HP_SHORT_NAMES: Readonly<Record<string, string>> = {
  'heating active': 'heatingactive',
  'tapwater active': 'tapwateractive',
  'heating pump modulation': 'heatingpumpmod',
  'outside temperature': 'outdoortemp',
  'error code': 'errorcode',
  'current flow temperature': 'curflowtemp',
  'return temperature': 'rettemp',
  'heating pump': 'heatingpump',
  'burner current power': 'curburnpow',
  'burner starts': 'burnstarts',
  'total burner operating time': 'burnworkmin',
  'burner stage 2 operating time': 'burn2workmin',
  'total heat operating time': 'heatworkmin',
  'burner starts heating': 'heatstarts',
  'total UBA operating time': 'ubauptime',
  'last error code': 'lastcode',
  'service code': 'servicecode',
  'service code number': 'servicecodenumber',
  'heatpump total uptime': 'uptimetotal',
  'total operating time heat': 'uptimecontrol',
  'operating time compressor heating': 'uptimecompheating',
  'operating time compressor cooling': 'uptimecompcooling',
  'dhw operating time compressor': 'dhw/uptimecomp',
  'operating time compressor pool': 'uptimecomppool',
  'total compressor control starts': 'totalcompstarts',
  'heating control starts': 'heatingstarts',
  'cooling control starts': 'coolingstarts',
  'dhw control starts2': 'dhw/startshp',
  'pool control starts': 'poolstarts',
  'total energy consumption': 'nrgconstotal',
  'total energy consumption compressor': 'nrgconscomptotal',
  'energy consumption compressor heating': 'nrgconscompheating',
  'dhw energy consumption compressor': 'dhw/nrgconscomp',
  'energy consumption compressor cooling': 'nrgconscompcooling',
  'energy consumption compressor pool': 'nrgconscomppool',
  'total aux elec. heater energy consumption': 'auxelecheatnrgconstotal',
  'aux elec. heater energy consumption heating': 'auxelecheatnrgconsheating',
  'dhw aux elec. heater energy consumption': 'dhw/auxelecheatnrgcons',
  'aux elec. heater energy consumption pool': 'auxelecheatnrgconspool',
  'total energy supplied': 'nrgsupptotal',
  'total energy supplied heating': 'nrgsuppheating',
  'dhw total energy warm supplied': 'dhw/nrgsupp',
  'total energy supplied cooling': 'nrgsuppcooling',
  'total energy supplied pool': 'nrgsupppool',
  'gas meter heating': 'gasmeterheat',
  'dhw gas meter': 'dhw/gasmeter',
  'compressor power output': 'hppower',
  'compressor current power': 'hpcurrpower',
  'hp compressor': 'hpcompon',
  'compressor activity': 'hpactivity',
  'brine pump speed': 'hpbrinepumpspd',
  'switch valve': 'hpswitchvalve',
  'defrost possible': 'hpdefrostpossible',
  'compressor speed': 'hpcompspd',
  'fan speed': 'fanspd',
  'circulation pump speed': 'hpcircspd',
  'brine in/evaporator': 'hpbrinein',
  'brine out/condenser': 'hpbrineout',
  'heat carrier return (TC0)': 'hptc0',
  'heat carrier forward (TC1)': 'hptc1',
  'condenser temperature (TC3)': 'hptc3',
  'compressor temperature (TR1)': 'hptr1',
  'refrigerant temperature liquid side (condenser output) (TR3)': 'hptr3',
  'evaporator inlet temperature (TR4)': 'hptr4',
  'compressor inlet temperature (TR5)': 'hptr5',
  'compressor outlet temperature (TR6)': 'hptr6',
  'air inlet temperature (TL2)': 'hptl2',
  'low pressure side temperature (PL1)': 'hppl1',
  'high pressure side temperature (PH1)': 'hpph1',
  'drain pan temp (TA4)': 'hpta4',
  'reservoir temp (TW1)': 'hptw1',
  'aux heater status': 'auxheaterstatus',
  'dhw set temperature': 'dhw/settemp',
  'dhw current intern temperature': 'dhw/curtemp',
  'dhw current extern temperature': 'dhw/curtemp2',
  'dhw current tap water flow': 'dhw/flowtemp',
  'dhw charging': 'dhw/charging',
  'dhw starts': 'dhw/starts',
  'dhw active time': 'dhw/workm'
};
const emsesp_deviceentities_8 = entitiesFromData(
  emsesp_devicedata_8,
  HP_SHORT_NAMES
);
const emsesp_deviceentities_9 = entitiesFromData(emsesp_devicedata_9);
const RC310_SHORT_NAMES: Readonly<Record<string, string>> = {
  'hc1 relative air humidity': 'hc1/airhumidity',
  'hc1 current room temperature': 'hc1/currtemp',
  'hc1 target flow temperature': 'hc1/targetflowtemp',
  'hc1 current room influence': 'hc1/curroominfl',
  'damped outdoor temperature': 'dampedoutdoortemp',
  'error code': 'errorcode',
  absent: 'absent',
  'vacation dates 1': 'vacations1',
  'vacation dates 2': 'vacations2',
  'vacation dates 3': 'vacations3',
  'vacation dates 4': 'vacations4',
  'vacation dates 5': 'vacations5',
  'vacation dates 6': 'vacations6',
  'vacation dates 7': 'vacations7',
  'vacation dates 8': 'vacations8'
};
const emsesp_deviceentities_10 = entitiesFromData(
  emsesp_devicedata_10,
  RC310_SHORT_NAMES
);
const emsesp_deviceentities_11 = entitiesFromData(emsesp_devicedata_11, {
  'outdoor fresh air': 'outfresh',
  'indoor fresh air': 'infresh',
  'outdoor exhaust air': 'outexhaust',
  'indoor exhaust air': 'inexhaust',
  'in blower speed': 'ventinspeed',
  'out blower speed': 'ventoutspeed',
  'supply airflow (m³/h)': 'ventinflow',
  'extract airflow (m³/h)': 'ventoutflow',
  'outdoor fresh air humidity': 'outfreshhumidity',
  'indoor fresh air humidity': 'infreshhumidity',
  'outdoor exhaust air humidity': 'outexhausthumidity',
  'indoor exhaust air humidity (unit sensor)': 'inexhausthumidity',
  'supply fan speed': 'ventinrpm',
  'exhaust fan speed': 'ventoutrpm',
  'heat recovery power': 'heatrecoverypower',
  'electrical power': 'ventpower',
  'filter remaining time': 'filterremainingtime',
  'air quality (voc)': 'airquality',
  'relative air humidity': 'airhumidity',
  'exhaust fan voltage': 'ventoutvoltage',
  'supply fan voltage': 'ventinvoltage',
  'external electric preheater': 'extelpreheater'
});
const emsesp_deviceentities_none = dummy_deviceentities;

const emsesp_deviceentities_2 = [
  {
    v: '(0)',
    n: 'error code',
    cn: 'my custom error code',
    id: 'errorcode',
    m: 8,
    w: false
  },
  {
    v: '14:54:39 06/06/2021',
    n: 'date/time',
    id: 'datetime',
    m: 0,
    w: false
  },
  {
    v: 18.2,
    n: 'Chosen Room Temperature',
    id: 'hc1/seltemp',
    m: 8,
    mi: 5,
    ma: 52,
    w: true
  },
  {
    v: 22.6,
    n: 'hc1 current room temperature',
    id: 'hc1/currtemp',
    m: 8,
    w: false
  },
  {
    v: 'auto',
    n: 'hc1 mode',
    id: 'hc1/mode',
    m: 0,
    w: true
  }
];

const emsesp_deviceentities_4 = [
  {
    v: 16,
    n: 'hc2 selected room temperature',
    id: 'hc2/seltemp',
    m: 8,
    mi: 5,
    ma: 30,
    w: true
  },
  {
    v: 18.5,
    n: 'hc2 current room temperature',
    id: 'hc2/currtemp',
    m: 2,
    w: false
  },
  {
    v: 'off',
    n: 'hc2 mode',
    id: 'hc2/mode',
    m: 3,
    w: true
  }
];

const emsesp_deviceentities_7 = [
  { u: 0, n: '!reset', id: 'reset', m: 8, w: false },
  { v: false, n: 'heating active', id: 'heatingactive', m: 8, w: false },
  { v: false, n: 'tapwater active', id: 'tapwateractive', m: 4, w: false },
  {
    v: 5,
    n: 'selected flow temperature',
    id: 'selflowtemp',
    m: 8,
    mi: 0,
    ma: 90,
    c: true,
    w: true
  },
  {
    v: 0,
    n: 'burner selected max power',
    id: 'selburnpow',
    m: 14,
    mi: 0,
    ma: 100,
    w: true
  },
  { v: 0, n: 'heating pump modulation', id: 'heatingpumpmod', m: 0, w: false },
  { n: 'heating pump 2 modulation', id: 'heatingpump2mod', m: 0, w: false },
  { n: 'outside temperature', id: 'outdoortemp', m: 0, w: false },
  { v: 53, n: 'current flow temperature', id: 'curflowtemp', m: 0, w: false },
  { v: 51.8, n: 'return temperature', id: 'rettemp', m: 0, w: false },
  { n: 'mixing switch temperature', id: 'switchtemp', m: 0, w: false },
  { v: 1.3, n: 'system pressure', id: 'syspress', m: 0, w: false },
  { v: 54.6, n: 'actual boiler temperature', id: 'boiltemp', m: 0, w: false },
  { n: 'exhaust temperature', id: 'exhausttemp', m: 0, w: false },
  { v: false, n: 'gas', id: 'burngas', m: 0, w: false },
  { v: false, n: 'gas stage 2', id: 'burngas2', m: 0, w: false },
  { v: 0, n: 'flame current', id: 'flamecurr', m: 0, w: false },
  { v: false, n: 'heating pump', id: 'heatingpump', m: 0, w: false },
  { v: false, n: 'fan', id: 'fanwork', m: 0, w: false },
  { v: false, n: 'ignition', id: 'ignwork', m: 0, w: false },
  { v: false, n: 'oil preheating', id: 'oilpreheat', m: 0, w: false },
  { v: true, n: 'heating activated', id: 'heatingactivated', m: 0, w: false },
  {
    v: 80,
    n: 'heating temperature',
    id: 'heatingtemp',
    m: 0,
    mi: 30,
    ma: 82,
    w: true
  },
  {
    v: 70,
    n: 'burner pump max power',
    id: 'pumpmodmax',
    m: 0,
    mi: 10,
    ma: 100,
    w: true
  },
  { v: 30, n: 'burner pump min power', id: 'pumpmodmin', m: 0, w: false },
  { v: 1, n: 'pump delay', id: 'pumpdelay', m: 0, w: false },
  { v: 10, n: 'burner min period', id: 'burnminperiod', m: 0, w: false },
  { v: 0, n: 'burner min power', id: 'burnminpower', m: 0, w: false },
  {
    v: 100,
    n: 'burner power limit',
    id: 'burnpowerlimit',
    m: 0,
    mi: 0,
    ma: 100,
    w: true
  },
  {
    v: 50,
    n: 'burner max power',
    id: 'burnmaxpower',
    m: 0,
    mi: 0,
    ma: 100,
    w: true
  },
  { v: -6, n: 'hysteresis on temperature', id: 'boilhyston', m: 0, w: false },
  { v: 6, n: 'hysteresis off temperature', id: 'boilhystoff', m: 0, w: false },
  {
    v: 0,
    n: 'set flow temperature',
    id: 'setflowtemp',
    m: 0,
    mi: 0,
    ma: 90,
    w: true
  },
  { v: 0, n: 'burner set power', id: 'setburnpow', m: 0, w: false },
  { v: 0, n: 'burner current power', id: 'curburnpow', m: 0, w: false },
  { v: 326323, n: 'burner starts', id: 'burnstarts', m: 0, w: false },
  { v: 553437, n: 'total burner operating time', id: 'burnworkmin', m: 0, w: false },
  { v: 451286, n: 'total heat operating time', id: 'heatworkmin', m: 0, w: false },
  { v: 4672175, n: 'total UBA operating time', id: 'ubauptime', m: 0, w: false },
  {
    v: '1C(210) 06.06.2020 12:07 (0 min)',
    n: 'last error code',
    id: 'lastcode',
    m: 0,
    w: false
  },
  { v: '0H', n: 'service code', id: 'servicecode', m: 0, w: false },
  { v: 203, n: 'service code number', id: 'servicecodenumber', m: 0, w: false },
  { v: 'H00', n: 'maintenance message', id: 'maintenancemessage', m: 0, w: false },
  { v: 'manual', n: 'maintenance scheduled', id: 'maintenance', m: 0, w: false },
  { v: 6000, n: 'time to next maintenance', id: 'maintenancetime', m: 0, w: false },
  {
    v: '01.01.2012',
    n: 'next maintenance date',
    id: 'maintenancedate',
    m: 0,
    w: false
  },
  { v: true, n: 'dhw turn on/off', id: 'dhw/tapactivated', m: 0, w: false },
  { v: 62, n: 'dhw set temperature', id: 'dhw/settemp', m: 0, w: false },
  { v: 60, n: 'dhw selected temperature', id: 'dhw/seltemp', m: 0, w: true },
  { n: 'dhw selected lower temperature', id: 'dhw/seltemplow', m: 2 },
  { n: 'dhw selected temperature for off', id: 'dhw/seltempoff', m: 2 },
  { n: 'dhw single charge temperature', id: 'dhw/seltempsingle', m: 2 },
  { v: 'flow', n: 'dhw type', id: 'dhw/type', m: 0, w: false },
  { v: 'hot', n: 'dhw comfort', id: 'dhw/comfort', m: 0, w: false },
  {
    v: 40,
    n: 'dhw flow temperature offset',
    id: 'dhw/flowtempoffset',
    m: 0,
    w: false
  },
  { v: 100, n: 'dhw max power', id: 'dhw/maxpower', m: 0, w: false },
  {
    v: false,
    n: 'dhw circulation pump available',
    id: 'dhw/circpump',
    m: 0,
    w: false
  },
  { v: '3-way valve', n: 'dhw charging type', id: 'dhw/chargetype', m: 0, w: false },
  { v: -5, n: 'dhw hysteresis on temperature', id: 'dhw/hyston', m: 0, w: false },
  { v: 0, n: 'dhw hysteresis off temperature', id: 'dhw/hystoff', m: 0, w: false },
  {
    v: 70,
    n: 'dhw disinfection temperature',
    id: 'dhw/disinfectiontemp',
    m: 0,
    w: false
  },
  { v: 'off', n: 'dhw circulation pump mode', id: 'dhw/circmode', m: 0, w: false },
  { v: false, n: 'dhw circulation active', id: 'dhw/circ', m: 0, w: false },
  {
    v: 46.4,
    n: 'dhw current intern temperature',
    id: 'dhw/curtemp',
    m: 0,
    w: false
  },
  { n: 'dhw current extern temperature', id: 'dhw/curtemp2', m: 2 },
  { v: 0, n: 'dhw current tap water flow', id: 'dhw/curflow', m: 0, w: false },
  {
    v: 46.3,
    n: 'dhw storage intern temperature',
    id: 'dhw/storagetemp1',
    m: 0,
    w: false
  },
  { n: 'dhw storage extern temperature', id: 'dhw/storagetemp2', m: 2 },
  { v: true, n: 'dhw activated', id: 'dhw/activated', m: 0, w: false },
  { v: false, n: 'dhw one time charging', id: 'dhw/onetime', m: 0, w: false },
  { v: false, n: 'dhw disinfecting', id: 'dhw/disinfecting', m: 0, w: false },
  { v: false, n: 'dhw charging', id: 'dhw/charging', m: 0, w: false },
  { v: false, n: 'dhw recharging', id: 'dhw/recharging', m: 0, w: false },
  { v: true, n: 'dhw temperature ok', id: 'dhw/tempok', m: 0, w: false },
  { v: false, n: 'dhw active', id: 'dhw/active', m: 0, w: false },
  { v: true, n: 'dhw 3way valve active', id: 'dhw/3wayvalve', m: 0, w: false },
  { v: 0, n: 'dhw set pump power', id: 'dhw/setpumppower', m: 0, w: true },
  { n: 'dhw mixer temperature', id: 'dhw/mixertemp', m: 2 },
  { n: 'dhw cylinder middle temperature (TS3)', id: 'dhw/cylmiddletemp', m: 2 },
  { v: 288768, n: 'dhw starts', id: 'dhw/starts', m: 0, w: false },
  { v: 102151, n: 'dhw active time', id: 'dhw/workm', m: 0, w: false }
];

// in the demo, saves answer 200 like the device but change nothing, as every visitor would see them
function demoGuard(request: Request) {
  if (!DEMO) {
    return;
  }
  const path = new URL(request.url).pathname;
  if (path.startsWith(MOCK_DATA_ENDPOINT)) {
    return status(404);
  }
  if (request.method !== 'POST') {
    return;
  }
  if (DEMO_IGNORED_SAVES.has(path)) {
    return status(200);
  }
  if (path === EMSESP_UPLOAD_FILE_ENDPOINT) {
    const length = Number(request.headers.get('content-length'));
    if (!length || length > DEMO_MAX_UPLOAD_BYTES) {
      return status(413);
    }
  }
}

const MOCK_DATA_ENDPOINT = REST_ENDPOINT_ROOT + 'mockData';
// read by mockServer.js for the <meta name="emsesp-locales"> that progmem-generator.js --locales adds
const MOCK_DATA_LOCALES_ENDPOINT = MOCK_DATA_ENDPOINT + 'Locales';
const DEMO_IGNORED_SAVES = new Set([
  LOG_SETTINGS_ENDPOINT,
  NETWORK_SETTINGS_ENDPOINT,
  AP_SETTINGS_ENDPOINT,
  MQTT_SETTINGS_ENDPOINT,
  TIME_ENDPOINT,
  NTP_SETTINGS_ENDPOINT,
  SECURITY_SETTINGS_ENDPOINT,
  EMSESP_SETTINGS_ENDPOINT,
  EMSESP_CUSTOMIZATION_ENTITIES_ENDPOINT,
  EMSESP_RESET_CUSTOMIZATIONS_ENDPOINT,
  EMSESP_WRITE_DEVICENAME_ENDPOINT,
  EMSESP_COMMANDS_ENDPOINT,
  EMSESP_PROFILES_ENDPOINT,
  EMSESP_ALERTS_ENDPOINT,
  EMSESP_ALERTS_TEST_ENDPOINT,
  EMSESP_SCHEDULE_ENDPOINT,
  EMSESP_MODULES_ENDPOINT,
  EMSESP_CUSTOMENTITIES_ENDPOINT,
  EMSESP_WRITE_DEVICEVALUE_ENDPOINT,
  EMSESP_WRITE_TEMPSENSOR_ENDPOINT,
  EMSESP_WRITE_ANALOGSENSOR_ENDPOINT,
  EMSESP_PRICE_SETTINGS_ENDPOINT,
  EMSESP_SCENARIOS_ENDPOINT,
  EMSESP_VIEWLEVELS_ENDPOINT,
  EMSESP_FAULTPACK_UPLOAD_ENDPOINT,
  EMSESP_FAULTPACK_DELETE_ENDPOINT
]);

// LOG
router
  .get(LOG_SETTINGS_ENDPOINT, () => log_settings)
  .post(LOG_SETTINGS_ENDPOINT, async (request: any) => {
    const body = await request.json();
    if (body.clear) {
      console.log('log cleared');
      return status(200);
    }
    log_settings = body;
    console.log('log settings saved', log_settings);
    return status(200);
  })
  .post(REST_ENDPOINT_ROOT + 'console', async (request: any) => {
    const { command } = await request.json();
    console.log('console command', command);
    return {
      output: '\r\n\x1b[33mmock output for\x1b[0m: ' + command + '\r\n  line two\r\n'
    };
  });

// NETWORK
router
  .get(NETWORK_STATUS_ENDPOINT, () => network_status)
  .get(NETWORK_SETTINGS_ENDPOINT, () => network_settings)
  .get(LIST_NETWORKS_ENDPOINT, () => {
    if (countWifiScanPoll++ === 3) {
      console.log('done, sending list');
      return list_networks; // send list
    } else {
      console.log('...waiting #' + countWifiScanPoll);
      return status(200);
    }
  })
  .get(SCAN_NETWORKS_ENDPOINT, () => {
    console.log('start scan networks');
    countWifiScanPoll = 0; // stop the poll
    return status(202);
  })
  .post(NETWORK_SETTINGS_ENDPOINT, async (request: any) => {
    network_settings = await request.json();
    console.log('network settings saved', network_settings);
    return status(205); // like the firmware: network changes need a restart
  });

// AP
router
  .get(AP_SETTINGS_ENDPOINT, () => ap_settings)
  .get(AP_STATUS_ENDPOINT, () => ap_status)
  .post(AP_SETTINGS_ENDPOINT, async (request: any) => {
    ap_settings = await request.json();
    console.log('ap settings saved', ap_settings);
    return status(200);
  });

// MQTT
router
  .get(MQTT_SETTINGS_ENDPOINT, () => mqtt_settings)
  .get(MQTT_STATUS_ENDPOINT, () => mqttStatus())
  .post(MQTT_SETTINGS_ENDPOINT, async (request: any) => {
    mqtt_settings = await request.json();
    console.log('mqtt settings saved', mqtt_settings);
    return status(200);
  });

// NTP
router
  .get(NTP_SETTINGS_ENDPOINT, () => ntp_settings)
  .get(NTP_STATUS_ENDPOINT, () => ntp_status)
  .post(TIME_ENDPOINT, async (request: any) => {
    const rsp = await request.json();
    const local_time = rsp.local_time;
    ntp_status.status = 1;
    ntp_status.local_time = local_time;
    ntp_status.utc_time = local_time;
    console.log('ntp time set to', local_time);
    return status(200);
  })
  .post(NTP_SETTINGS_ENDPOINT, async (request: any) => {
    ntp_settings = await request.json();
    ntp_status.status = ntp_settings.enabled ? 2 : 0;
    system_status.ntp_status = ntp_status.status;
    console.log('ntp settings saved', ntp_settings);
    return status(200);
  });

// SYSTEM and SETTINGS
router
  .post(EMSESP_UPLOAD_FILE_ENDPOINT, async (request: Request) => {
    const formData = await request.formData();
    const uploaded = formData.get('file');
    if (!uploaded || typeof uploaded === 'string') {
      return status(400);
    }

    const fileName = uploaded.name || '';
    const fileExtension = fileName.includes('.')
      ? fileName.substring(fileName.lastIndexOf('.') + 1).toLowerCase()
      : '';
    console.log(
      `File uploaded: ${fileName} (${fileExtension}, ${uploaded.size} bytes)`
    );

    if (!VALID_UPLOAD_EXTENSIONS.has(fileExtension)) {
      console.log('Invalid file extension');
      return status(406);
    }

    if (fileExtension === 'md5') {
      const digest = parseMd5Digest(await uploaded.text());
      if (!digest) {
        console.log('Invalid MD5 digest file');
        return status(406);
      }
      pendingFirmwareMd5 = true;
      console.log('MD5 digest received', digest);
      return { md5: digest };
    }

    // the firmware recognises the recovery image by its app description, the mock by its file name
    if (fileExtension === 'bin' && fileName.startsWith('EMS-ESP-Recovery')) {
      const md5_ok = pendingFirmwareMd5;
      pendingFirmwareMd5 = false;
      if (!DEMO) {
        mock_data.recovery = mock_data.recoveryLatest || '1.1.0';
        mock_data.recoveryOfficial = true;
        applyMockData();
      }
      console.log('Recovery firmware installed');
      return md5_ok ? { recovery: true, md5_ok } : { recovery: true };
    }

    // like the firmware / recovery mock: refuse an unsigned build until the user agrees (custom=1)
    // enabled by the refuseUnofficial mock-data preset, or by naming the file custom*.bin
    const allowCustom = new URL(request.url).searchParams.get('custom') === '1';
    const treatAsCustom =
      mock_data.refuseUnofficial || fileName.toLowerCase().startsWith('custom');
    if (fileExtension === 'bin' && treatAsCustom && !allowCustom) {
      console.log('Refusing unofficial firmware (412)');
      return status(412);
    }

    if (fileExtension === 'bin' && pendingFirmwareMd5) {
      pendingFirmwareMd5 = false;
      console.log('Firmware MD5 matches');
      return treatAsCustom ? { official: false, md5_ok: true } : { md5_ok: true };
    }

    pendingFirmwareMd5 = false;
    console.log('File uploaded successfully!');
    return treatAsCustom ? { official: false } : status(200);
  })
  .get(ACTIVITY_ENDPOINT, () => activity)
  .get(MOCK_DATA_ENDPOINT, mock_data_page)
  .get(
    MOCK_DATA_LOCALES_ENDPOINT,
    () => new Response(mock_data.flash === '4MB' ? 'en,de' : '') // WWWData_en_de.h
  )
  .get(SYSTEM_STATUS_ENDPOINT, async () => {
    if (countHardwarePoll >= 2) {
      countHardwarePoll = 0;
      system_status.status = 0; // SYSTEM_STATUS_NORMAL
    }
    countHardwarePoll++;

    // Add a small artificial delay to better simulate a real network, to see if flash is fixed
    // await new Promise((resolve) => setTimeout(resolve, 3000));

    system_status.uptime += 3; // simulate 3 seconds of uptime
    system_status.bus_uptime += 3;

    return system_status;
  })
  // a few bytes of random data in place of a real dump, it's only saved as coredump.bin
  .get(COREDUMP_ENDPOINT, () => {
    if (!system_status.coredump) {
      return status(404);
    }
    return new Response(crypto.getRandomValues(new Uint8Array(1024)), {
      headers: {
        'Content-Type': 'application/octet-stream',
        'Content-Disposition': 'attachment; filename="coredump.bin"'
      }
    });
  })
  // like the device, never return the stored passwords
  .get(SECURITY_SETTINGS_ENDPOINT, () => ({
    users: security_settings.users.map((u) => ({ ...u, password: '' }))
  }))
  .post(SECURITY_SETTINGS_ENDPOINT, async (request: any) => {
    const content: any = await request.json();
    // an empty password keeps the current one
    security_settings = {
      users: content.users.map((u: any) => ({
        ...u,
        password:
          u.password ||
          security_settings.users.find((o) => o.username === u.username)?.password ||
          ''
      }))
    };
    console.log('security settings saved', security_settings);
    return status(200);
  })
  .get(VERIFY_AUTHORIZATION_ENDPOINT, () => verify_authentication)
  .post(SIGN_IN_ENDPOINT, async (request: any) => {
    const content: any = await request.json().catch(() => ({}));
    return content.username === 'guest' ? guest_signin : signin;
  })
  .get(CONFIRM_PASSWORD_ENDPOINT, () => ({
    confirmed: Date.now() < password_confirmed_until
  }))
  .post(CONFIRM_PASSWORD_ENDPOINT, async (request: any) => {
    const content: any = await request.json();
    if (content.password !== 'admin') {
      return new Response(null, { status: 403 });
    }
    password_confirmed_until = Date.now() + 5 * 60 * 1000;
    return status(200);
  })
  .get(API_KEYS_ENDPOINT, () => ({ keys: api_keys }))
  .post(API_KEYS_ENDPOINT, async (request: any) => {
    const content: any = await request.json();
    if (content.action === 'create') {
      const key =
        'emsesp_' +
        Array.from({ length: 40 }, () =>
          Math.floor(Math.random() * 16).toString(16)
        ).join('');
      if (DEMO) {
        return { key };
      }
      api_keys.push({
        id: key.substring(7, 15),
        label: content.label,
        write: !!content.write,
        created: Math.floor(Date.now() / 1000)
      });
      return { key };
    }
    if (content.action === 'revoke') {
      if (DEMO) {
        return status(200);
      }
      api_keys = api_keys.filter((k) => k.id !== content.id);
      return status(200);
    }
    return status(400);
  })
  .get(SETUP_ENDPOINT, () => setup_state)
  .post(SETUP_ENDPOINT, async (request: any) => {
    const content: any = await request.json();
    console.log('setup saved', content);
    if (DEMO) {
      return signin;
    }
    setup_state = {
      admin: false,
      ap: setup_state.ap && !content.ap_password,
      ap_required: false
    };
    return signin;
  });

//
//  EMS-ESP Project stuff
//

// Lookup maps to avoid repetitive branching per request
// 14 - Nefit Moduline 200 thermostat, only in the 'gas-simple' system (with the Nefit Trendline, device 7)
const emsesp_devicedata_14 = {
  nodes: [
    {
      v: 20.5,
      u: 1,
      id: '08hc1 selected room temperature',
      c: 'hc1/seltemp',
      m: 5,
      x: 30,
      s: 0.5
    },
    { v: 20.6, u: 1, id: '08hc1 current room temperature' },
    {
      v: 'auto',
      u: 0,
      id: '00hc1 mode',
      c: 'hc1/mode',
      l: ['off', 'manual', 'auto']
    }
  ]
};
const emsesp_deviceentities_14 = entitiesFromData(emsesp_devicedata_14, {
  'hc1 current room temperature': 'hc1/currtemp'
});

// 16-20 - the 'gas-external' system, with the values its owner posted in #3674, #3675 and #3680
// rows are: value, unit, name, short name, and true when it can be changed (or its options, when not off/on)
type DeviceRow = [
  v: string | number,
  u: number,
  name: string,
  short: string,
  writable?: boolean | string[]
];
const CIRC_MODES = [
  'off',
  '1x3min',
  '2x3min',
  '3x3min',
  '4x3min',
  '5x3min',
  '6x3min',
  'continuous'
];
const THERMOSTAT_CIRC = ['off', 'on', 'According to DHW time program', 'auto'];
const WEEKDAYS = ['mo', 'tu', 'we', 'th', 'fr', 'sa', 'su', 'all'];
const deviceFromRows = (rows: DeviceRow[]) => {
  const data = {
    nodes: rows.map(([v, u, name, short, writable]) => ({
      v,
      u,
      id: '00' + name,
      ...(writable && { c: short }),
      ...(writable &&
        typeof v === 'string' && {
          l: Array.isArray(writable) ? writable : ['off', 'on']
        })
    }))
  };
  const shortNames = Object.fromEntries(rows.map((r) => [r[2], r[3]]));
  return { data, entities: entitiesFromData(data, shortNames) };
};
const EXTERNAL_SYSTEM = {
  16: deviceFromRows([
    ['off', 0, 'heating active', 'heatingactive'],
    ['off', 0, 'tapwater active', 'tapwateractive'],
    [54, 1, 'selected flow temperature', 'selflowtemp', true],
    [50, 3, 'heating pump modulation', 'heatingpumpmod'],
    [61.1, 1, 'current flow temperature', 'curflowtemp'],
    [58.3, 1, 'return temperature', 'rettemp'],
    [1.7, 10, 'system pressure', 'syspress'],
    [61.1, 1, 'low loss header', 'headertemp'],
    [62, 1, 'Heatblock temperature', 'heatblock'],
    ['off', 0, 'gas', 'burngas'],
    [0, 9, 'flame current', 'flamecurr'],
    ['off', 0, 'fan', 'fanwork'],
    ['on', 0, 'heating pump', 'heatingpump'],
    ['on', 0, 'heating activated', 'heatingactivated', true],
    [70, 1, 'heating temperature', 'heatingtemp', true],
    [100, 3, 'burner selected max power', 'selburnpow', true],
    [0, 3, 'burner current power', 'curburnpow'],
    [105984, 0, 'burner starts', 'burnstarts'],
    [840404, 8, 'total burner operating time', 'burnworkmin'],
    [667607, 8, 'total heat operating time', 'heatworkmin'],
    [93258, 0, 'burner starts heating', 'heatstarts'],
    [1738235, 8, 'total UBA operating time', 'ubauptime'],
    [204, 0, 'service code number', 'servicecodenumber'],
    [82657.2, 5, 'gas meter heating', 'gasmeterheat'],
    [50, 11, 'nominal Power', 'nompower'],
    [104165.55, 5, 'total energy', 'nrgtotal'],
    [63117.65, 5, 'energy heating', 'nrgheat'],
    [60797.8, 5, 'dhw gas meter', 'dhw/gasmeter'],
    [41047.9, 5, 'dhw energy', 'dhw/nrg'],
    [53, 1, 'dhw set temperature', 'dhw/settemp'],
    [53, 1, 'dhw selected temperature', 'dhw/seltemp', true],
    [40, 1, 'dhw selected lower temperature', 'dhw/seltemplow', true],
    [60, 1, 'dhw single charge temperature', 'dhw/seltempsingle', true],
    [12, 2, 'dhw flow temperature offset', 'dhw/flowtempoffset', true],
    [80, 1, 'dhw maximum temperature', 'dhw/maxtemp', true],
    [70, 1, 'dhw disinfection temperature', 'dhw/disinfectiontemp', true],
    [51.8, 1, 'dhw current intern temperature', 'dhw/curtemp'],
    [51.8, 1, 'dhw current extern temperature', 'dhw/curtemp2'],
    ['off', 0, 'dhw circulation pump available', 'dhw/circpump', true],
    ['1x3min', 0, 'dhw circulation pump mode', 'dhw/circmode', CIRC_MODES],
    ['off', 0, 'dhw circulation active', 'dhw/circ', true],
    ['on', 0, 'dhw activated', 'dhw/activated', true],
    ['off', 0, 'dhw charging', 'dhw/charging'],
    ['off', 0, 'dhw 3-way valve active', 'dhw/3wayvalve'],
    [12726, 0, 'dhw starts', 'dhw/starts'],
    [172797, 8, 'dhw active time', 'dhw/workm']
  ]),
  17: deviceFromRows([
    ['29.12.2026 18:14', 0, 'date/time', 'datetime'],
    [2, 1, 'damped outdoor temperature', 'dampedoutdoortemp'],
    [-8, 1, 'minimal external temperature', 'minexttemp', true],
    ['eco', 0, 'dhw operating mode', 'dhw/mode'],
    ['eco', 0, 'dhw mode type', 'dhw/modetype'],
    ['off', 0, 'dhw charge', 'dhw/charge', true],
    [
      'According to DHW time program',
      0,
      'dhw circulation pump mode',
      'dhw/circmode',
      THERMOSTAT_CIRC
    ],
    ['off', 0, 'dhw automatic disinfection', 'dhw/disinfecting', true],
    ['fr', 0, 'dhw disinfection day', 'dhw/disinfectday', WEEKDAYS],
    [210, 8, 'dhw disinfection time', 'dhw/disinfecttime', true]
  ]),
  18: deviceFromRows([
    [15.4, 1, 'collector temperature (TS1)', 'collectortemp'],
    [28.4, 1, 'cylinder bottom temperature (TS2)', 'cylbottomtemp'],
    ['off', 0, 'pump (PS1)', 'solarpump'],
    [0, 3, 'pump modulation (PS1)', 'solarpumpmod'],
    [466098, 8, 'pump working time', 'pumpworktime'],
    [90, 1, 'maximum cylinder temperature', 'cylmaxtemp', true],
    ['off', 0, 'collector shutdown', 'collectorshutdown'],
    ['off', 0, 'cyl heated', 'cylheated'],
    [38.3, 1, 'cylinder middle temperature (TS14)', 'cylmiddletemp'],
    [35.1, 1, 'return temperature heat assistance (TS4)', 'retheatassist'],
    ['off', 0, 'heat assistance valve (M1)', 'heatassistvalve'],
    [0, 3, 'heat assistance valve power (M1)', 'heatassistpower'],
    ['off', 0, 'valve status VS1', 'vs1status'],
    [0, 6, 'energy last hour', 'energylasthour'],
    [5036, 6, 'total energy today', 'energytoday'],
    [59142.3, 5, 'total energy', 'energytotal']
  ]),
  19: deviceFromRows([
    [6.2, 23, 'input', 'input'],
    [0, 3, 'output IO1', 'outpow'],
    [100, 3, 'request power', 'setpower'],
    [54, 1, 'set temp.', 'setpoint'],
    [0, 23, 'min volt.', 'minv', true],
    [10, 23, 'max volt.', 'maxv', true],
    [20, 1, 'min temp.', 'mint', true],
    [80, 1, 'max temp.', 'maxt', true],
    [3, 0, 'operating mode', 'mode']
  ]),
  20: deviceFromRows([
    [46.1, 1, 'dhw3 current temperature', 'dhw3/temp'],
    [47.2, 1, 'dhw3 storage intern temperature', 'dhw3/storagetemp1'],
    [42.7, 1, 'dhw3 cold water', 'dhw3/coldtemp'],
    [45.2, 1, 'dhw3 temperature 5', 'dhw3/temp5'],
    [36.5, 1, 'dhw3 return temperature', 'dhw3/rettemp'],
    ['off', 0, 'dhw3 pump', 'dhw3/pump'],
    [0, 3, 'dhw3 pump modulation', 'dhw3/pumpmod'],
    [0, 4, 'dhw3 flow rate', 'dhw3/flow'],
    [100, 3, 'dhw3 return valve', 'dhw3/valvereturn'],
    [45, 1, 'dhw3 set temperature', 'dhw3/settemp'],
    [8, 2, 'dhw3 flow temperature offset', 'dhw3/flowtempoffset', true],
    [52, 1, 'dhw3 selected temperature', 'dhw3/seltemp', true],
    [45, 1, 'dhw3 reduced temperature', 'dhw3/redtemp', true],
    [60, 1, 'dhw3 maximum temperature', 'dhw3/maxtemp', true],
    [59, 1, 'dhw3 extra hot temperature', 'dhw3/hottemp', true],
    [60, 1, 'dhw3 daily temperature', 'dhw3/dailytemp', true],
    [71, 1, 'dhw3 disinfection temperature', 'dhw3/disinfectiontemp', true],
    ['off', 0, 'dhw3 circulation pulse controlled', 'dhw3/circpulse', true],
    ['3x3min', 0, 'dhw3 circulation pump mode', 'dhw3/circmode', CIRC_MODES],
    ['on', 0, 'dhw3 circulation time controlled', 'dhw3/circtc', true],
    ['off', 0, 'dhw3 keep warm', 'dhw3/keepwarm', true],
    ['no heat', 0, 'dhw3 status 2', 'dhw3/status2']
  ])
};
// 'gas-external-dhw': the values that differ, by name
const EXTERNAL_DHW: Record<number, Record<string, string | number>> = {
  16: {
    'tapwater active': 'on',
    'selected flow temperature': 69,
    'heating pump modulation': 100,
    'current flow temperature': 48.8,
    'return temperature': 41.6,
    'low loss header': 48.8,
    'Heatblock temperature': 46.5,
    gas: 'on',
    'flame current': 43.1,
    fan: 'on',
    'burner selected max power': 41,
    'burner current power': 41,
    'service code number': 201,
    'dhw current intern temperature': 48,
    'dhw current extern temperature': 48,
    'dhw charging': 'on',
    'dhw 3-way valve active': 'on'
  },
  18: {
    'collector temperature (TS1)': 33.7,
    'cylinder bottom temperature (TS2)': 26.8,
    'cylinder middle temperature (TS14)': 39.3,
    'return temperature heat assistance (TS4)': 39.3
  },
  19: { 'output IO1': 41 },
  20: {
    'dhw3 current temperature': 48.3,
    'dhw3 storage intern temperature': 51.3,
    'dhw3 cold water': 44.7,
    'dhw3 temperature 5': 44.7,
    'dhw3 return temperature': 35.8,
    'dhw3 pump': 'on',
    'dhw3 pump modulation': 16,
    'dhw3 flow rate': 8.5,
    'dhw3 status 2': 'heat request'
  }
};
const isExternal = () => mock_data.heating.startsWith('gas-external');

const DEVICE_DATA_MAP: Record<number, any> = {
  1: emsesp_devicedata_1,
  2: emsesp_devicedata_2,
  3: emsesp_devicedata_3,
  4: emsesp_devicedata_4,
  5: emsesp_devicedata_5,
  6: emsesp_devicedata_6,
  7: emsesp_devicedata_7,
  8: emsesp_devicedata_8,
  9: emsesp_devicedata_9,
  10: emsesp_devicedata_10,
  11: emsesp_devicedata_11,
  14: emsesp_devicedata_14,
  15: emsesp_devicedata_15,
  16: EXTERNAL_SYSTEM[16].data,
  17: EXTERNAL_SYSTEM[17].data,
  18: EXTERNAL_SYSTEM[18].data,
  19: EXTERNAL_SYSTEM[19].data,
  20: EXTERNAL_SYSTEM[20].data,
  99: emsesp_devicedata_99
};

const DEVICE_ENTITIES_MAP: Record<number, any> = {
  1: emsesp_deviceentities_1,
  2: emsesp_deviceentities_2,
  3: emsesp_deviceentities_3,
  4: emsesp_deviceentities_4,
  5: emsesp_deviceentities_5,
  6: emsesp_deviceentities_6,
  7: emsesp_deviceentities_7,
  8: emsesp_deviceentities_8,
  9: emsesp_deviceentities_9,
  10: emsesp_deviceentities_10,
  11: emsesp_deviceentities_11,
  14: emsesp_deviceentities_14,
  15: emsesp_deviceentities_15,
  16: EXTERNAL_SYSTEM[16].entities,
  17: EXTERNAL_SYSTEM[17].entities,
  18: EXTERNAL_SYSTEM[18].entities,
  19: EXTERNAL_SYSTEM[19].entities,
  20: EXTERNAL_SYSTEM[20].entities
};

// energy counters of the GB125 (device 3) when mock_data.heating is 'gas' or 'gas-nrg',
// with the firmware short names the Energy card looks for
const GAS_BOILER_NODES = {
  gas: [
    { v: 9650.4, u: 5, id: '00gas meter heating' },
    { v: 2875.1, u: 5, id: '00dhw gas meter' },
    { v: 8612.7, u: 5, id: '00energy heating' },
    { v: 2540.3, u: 5, id: '00dhw energy' },
    { v: 24, u: 11, id: '00nominal Power' }
  ],
  'gas-nrg': [
    { v: 7421.3, u: 5, id: '00energy heating' },
    { v: 1630.8, u: 5, id: '00dhw energy' },
    { v: 24, u: 11, id: '00nominal Power' }
  ]
} as const;
const GAS_SHORT_NAMES: Readonly<Record<string, string>> = {
  'gas meter heating': 'gasmeterheat',
  'dhw gas meter': 'dhw/gasmeter',
  'energy heating': 'nrgheat',
  'dhw energy': 'dhw/nrg',
  'nominal Power': 'nompower',
  'burner starts heating': 'heatstarts'
};
// the boiler that has them: the GB125 (3), or in the 'gas-simple' system the Nefit Trendline (7), whose
// energy is calculated from its nominal power and which counts the burner starts for heating too
const SIMPLE_GAS_NODES = [
  { v: 1694.2, u: 5, id: '00energy heating' },
  { v: 258.4, u: 5, id: '00dhw energy' },
  { v: 30, u: 11, id: '00nominal Power' },
  { v: 241876, u: 0, id: '00burner starts heating' }
];
const gasBoilerNodes = (id: number) =>
  mock_data.heating === 'gas-simple'
    ? id === 7
      ? SIMPLE_GAS_NODES
      : []
    : id === 3
      ? (GAS_BOILER_NODES[mock_data.heating as keyof typeof GAS_BOILER_NODES] ?? [])
      : [];

// which devices the chosen heating system has: 'gas-simple' is a Nefit Trendline with a Moduline 200
// and nothing else, 'gas-external' has devices 16-20, the others the full test system, the gas ones
// without the heat pump
const deviceShown = (id: number): boolean =>
  id in EXTERNAL_SYSTEM || isExternal()
    ? id in EXTERNAL_SYSTEM && isExternal()
    : mock_data.heating === 'gas-simple'
      ? id === 7 || id === 14
      : id !== 14 && (mock_data.heating === 'heatpump' || id !== 8);

function deviceData(id: number) {
  if (id === 8) {
    // test changing the selected flow temp on a Bosch Compress 7000i AW Heat Pump (Boiler/HP)
    emsesp_devicedata_8.nodes[4].v = Math.floor(Math.random() * 100);
  }

  return new Response(encoder.encode(deviceNodes(id)) as BodyInit, { headers });
}

// the values of a device as shown on the Devices page
// a device without values, like a gateway, has an empty list; it is not an error
function deviceNodes(id: number) {
  const data = DEVICE_DATA_MAP[id] ?? { nodes: [] };
  if (id === 19 && mock_data.heating === 'gas-external-off') {
    // the external controller asks for no heat: the first four values of the EM100 are 0
    return {
      nodes: data.nodes.map((n: any, i: number) => (i < 4 ? { ...n, v: 0 } : n))
    };
  }
  const running = EXTERNAL_DHW[id];
  if (running && mock_data.heating === 'gas-external-dhw') {
    return {
      nodes: data.nodes.map((n: any) => ({ ...n, v: running[n.id.slice(2)] ?? n.v }))
    };
  }
  const extra = gasBoilerNodes(id);
  if (extra.length) {
    return { nodes: [...data.nodes, ...extra] };
  }
  return data;
}

function deviceEntities(id: number) {
  let data = DEVICE_ENTITIES_MAP[id] || emsesp_deviceentities_none;
  const extra = gasBoilerNodes(id);
  if (extra.length) {
    data = [...data, ...entitiesFromData({ nodes: [...extra] }, GAS_SHORT_NAMES)];
  }
  return new Response(encoder.encode(data) as BodyInit, { headers });
}

// Router routing starts here...
router
  // EMS-ESP Settings
  .get(EMSESP_SETTINGS_ENDPOINT, () => settings)
  .post(EMSESP_SETTINGS_ENDPOINT, async (request: any) => {
    const new_settings = await request.json();
    // like WebSettings::update, these set ChangeFlags::RESTART
    const restart = (
      [
        'board_profile',
        'phy_type',
        'eth_power',
        'eth_phy_addr',
        'eth_clock_mode',
        'ems_bus_id',
        'telnet_enabled',
        'low_clock'
      ] as const
    ).some((k) => new_settings[k] !== settings[k]);
    settings = new_settings;
    console.log('application settings saved', settings);
    system_status.developer_mode = settings.developer_mode;
    log_settings.developer_mode = settings.developer_mode;
    system_status.disable_reset = settings.disable_reset;
    system_status.board_profile = settings.board_profile;
    return status(restart ? 205 : 200);
  })

  // Device Data
  .get(EMSESP_CORE_DATA_ENDPOINT, () => {
    // remove gateway and connect devices
    // emsesp_coredata.devices = emsesp_coredata.devices.filter(
    //   (item) => item.t !== 11 && item.t !== 12
    // );
    // sort by type, like its done in the C++ code
    // a gas-only system has no heat pump boiler
    // the entity count comes from the device data, so it can't drift from the Devices page
    const withCount = (d: { id: number; e: number }) => ({
      ...d,
      e: DEVICE_DATA_MAP[d.id] ? deviceNodes(d.id).nodes.length : d.e
    });
    let sorted_devices = emsesp_coredata.devices
      .filter((d) => deviceShown(d.id))
      .sort((a, b) => a.t - b.t)
      .map(withCount);
    // append emsesp_coredata to sorted_devices so Custom is always at the end of the list
    if (mock_data.heating !== 'gas-simple' && !isExternal()) {
      sorted_devices.push(withCount(emsesp_coredata_custom));
    }
    // return { connected: false, devices: [] }; // uncomment if simulating no devices...
    return { connected: true, devices: sorted_devices };
  })
  .get(EMSESP_SENSOR_DATA_ENDPOINT, () => {
    // random change the zolder temperature 0-100
    emsesp_sensordata.ts[2].t = Math.floor(Math.random() * 100);

    // Build list of available GPIOs (S3 board pins) excluding used ones
    // and sort it
    const allGPIOs = [
      2, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 17, 18, 21, 33, 34, 35, 36, 37, 38,
      45, 46
    ];
    const usedGPIOs = new Set([
      settings.led_gpio,
      settings.dallas_gpio,
      settings.pbutton_gpio,
      settings.rx_gpio,
      settings.tx_gpio,
      ...emsesp_sensordata.as.map((item) => item.g)
    ]);

    emsesp_sensordata.available_gpios = allGPIOs
      .filter((gpio) => !usedGPIOs.has(gpio))
      .sort((a, b) => a - b);

    // console.log('available_gpios', emsesp_sensordata.available_gpios);

    return emsesp_sensordata;
  })
  .get(EMSESP_DEVICEDATA_ENDPOINT1, (request) =>
    request.query.id ? deviceData(Number(request.query.id)) : status(404)
  )
  .get(EMSESP_DEVICEDATA_ENDPOINT2, ({ params }) =>
    params.id ? deviceData(Number(params.id)) : status(404)
  )
  .get(EMSESP_DEVICEENTITIES_ENDPOINT1, (request) =>
    request.query.id ? deviceEntities(Number(request.query.id)) : status(404)
  )
  .get(EMSESP_DEVICEENTITIES_ENDPOINT2, ({ params }) =>
    params.id ? deviceEntities(Number(params.id)) : status(404)
  )

  // GET /rest/switchProgram?hc=1&program=1|2 or ?target=dhw|circ - all 7 RC300 switch days
  .get(EMSESP_SWITCH_PROGRAM_ENDPOINT, (request: any) => {
    const url = new URL(request.url, 'http://localhost');
    const hc = Number(url.searchParams.get('hc') || '1') || 1;
    const t = url.searchParams.get('target');
    const target = t === 'dhw' || t === 'circ' ? t : undefined;
    const p = Number(url.searchParams.get('program'));
    const active = 1; // matches hc1/program 'own 1'
    const program = p === 1 || p === 2 ? p : active;
    const pt = (no: number, time: string, mode: string) => {
      const [h, m] = time.split(':').map(Number);
      return { no, time, minutes: h! * 60 + m!, mode };
    };
    // hc2 has a temperature program (switchprogmode absolute), hc1 the level program
    const absolute = !target && hc === 2;
    const days = ['mo', 'tu', 'we', 'th', 'fr', 'sa', 'su'].map((day, i) => {
      const weekday = i < 5;
      let points;
      if (target) {
        // hot water / circulation: on and off, like the firmware's 0xFF and 0
        points = weekday
          ? [
              pt(0, '05:30', 'on'),
              pt(1, '08:00', 'off'),
              pt(2, '17:00', 'on'),
              pt(3, '22:00', 'off')
            ]
          : [pt(0, '07:00', 'on'), pt(1, '22:30', 'off')];
      } else if (absolute) {
        // temperature program: below 18 °C eco, 18 °C and up comfort; own times so it doesn't look like hc1
        points = weekday
          ? [
              pt(0, '05:30', '21.0'),
              pt(1, '08:30', '17.0'),
              pt(2, '12:00', '19.5'),
              pt(3, '13:30', '17.0'),
              pt(4, '16:00', '22.0'),
              pt(5, '23:00', '15.5')
            ]
          : [pt(0, '07:30', '19.5'), pt(1, '23:30', '16.0')];
      } else if (program === 2) {
        // program B: home all day
        points = [pt(0, '07:00', 'comfort'), pt(1, '23:00', 'eco')];
      } else {
        points = weekday
          ? [
              pt(0, '06:00', 'comfort'),
              pt(1, '08:00', 'eco'),
              pt(2, '17:00', 'comfort'),
              pt(3, '22:00', 'eco')
            ]
          : [pt(0, '08:00', 'comfort'), pt(1, '23:00', 'eco')];
      }
      return { day, points, empty: false };
    });
    const loaded = { loaded: 7, complete: true };
    if (target) {
      // like the firmware: the RC310's mode index, own program is 4 (hot water) or 3 (circulation)
      const node = emsesp_devicedata_10.nodes.find(
        (n: any) => n.c === (target === 'dhw' ? 'dhw/mode' : 'dhw/circmode')
      );
      const mode = node ? node.l.indexOf(node.v) : 0;
      const own = mode === (target === 'dhw' ? 4 : 3);
      return {
        tag: target,
        rc300: true,
        absolute: false,
        program: 1,
        active: 1,
        own,
        mode,
        ...loaded,
        days
      };
    }
    return {
      hc,
      tag: `hc${hc}`,
      rc300: true,
      absolute,
      program,
      active,
      programs: 2,
      ...loaded,
      days
    };
  })

  // GET /rest/tempHistory?hours=24|168|744 - synthetic temperatures
  .get(REST_ENDPOINT_ROOT + 'tempHistory', (request: any) => {
    const hours = Number(
      new URL(request.url, 'http://localhost').searchParams.get('hours') || '24'
    );
    const step = hours > 168 ? 3600 : 900;
    const n = (hours * 3600) / step;
    const end = Math.floor(Date.now() / 1000 / step) * step;
    const make = (
      dev: string,
      name: string,
      f: (h: number) => number,
      tag?: string
    ) => ({
      dev,
      name,
      tag,
      v: Array.from({ length: n }, (_, i) => {
        const h = new Date((end - (n - 1 - i) * step) * 1000);
        return Math.round(f(h.getHours() + h.getMinutes() / 60) * 10);
      })
    });
    const day = (h: number) => h >= 6 && h < 22;
    const sun = (h: number) =>
      h > 8 && h < 17 ? Math.sin(((h - 8) / 9) * Math.PI) : 0;
    const wave = (h: number, shift: number) =>
      Math.sin(((h - shift) / 24) * 2 * Math.PI);
    const synthetic = {
      hours,
      step,
      end,
      series: [
        make('boiler', 'outdoortemp', (h) => 4 + 2.5 * wave(h, 9)),
        make('boiler', 'curflowtemp', (h) =>
          day(h) ? 42 + 6 * Math.sin(h * 4) : 24
        ),
        make('boiler', 'rettemp', (h) =>
          day(h) ? 34 + 4 * Math.sin(h * 4 - 1) : 23
        ),
        make(
          'boiler',
          'curtemp',
          (h) =>
            h < 4 ? 38.8 - h * 0.95 : h < 6 ? 35 + (h - 4) * 10 : 55 - (h - 6) * 0.9,
          'dhw1'
        ),
        make('thermostat', 'currtemp', (h) => 19 + 1.8 * wave(h, 7), 'hc1'),
        make('thermostat', 'currtemp', (h) => 21.8 + 0.9 * wave(h, 10), 'hc2'),
        make('thermostat', 'seltemp', (h) => (day(h) ? 21 : 17), 'hc1'),
        make('thermostat', 'seltemp', (h) => (day(h) ? 22.5 : 20), 'hc2'),
        make('boiler', 'hpbrinein', (h) => 5 + wave(h, 8)),
        make('boiler', 'hpbrineout', (h) => 2 + wave(h, 8)),
        make('boiler', 'hptr6', (h) => (day(h) ? 62 + 5 * Math.sin(h * 3) : 30)),
        make('solar', 'collectortemp', (h) => 6 + 52 * sun(h)),
        make('solar', 'cylbottomtemp', (h) => 28 + 14 * sun(h - 1.5)),
        make('ventilation', 'outfresh', (h) => 4 + 2.5 * wave(h, 9)),
        make('ventilation', 'infresh', (h) => 17 + wave(h, 9)),
        make('ventilation', 'outexhaust', (h) => 8 + 1.5 * wave(h, 9)),
        make('ventilation', 'inexhaust', (h) => 21.5 + 0.5 * wave(h, 10))
      ]
    };
    // `system/history reset` deletes the temperature history too
    if (energyHistoryCleared) synthetic.series = [];
    return Response.json(synthetic);
  })

  // GET /rest/energyHistory?period=day|month|year&n=14 - synthetic local history for the Energy card
  .get(EMSESP_ENERGY_HISTORY_ENDPOINT, (request: any) => {
    const url = new URL(request.url, 'http://localhost');
    let period = url.searchParams.get('period') || 'day';
    if (period === 'year') period = 'month';
    // the Heat Loss card: a house losing 180 W/K, heated below 16 °C, over the last 200 days
    if (period === 'heat') {
      const heat: number[] = [];
      const t_mean: number[] = [];
      const none = energyHistoryCleared || mock_data.heating === 'gas-simple';
      for (let i = 0; i < (none ? 0 : 200); i++) {
        const t =
          Math.round((5 + 9 * Math.sin(i / 32) + 3 * Math.sin(i * 2.3)) * 10) / 10;
        const kwh = 0.024 * 180 * (16 - t) + 9 * Math.sin(i * 1.7);
        t_mean.push(t);
        heat.push(Math.round(Math.max(0, kwh) * 10) / 10);
      }
      const source =
        mock_data.heating === 'heatpump'
          ? 'supp_heat'
          : mock_data.heating === 'gas' || isExternal()
            ? 'gas_heat'
            : 'nrg_heat';
      return { period, sources: none ? [] : [source], heat, t_mean };
    }
    const nParam = Number(url.searchParams.get('n') || '0');
    const counters = [
      'compr_total',
      'boost_total',
      'supp_total',
      'compr_heat',
      'boost_heat',
      'supp_heat',
      'compr_dhw',
      'boost_dhw',
      'supp_dhw',
      'solar',
      'cons_total',
      'meter_total',
      'gas_heat',
      'gas_dhw',
      'nrg_heat',
      'nrg_dhw',
      'meter_heat',
      'meter_dhw',
      'compr_cool',
      'supp_cool',
      'burn_starts',
      'burn_min',
      'heat_starts',
      'heat_min',
      'comp_starts',
      'comp_min',
      'hdd',
      't_mean',
      't_min',
      't_max'
    ];
    if (energyHistoryCleared) {
      return {
        counters,
        present: [],
        period,
        unit: 'kWh',
        days: 0,
        months: 0,
        points: []
      };
    }
    // hybrid: heat pump slots plus the gas meter (matches gasmeterheat / dhw/gasmeter on the boiler);
    // gas boilers only have the gas slots, like their live values in deviceData(3)
    const heating = mock_data.heating;
    const burnerSlots = ['burn_starts', 'burn_min', 'heat_starts', 'heat_min'];
    const outdoorSlots = ['hdd', 't_mean', 't_min', 't_max'];
    const present =
      heating === 'gas' || isExternal()
        ? [
            'gas_heat',
            'gas_dhw',
            'nrg_heat',
            'nrg_dhw',
            ...burnerSlots,
            ...outdoorSlots
          ]
        : heating === 'gas-nrg'
          ? ['nrg_heat', 'nrg_dhw', ...burnerSlots, ...outdoorSlots]
          : heating === 'gas-simple'
            ? ['nrg_heat', 'nrg_dhw', ...burnerSlots]
            : [
                ...counters.slice(0, 11),
                'gas_heat',
                'gas_dhw',
                'compr_cool',
                'supp_cool',
                'comp_starts',
                'comp_min',
                ...outdoorSlots
              ];
    const hp = heating === 'heatpump';
    const hasMeter = heating !== 'gas-nrg' && heating !== 'gas-simple';
    // like the firmware without an outdoor sensor: no degree days, no temperatures
    const noOutdoor = heating === 'gas-simple';
    const NO_TEMPS = [0, null, null, null];
    const defaultN = period === 'month' ? 12 : 14;
    const n =
      nParam > 0 && nParam <= 366 ? Math.min(nParam, defaultN * 2) : defaultN;
    const points = [];
    const today = new Date();
    // starts and run minutes per bar; every 5th (heat pump) or 6th (gas) bar is short cycling
    const per = period === 'month' ? 30 : 1;
    const startsOf = (i: number): (number | null)[] => {
      if (hp) {
        // like a gateway updated to a build with these counters: no data for the oldest days
        if (period === 'day' && i <= 2) return [0, 0, 0, 0, null, null];
        // running through without a start
        if (period === 'day' && i % 7 === 3) return [0, 0, 0, 0, 0, 1440];
        const starts = i % 5 === 0 ? 28 : 6 + ((i * 5) % 9);
        const avg = i % 5 === 0 ? 7 : 35 + ((i * 7) % 30);
        return [0, 0, 0, 0, starts * per, starts * avg * per];
      }
      const burn = i % 6 === 0 ? 60 : 10 + ((i * 3) % 8);
      const avg = i % 6 === 0 ? 3 : 9 + ((i * 5) % 12);
      const heat = burn - 3 - (i % 3);
      return [
        burn * per,
        burn * avg * per,
        heat * per,
        heat * (avg + 4) * per,
        0,
        0
      ];
    };
    // outdoor: degree days (base 15.5 °C), then mean / min / max; months follow the seasons
    const tempsOf = (i: number, when: Date): number[] => {
      const mean =
        period === 'month'
          ? Math.round(
              (9 - 8 * Math.cos(((when.getMonth() - 0.5) / 6) * Math.PI)) * 10
            ) / 10
          : Math.round((2 + ((i * 7) % 11) - (i % 4) * 0.6) * 10) / 10;
      const swing = period === 'month' ? 9 : 3 + (i % 3);
      const hdd = Math.max(0, 15.5 - mean) * (period === 'month' ? 30 : 1);
      return [
        Math.round(hdd * 10) / 10,
        mean,
        Math.round((mean - swing) * 10) / 10,
        Math.round((mean + swing) * 10) / 10
      ];
    };
    const r1 = (x: number): number => Math.round(x * 10) / 10;
    for (let i = 1; i <= n; i++) {
      // synthetic YYYYMMDD: day view = last n calendar days; month view = end of each prior month
      const when = new Date(today);
      if (period === 'month') {
        when.setDate(1);
        when.setMonth(when.getMonth() - (n - i + 1));
        when.setMonth(when.getMonth() + 1);
        when.setDate(0); // last day of that month
      } else {
        when.setDate(when.getDate() - (n - i + 1));
      }
      const temps = noOutdoor ? NO_TEMPS : tempsOf(i, when);
      // heating follows the degree days (about 1.1 kWh electricity or 4 kWh gas each), hot water doesn't
      const hdd = (noOutdoor ? tempsOf(i, when)[0] : temps[0]) ?? 0;
      const heat_c = r1(hdd * (0.9 + (i % 4) * 0.1));
      const heat_b = r1(i % 4 === 0 ? heat_c * 0.15 : heat_c * 0.03);
      const heat_s = r1(heat_c * (1.8 + (i % 5) * 0.15));
      const dhw_c = r1((2 + (i % 3)) * per);
      const dhw_b = r1((i % 5 === 0 ? 1 : 0) * per);
      const dhw_s = r1((dhw_c + dhw_b) * 2.4);
      const compr = r1(heat_c + dhw_c);
      const boost = r1(heat_b + dhw_b);
      const env = r1(heat_s + dhw_s);
      const solar = r1((i % 3 === 0 ? 1.5 : 0.4) * per);
      const gas_heat = r1(hdd * (3.6 + (i % 3) * 0.4));
      const gas_dhw = r1((3 + (i % 4)) * per);
      // burner energy is about 90 % of the gas used
      const nrg_heat = hp ? 0 : r1(gas_heat * 0.9);
      const nrg_dhw = hp ? 0 : r1(gas_dhw * 0.9);
      const v = [
        ...(hp
          ? [
              compr,
              boost,
              r1(compr + boost + env),
              heat_c,
              heat_b,
              r1(heat_c + heat_b + heat_s),
              dhw_c,
              dhw_b,
              r1(dhw_c + dhw_b + dhw_s),
              solar,
              r1(compr + boost)
            ]
          : [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0]),
        0,
        hasMeter ? gas_heat : 0,
        hasMeter ? gas_dhw : 0,
        nrg_heat,
        nrg_dhw,
        0,
        0,
        // cooling on a few days
        hp && i % 3 === 0 ? 1.5 : 0,
        hp && i % 3 === 0 ? 5 : 0,
        ...startsOf(i),
        ...temps
      ];
      const cons = hp ? compr + boost : 0;
      const supp = compr + boost + env;
      const d =
        when.getFullYear() * 10000 + (when.getMonth() + 1) * 100 + when.getDate();
      const prevWhen = new Date(when);
      if (period === 'month') {
        prevWhen.setDate(0); // last day of previous month
      } else {
        prevWhen.setDate(prevWhen.getDate() - 1);
      }
      const p =
        prevWhen.getFullYear() * 10000 +
        (prevWhen.getMonth() + 1) * 100 +
        prevWhen.getDate();
      const pt: {
        i: number;
        v: (number | null)[];
        d: number;
        p: number;
        cop?: number;
        t?: string;
        g?: boolean;
        x?: boolean;
      } = { i, v, d, p };
      if (period === 'day' && energyExcludedDays.has(d)) {
        pt.v = v.map(() => 0);
        pt.x = true;
      } else if (cons > 0) {
        pt.cop = Math.round((supp / cons) * 100) / 100;
      }
      points.push(pt);
    }
    if (period === 'day') {
      // today's outdoor range ends at the live outdoor temperature of the boiler shown in this mode
      const node = (hp ? emsesp_devicedata_8 : emsesp_devicedata_3).nodes.find(
        (x) => x.id === '00outside temperature'
      );
      const live = typeof node?.v === 'number' ? node.v : 5;
      const dayPart = (today.getHours() * 60 + today.getMinutes()) / 1440;
      const tMean = r1(live - 1.5);
      const todayTemps = noOutdoor
        ? NO_TEMPS
        : [r1(Math.max(0, 15.5 - tMean) * dayPart), tMean, r1(live - 4), r1(live)];
      const d =
        today.getFullYear() * 10000 + (today.getMonth() + 1) * 100 + today.getDate();
      const yest = new Date(today);
      yest.setDate(yest.getDate() - 1);
      const p =
        yest.getFullYear() * 10000 + (yest.getMonth() + 1) * 100 + yest.getDate();
      points.push(
        hp
          ? {
              t: 'today',
              d,
              p,
              v: [
                3.2,
                0.2,
                12.1,
                2.4,
                0.2,
                9.0,
                0.8,
                0,
                3.1,
                0.2,
                3.4,
                0,
                6.5,
                1.8,
                0,
                0,
                0,
                0,
                0,
                0,
                0,
                0,
                0,
                0,
                5,
                210,
                ...todayTemps
              ],
              cop: 3.56
            }
          : {
              t: 'today',
              d,
              p,
              v: [
                0,
                0,
                0,
                0,
                0,
                0,
                0,
                0,
                0,
                0,
                0,
                0,
                hasMeter ? 6.5 : 0,
                hasMeter ? 1.8 : 0,
                5.9,
                1.6,
                0,
                0,
                7,
                63,
                4,
                40,
                0,
                0,
                ...todayTemps
              ]
            }
      );
    }
    return {
      counters,
      present,
      period,
      unit: 'kWh',
      // like the firmware: both counts in every response (the reset dialog shows them)
      days: 28,
      months: 24,
      points
    };
  })

  // Customizations
  .post(EMSESP_CUSTOMIZATION_ENTITIES_ENDPOINT, async (request: any) => {
    const content = await request.json();
    const id = content.id;
    const de = DEVICE_ENTITIES_MAP[id];
    const dd = DEVICE_DATA_MAP[id];
    if (de && dd) {
      for (const entity of content.entity_ids) updateMask(entity, de, dd);
    }
    console.log('customization saved', content);
    // like the firmware: removing an entity (mask 0x80) needs a restart
    return status(content.entity_ids.some((e: string) => e[0] === '8') ? 205 : 200);
  })
  .post(EMSESP_RESET_CUSTOMIZATIONS_ENDPOINT, async (request: any) => {
    return status(200);
  })
  .post(EMSESP_WRITE_DEVICENAME_ENDPOINT, async (request: any) => {
    const content = await request.json();
    const id = content.id;
    console.log('Renaming device ID ' + id + ' to ' + content.name);
    return status(200);
  })

  // Commands
  .post(EMSESP_COMMANDS_ENDPOINT, async (request: any) => {
    const content = await request.json();
    emsesp_commands = content;
    console.log('commands saved', emsesp_commands);
    return status(200);
  })
  .get(EMSESP_COMMANDS_ENDPOINT, () => emsesp_commands)
  .post(EMSESP_PROFILES_ENDPOINT, async (request: any) => {
    const content = await request.json();
    emsesp_profiles = content;
    console.log('profiles saved', emsesp_profiles);
    return status(200);
  })
  .get(EMSESP_PROFILES_ENDPOINT, () => emsesp_profiles)
  .post(EMSESP_ALERTS_ENDPOINT, async (request: any) => {
    const content = await request.json();
    // like the firmware: alerts with a {...} web request in a text field are dropped
    content.alerts = (content.alerts ?? []).filter(
      (a: any) =>
        ![a.entity, a.threshold, a.message_trig, a.message_rest].some((s) =>
          String(s ?? '').includes('{')
        )
    );
    emsesp_alerts = content;
    console.log('alerts saved', emsesp_alerts);
    return status(200);
  })
  .get(EMSESP_ALERTS_ENDPOINT, () => emsesp_alerts)
  .post(EMSESP_ALERTS_TEST_ENDPOINT, async (request: any) => {
    const content = await request.json();
    console.log('alert test', content);
    return status(200);
  })
  .post(EMSESP_PRICE_SETTINGS_ENDPOINT, async (request: any) => {
    const content = await request.json();
    // like the firmware: no fetch when the prices of this region are already there
    if (content.enabled && content.region !== mock_price_region) {
      mockPriceFetch();
    }
    emsesp_price_settings = content;
    emsesp_price = {
      ...emsesp_price,
      enabled: !!content.enabled,
      region: content.region,
      currency: content.currency,
      provider: content.provider,
      shadow: !!content.shadow,
      status: content.enabled ? 'ok' : 'disabled'
    };
    console.log('price settings saved', emsesp_price_settings);
    return status(200);
  })
  .get(EMSESP_PRICE_SETTINGS_ENDPOINT, () => emsesp_price_settings)
  .post(EMSESP_SCENARIOS_ENDPOINT, async (request: any) => {
    const content = await request.json();
    emsesp_scenarios = content;
    console.log('scenarios saved', emsesp_scenarios);
    return status(200);
  })
  .get(EMSESP_SCENARIOS_ENDPOINT, () => emsesp_scenarios)
  .get(EMSESP_PRICE_ENDPOINT, () => mockPrice())
  .post(EMSESP_PRICE_FETCH_ENDPOINT, async () => {
    mockPriceFetch();
    console.log('price fetch');
    return status(200);
  })
  .post(EMSESP_SCENARIOS_PREVIEW_ENDPOINT, async () => {
    const price = mockPrice();
    const prices = 'hours' in price ? price.hours : [];
    const avg = prices.reduce((a, b) => a + b, 0) / (prices.length || 1);
    const hours = prices.map((price, hour) => {
      let scenario = 'baseline';
      let profile = 'baseline';
      if (price < 0.2) {
        scenario = 'cheap';
        profile = 'baseline';
      } else if (price > avg * 1.4) {
        scenario = 'expensive';
        profile = 'eco_high_price';
      }
      return { hour, price, scenario, profile };
    });
    return { date: emsesp_price.date, hours };
  })
  .post(EMSESP_SCENARIOS_RUN_ENDPOINT, async (request: any) => {
    const content = await request.json().catch(() => ({}));
    console.log('scenarios run', content);
    return status(200);
  })

  // Scheduler
  .post(EMSESP_SCHEDULE_ENDPOINT, async (request: any) => {
    const content = await request.json();
    emsesp_schedule = content;
    console.log('schedule saved', emsesp_schedule);
    return status(200);
  })
  .get(EMSESP_SCHEDULE_ENDPOINT, () => emsesp_schedule)

  // Modules
  .post(EMSESP_MODULES_ENDPOINT, async (request: any) => {
    const content = await request.json();
    let modules = content.modules;
    for (let i = 0; i < modules.length; i++) {
      const key = modules[i].key;
      const objIndex = emsesp_modules.modules.findIndex(
        (obj: any) => obj.key === key
      );
      if (objIndex !== -1) {
        emsesp_modules.modules[objIndex].enabled = modules[i].enabled;
        emsesp_modules.modules[objIndex].license = modules[i].license;
      }
    }
    console.log('modules updated', emsesp_modules);
    return status(200);
  })
  .get(EMSESP_MODULES_ENDPOINT, () => emsesp_modules)

  // Levels of the values (Essential or All Values)
  .get(EMSESP_VIEWLEVELS_ENDPOINT, () => viewLevels)
  .post(EMSESP_VIEWLEVELS_ENDPOINT, async (request: any) => {
    viewLevels = await request.json();
    return status(200);
  })

  // Fault code packs
  .get(EMSESP_FAULTPACKS_ENDPOINT, () => ({
    packs: [...faultPacks.values()].map((p) => ({
      brand: p.brand,
      lang: p.lang,
      version: p.version,
      entries: p.entries,
      size: p.data.length
    })),
    fs_free:
      FAULTPACK_FS_FREE -
      [...faultPacks.values()].reduce((sum, p) => sum + p.data.length, 0),
    max_size: faultPacksSupported() ? FAULTPACK_MAX_SIZE : 0
  }))
  .get(EMSESP_FAULTPACK_ENDPOINT, (request: any) => {
    const url = new URL(request.url);
    const pack = faultPacks.get(
      `${url.searchParams.get('brand')}.${url.searchParams.get('lang')}`
    );
    if (!pack) {
      return status(404);
    }
    // sent as stored, compressed; the browser decompresses it
    return new Response(pack.data as BodyInit, {
      headers: {
        'content-type': 'application/json',
        'content-encoding': 'gzip'
      }
    });
  })
  .post(EMSESP_FAULTPACK_UPLOAD_ENDPOINT, async (request: any) => {
    const url = new URL(request.url);
    const brand = url.searchParams.get('brand') ?? '';
    const lang = url.searchParams.get('lang') ?? '';
    const version = url.searchParams.get('version') ?? '';
    if (
      !faultName.test(brand) ||
      !faultName.test(lang) ||
      !faultVersion.test(version)
    ) {
      return status(400);
    }
    if (!faultPacksSupported()) {
      return status(507);
    }
    const formData = await request.formData();
    const uploaded = formData.get('file');
    if (!uploaded || typeof uploaded === 'string') {
      return status(400);
    }
    const data = new Uint8Array(await uploaded.arrayBuffer());
    if (data.length > FAULTPACK_MAX_SIZE) {
      return status(413);
    }
    if (data.length < 2 || data[0] !== 0x1f || data[1] !== 0x8b) {
      return status(415);
    }
    const key = `${brand}.${lang}`;
    const others = [...faultPacks]
      .filter(([k]) => k !== key)
      .reduce((sum, [, p]) => sum + p.data.length, 0);
    if (others + data.length > FAULTPACK_FS_FREE) {
      return status(507);
    }
    faultPacks.set(key, {
      brand,
      lang,
      version,
      entries: Number(url.searchParams.get('entries')) || 0,
      data
    });
    console.log(
      `Fault code pack ${brand} (${lang}) installed, ${data.length} bytes`
    );
    return status(200);
  })
  .post(EMSESP_FAULTPACK_DELETE_ENDPOINT, async (request: any) => {
    const content = await request.json();
    return faultPacks.delete(`${content.brand}.${content.lang}`)
      ? status(200)
      : status(404);
  })

  // Custom Entities
  .post(EMSESP_CUSTOMENTITIES_ENDPOINT, async (request: any) => {
    const content = await request.json();
    // like the gateway: an entity sent without a value keeps the one it has
    for (const ei of content.entities) {
      ei.value ??= emsesp_customentities.entities.find(
        (e: any) => e.name === ei.name
      )?.value;
    }
    emsesp_customentities = content;
    console.log('custom entities saved', emsesp_customentities);
    return status(200);
  })
  .get(EMSESP_CUSTOMENTITIES_ENDPOINT, () => emsesp_customentities)

  // Devices page
  .post(EMSESP_WRITE_DEVICEVALUE_ENDPOINT, async (request: any) => {
    const content = await request.json();
    const command = content.c;
    const value = content.v;
    const id = content.id;

    console.log(
      'write device value, id: ' + id + ' command: ' + command + ' value: ' + value
    );

    if (command === 'eebuspairing') {
      return status(eebusCommand(String(value)) ? 200 : 400);
    }

    const node = DEVICE_DATA_MAP[id]?.nodes.find((obj: any) => obj.c == command);
    if (node) {
      // RC300 switchtime: selecting a day ("mo") or writing a point updates the week store
      if (id === 10 && command === 'hc1/switchtime' && typeof value === 'string') {
        applyHc1SwitchtimeWrite(value);
      } else {
        node.v = value;
      }
    }
    if (id === DeviceTypeUniqueID.SCHEDULER_UID) {
      // toggle scheduler
      const objIndex = emsesp_schedule.schedule.findIndex(
        (obj: any) => obj.name === command
      );
      if (objIndex !== -1) {
        emsesp_schedule.schedule[objIndex].active = value;
        console.log("Toggle schedule '" + command + "' to " + value);
      }
    }
    if (id === DeviceTypeUniqueID.COMMAND_UID) {
      console.log("Execute command '" + command + "'");
    }

    // await delay(1000); // wait to show spinner
    // console.log(
    //   'Device Value updated. command:' + command + ' value:' + value + ' id:' + id
    // );
    return status(200);
  })

  // Temperature & Analog Sensors
  .post(EMSESP_WRITE_TEMPSENSOR_ENDPOINT, async (request: any) => {
    const ts = await request.json();
    var objIndex = emsesp_sensordata.ts.findIndex((obj) => obj.id == ts.id);
    if (objIndex !== -1) {
      emsesp_sensordata.ts[objIndex].n = ts.name;
      emsesp_sensordata.ts[objIndex].o = ts.offset;
      emsesp_sensordata.ts[objIndex].s = ts.is_system;
    }
    console.log('temp sensor saved', ts);
    return status(200);
  })
  .post(EMSESP_WRITE_ANALOGSENSOR_ENDPOINT, async (request: any) => {
    const as = await request.json();
    var objIndex = emsesp_sensordata.as.findIndex((obj) => obj.g == as.gpio);
    if (objIndex === -1) {
      emsesp_sensordata.as.push({
        id: as.id,
        g: as.gpio,
        n: as.name,
        f: as.factor,
        o: as.offset,
        u: as.uom,
        t: as.type,
        d: as.deleted,
        s: as.is_system,
        v: 0 // must be added for demo only
      });
    } else {
      if (as.deleted) {
        emsesp_sensordata.as[objIndex].d = true;
        // Remove deleted items in-place to avoid creating new arrays
        for (let i = emsesp_sensordata.as.length - 1; i >= 0; i--) {
          if (emsesp_sensordata.as[i].d) {
            emsesp_sensordata.as.splice(i, 1);
          }
        }
      } else {
        emsesp_sensordata.as[objIndex].n = as.name;
        emsesp_sensordata.as[objIndex].f = as.factor;
        emsesp_sensordata.as[objIndex].o = as.offset;
        emsesp_sensordata.as[objIndex].u = as.uom;
        emsesp_sensordata.as[objIndex].t = as.type;
        emsesp_sensordata.as[objIndex].s = as.is_system;
      }
    }
    console.log('analog sensor saved', as);

    return status(200);
  })

  // Settings - board profile
  .get(EMSESP_BOARDPROFILE_ENDPOINT, (request) => {
    const board_profile = request.query.boardProfile;

    const data = {
      board_profile: board_profile,
      led_gpio: settings.led_gpio,
      dallas_gpio: settings.dallas_gpio,
      rx_gpio: settings.rx_gpio,
      tx_gpio: settings.tx_gpio,
      pbutton_gpio: settings.pbutton_gpio,
      phy_type: settings.phy_type,
      eth_power: settings.eth_power,
      eth_phy_addr: settings.eth_phy_addr,
      eth_clock_mode: settings.eth_clock_mode,
      led_type: settings.led_type
    };

    const gpios =
      typeof board_profile === 'string' ? BOARD_GPIOS[board_profile] : undefined;
    if (gpios) {
      [
        data.led_gpio,
        data.dallas_gpio,
        data.rx_gpio,
        data.tx_gpio,
        data.pbutton_gpio,
        data.phy_type,
        data.eth_power,
        data.eth_phy_addr,
        data.eth_clock_mode,
        data.led_type
      ] = gpios;
    }

    data.board_profile =
      typeof board_profile === 'string' ? board_profile : settings.board_profile;

    console.log('board profile for ' + board_profile + ' fetched: ', data);
    return data;
  })

  // generic action for all /rest/... endpoints
  // takes an action and param in JSON
  .post(EMSESP_ACTION_ENDPOINT, async (request: any) => {
    const content = await request.json();
    if (content.hasOwnProperty('action')) {
      const action = content.action;
      if (action === 'export') {
        // export data
        return export_data(content.param);
      } else if (action === 'getCustomSupport') {
        // send custom support
        return custom_support();
      } else if (action === 'getVersions') {
        // get versions
        return get_versions();
      } else if (action === 'uploadURL') {
        // upload URL
        console.log('upload File from URL', content.param);
        if (!DEMO && String(content.param).toLowerCase().includes('recovery')) {
          // the recovery app is installed without a restart
          mock_data.recovery = mock_data.recoveryLatest || '1.0.1';
          mock_data.recoveryOfficial = true; // from the GitHub release, so signed
          applyMockData();
        }
        return status(200);
      } else if (action === 'resetMQTT') {
        // reset MQTT
        console.log('resetting MQTT...');
        return status(200);
      } else if (action === 'setPartition') {
        // set partition
        console.log('setting partition to', content.param);
        return status(200);
      } else if (action === 'dismissTokensReset') {
        if (!DEMO) MOCK_TOKENS_RESET = false;
        return status(200);
      } else if (action === 'upgradeImportantMessages') {
        // check upgrade important messages
        return upgradeImportantMessages(content.param);
      } else if (action === 'executeCommand') {
        // execute command
        return executeCommand(content.param);
      } else if (action === 'executeProfile') {
        return executeProfile(content.param);
      }
    }
    return status(404); // cmd not found
  })

  // API which are usually POST for security
  .post(EMSESP_SYSTEM_INFO_ENDPOINT, () => emsesp_info)
  .get(EMSESP_SYSTEM_INFO_ENDPOINT, () => emsesp_info)
  .post(API_ENDPOINT_ROOT, async (request: any) => {
    const data = await request.json();
    // check if the json data has key called cmd
    let cmd = '';
    if (data.hasOwnProperty('cmd')) {
      cmd = data.cmd;
    } else if (data.hasOwnProperty('entity')) {
      cmd = data.entity;
    } else {
      return status(400); // bad request
    }

    if (data.device === 'system') {
      if (cmd === 'info') {
        return emsesp_info;
      } else if (cmd === 'format') {
        console.log('formatting...');
        return status(200);
      } else if (cmd === 'restart') {
        console.log('restarting...');
        if (!DEMO) {
          system_status.status = 5;
          countHardwarePoll = 0;
        }
        return status(200);
      } else if (cmd === 'read') {
        console.log('send read command:', data.data);
        return status(200);
      } else if (cmd === 'gatewaycert') {
        if (!String(data.data).startsWith('EMSESP-GW1|')) return status(400);
        if (!DEMO) {
          mock_data.gateway = 'verified';
          applyMockData();
        }
        return { gateway_status: 'verified', gateway_model: 'E32V2.2' };
      } else if (cmd === 'coredump') {
        console.log('erasing the crash dump');
        if (!DEMO) {
          mock_data.coredump = false;
          applyMockData();
        }
        return status(200);
      } else if (cmd === 'history') {
        const value = String(data.data ?? data.value ?? '');
        if (value === 'reset') {
          console.log('energy and temperature history deleted');
          if (!DEMO) {
            energyHistoryCleared = true;
            energyExcludedDays.clear();
          }
          return { result: 'reset' };
        }
        if (value.startsWith('exclude')) {
          const ymd = Number(value.slice(7).trim());
          if (!ymd || energyHistoryCleared) return { message: 'day not found' };
          if (DEMO) return { ymd, excluded: !energyExcludedDays.has(ymd) };
          if (energyExcludedDays.has(ymd)) energyExcludedDays.delete(ymd);
          else energyExcludedDays.add(ymd);
          return { ymd, excluded: energyExcludedDays.has(ymd) };
        }
        return status(200);
      }
    } else if (data.device) {
      return write_heating_value(data.device, cmd, data.data ?? data.value);
    }
    return status(404); // not found
  });

// const logger: ResponseHandler = (response, request) => {
//   console.log(
//     response.status,
//     request.url,
//     request.method,
//     'at',
//     new Date().toLocaleString()
//   );
// };

if (!DEMO) {
  console.log('Switch mock data at http://localhost:3000' + MOCK_DATA_ENDPOINT);
}

// Works for both Bun (uses port) and Cloudflare Workers (ignores port).
// Don't export the router itself: its Proxy prototype makes Workers detect fake scheduled/queue/etc handlers.
export default {
  port: 3080,
  fetch: router.fetch
  // missing: () => error(404, 'Error, endpoint not found'),
  // finally: [logger]
};
