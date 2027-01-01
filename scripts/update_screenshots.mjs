// Regenerates the WebUI screenshots in media/ that are shown in README.md,
// and the ones for the docs.
//
// Usage, from the repo root:
//   node scripts/update_screenshots.mjs              # all screenshots
//   node scripts/update_screenshots.mjs web_log      # only the named ones
// then check the images in media/ and commit them.
//
// If nothing answers on http://localhost:3000 the standalone WebUI with the mock API
// (cd interface && pnpm standalone) is started, and stopped again when done.
//
// Uses @playwright/test from interface/node_modules. If Chromium is missing, install it with:
//   cd interface && pnpm exec playwright install chromium
//
// Options (environment variables):
//   BASE_URL  WebUI address (default http://localhost:3000, no server is started when set)
//   OUT_DIR   output folder (default media/)
//
// Screenshots are 1280x800 (some for the docs only the dialog or table) in dark mode, signed in as admin/admin.
// ha.png is not covered, it comes from Home Assistant.

import { spawn } from 'child_process';
import { createRequire } from 'module';
import path from 'path';

const ROOT = path.resolve(import.meta.dirname, '..');
const require = createRequire(path.join(ROOT, 'interface', 'package.json'));
const { chromium } = require('@playwright/test');

const BASE = process.env.BASE_URL || 'http://localhost:3000';
const OUT = process.env.OUT_DIR || path.join(ROOT, 'media');
const only = process.argv.slice(2);

const openBoiler = async (page) => {
  await page.getByText('Buderus GB125', { exact: true }).first().click();
  await page.waitForTimeout(1500);
};

// example data for the page: only faked in the browser, not saved on the server
const fake = async (page, data) => {
  for (const [endpoint, items] of Object.entries(data)) {
    // lists are sent as { <name>: list }, anything else as it is
    const json = Array.isArray(items) ? { [endpoint === 'customEntities' ? 'entities' : endpoint]: items } : items;
    await page.route(`**/rest/${endpoint}`, (route) => route.fulfill({ json }));
  }
  await page.reload();
};

// the Add Schedule dialog filled in; a weekly schedule starts with every day on
const addSchedule = (type, time, command, daysOff = []) => async (page) => {
  await fake(page, { commands: [{ id: 1, guest: true, ...command }] });
  await page.getByRole('button', { name: 'Add', exact: true }).click();
  const dialog = page.locator('dialog[open]');
  await dialog.getByRole('button', { name: type, exact: true }).click();
  for (const day of daysOff) await dialog.getByRole('button', { name: day, exact: true }).click();
  await dialog.locator('textarea, input[type="time"]').fill(time);
  await dialog.getByLabel('Name', { exact: true }).fill(command.name);
  await dialog.getByText('Active', { exact: true }).click();
};

// active, flags (days or type, see ScheduleFlag in types.ts), time, command, value, name
const SCHEDULES = [
  [false, 1, '04:00', 'system/restart', '', 'auto_restart'],
  [true, 6, '07:30', 'hc1/mode', 'day', 'day_mode'],
  [true, 10, '00:00', 'thermostat/hc2/seltemp', '20', 'temp_20'],
  [true, 31, '23:00', 'hc1/mode', 'night', 'night_mode'],
  [true, 128, '00:00', 'thermostat/hc1/remotetemp', '18', 'start_rTemp'],
  [true, 128, '00:00', 'thermostat/hc1/remotehum', '60', 'start_rHum'],
  [false, 129, 'boiler/outdoortemp', 'boiler/selflowtemp', '(custom/setpoint - boiler/outdoortemp) * 2.8 + 3', 'heatingcurve'],
  [false, 130, 'system/network/rssi < -70', 'system/restart', '', 'bad_wifi']
];

// draws a red box, or an ellipse with a radius of 50%; inside an open dialog, as that covers the page
const mark = (page, { x, y, width, height }, radius = '0') =>
  page.evaluate(
    (css) => {
      const box = document.createElement('div');
      box.style.cssText = css;
      (document.querySelector('dialog[open]') ?? document.body).append(box);
    },
    `position:fixed;box-sizing:border-box;border:2px solid red;border-radius:${radius};top:${y}px;left:${x}px;width:${width}px;height:${height}px`
  );

// the schedule table with a red box around the two remote thermostat rows
const scheduleTable = async (page) => {
  await fake(page, {
    commands: SCHEDULES.map(([, , , cmd, value, name], id) => ({ id, cmd, value, name, guest: true })),
    schedule: SCHEDULES.map(([active, flags, time, , , name], id) => ({ id, active, flags, time, name, cmd_name: name }))
  });
  const first = await page.locator('tr', { hasText: 'start_rTemp' }).boundingBox();
  const last = await page.locator('tr', { hasText: 'start_rHum' }).boundingBox();
  await mark(page, { ...first, height: last.y + last.height - first.y });
};

const editCustomEntity = async (page) => {
  await fake(page, {
    customEntities: [
      { id: 1, ram: 1, device_id: 0, type_id: 0, offset: 0, factor: 1, name: 'my_own_flowtemp', uom: 1, value_type: 0, writeable: true, hide: false, value: 56 }
    ]
  });
  await page.getByText('my_own_flowtemp', { exact: true }).first().click();
  await page.locator('dialog[open]').waitFor();
};

// pick an option in one of the WebUI's own list boxes; without an option the list stays open
const pick = async (dialog, label, option) => {
  await dialog.getByLabel(label, { exact: true }).click();
  if (option) await dialog.getByRole('option', { name: option, exact: true }).click();
};

const addCustomEntity = async (page) => {
  await page.getByRole('button', { name: 'Add', exact: true }).click();
  const dialog = page.locator('dialog[open]');
  await dialog.getByLabel('Name', { exact: true }).fill('boiler_flowtemp');
  await dialog.getByLabel('Device ID', { exact: true }).fill('0x08');
  await dialog.getByLabel('Type ID', { exact: true }).fill('0x18');
  await pick(dialog, 'Value Type', 'INT8');
  await dialog.getByLabel('Factor', { exact: true }).fill('1');
  await pick(dialog, 'UoM', '°C');
  await dialog.getByText('Writeable', { exact: true }).click();
};

const customizeEntity = async (page) => {
  await pick(page, 'EMS Device', /^Buderus GB125/);
  await page.getByRole('button', { name: 'selected flow temperature', exact: true }).click();
  await page.getByLabel('New Entity Name', { exact: true }).fill('Chosen flow temp');
  await page.getByLabel('min', { exact: true }).fill('0');
  await page.getByLabel('max', { exact: true }).fill('90');
};

const sensor = (id, g, n, v, t, u) => ({ id, g, n, v, t, u, o: 0, f: 1, d: false, s: false });
const SENSORS = {
  ts: [
    { id: '28-233D-9497-0C03', n: 'Dallas_1', t: 25.7, o: 0, u: 1, s: false },
    { id: '28-243D-7437-1E3A', n: 'Dallas_2_outside', t: 26.1, o: 0, u: 1, s: false },
    { id: '28-243E-7437-1E3B', n: 'Zolder', t: 27.1, o: 0, u: 1, s: false }
  ],
  as: [sensor(1, 37, 'External_switch', 1, 1, 0), sensor(2, 39, 'Pulse_count', 144, 2, 0), sensor(3, 36, 'Pressure', 16, 3, 17)],
  analog_enabled: true,
  available_gpios: [21, 27],
  exclude_types: [],
  platform: 'ESP32'
};

const addSensor = async (page) => {
  await fake(page, { sensorData: SENSORS });
  await page.getByRole('button', { name: 'Add', exact: true }).click();
  return page.locator('dialog[open]');
};

const digitalOut = async (page) => {
  const dialog = await addSensor(page);
  await dialog.getByLabel('Name', { exact: true }).fill('switch');
  await pick(dialog, 'GPIO', '27');
  await pick(dialog, 'Type', 'Digital Out');
  await pick(dialog, 'Start Value');
};

// the types to choose from, with the Add button circled
const sensorTypes = async (page) => {
  await pick(await addSensor(page), 'Type');
  // the button behind the dialog, not the one in it
  const { x, y, width, height } = await page.locator('main button:not(dialog *)', { hasText: 'Add' }).boundingBox();
  await mark(page, { x: x - 12, y: y - 18, width: width + 24, height: height + 36 }, '50%');
};

// the key in the answer is made up, so no key is created on the server
const newApiKey = async (page) => {
  await page.route('**/rest/apiKeys', (route) =>
    route.request().method() === 'POST'
      ? route.fulfill({ json: { key: 'emsesp_' + '0123456789abcdef'.repeat(3).slice(0, 40) } })
      : route.continue()
  );
  await page.getByRole('button', { name: 'Create Key', exact: true }).click();
  const dialog = page.locator('dialog[open]');
  await dialog.getByLabel('Name', { exact: true }).fill('node_red');
  await dialog.getByRole('button', { name: 'Create Key', exact: true }).click();
  await page.getByText('emsesp_0123').waitFor();
};

// a real log: time, level, message
const LOG = `
2026-12-31T20:15:56.662 I EMS-ESP version 3.10.0
2026-12-31T20:15:56.662 I Platform ESP32-16MB+, custom build (not signed by EMS-ESP)
2026-12-31T20:15:56.662 I Last system reset reason Core0: Software reset CPU, Core1: Software reset CPU
2026-12-31T20:15:57.057 I Applied board profile E32V2_2 (PSRAM: 4096 KB)
2026-12-31T20:15:57.062 I Library loaded: 130 EMS devices, 689 device entities, 14 languages (en,de,nl,sv,pl,no,fr,tr,it,sk,cs,hu,zh,bg)
2026-12-31T20:15:57.062 I Starting Syslog service
2026-12-31T20:15:57.205 I Starting Commands service
2026-12-31T20:15:57.279 I Starting Profiles service
2026-12-31T20:15:57.310 I Starting Alerts service
2026-12-31T20:15:57.428 I Starting Spot Price service
2026-12-31T20:15:57.464 I Starting Custom Entity service
2026-12-31T20:15:57.542 I Starting Scheduler service
2026-12-31T20:16:01.007 I Starting EMS UART service (Rx GPIO 4, Tx GPIO 5, Tx mode 5)
2026-12-31T20:16:01.023 I Starting Temperature Sensor service
2026-12-31T20:16:01.026 I Starting Analog Sensor service
2026-12-31T20:16:01.026 I Starting Web Server
2026-12-31T20:16:01.027 I Starting Modules service
2026-12-31T20:16:03.164 I Starting MQTT service
2026-12-31T20:16:16.072 I Network connected via Ethernet (IP: 192.168.1.2)
2026-12-31T20:16:16.082 I Starting mDNS Responder service for ems-esp.local
2026-12-31T20:16:16.086 I Starting NTP service
2026-12-31T20:16:17.194 I MQTT connected
2026-12-31T20:16:18.210 I NTP connected
2026-12-31T20:16:21.542 I EMS bus connected
2026-12-31T20:16:22.323 I Detected EMS device: boiler (0x08)
2026-12-31T20:16:22.565 I Detected EMS device: controller (0x09)
2026-12-31T20:16:23.107 I Detected EMS device: thermostat (0x17)
2026-12-31T20:17:04.803 I Spot Price: fetched 2026-12-31 (NL)
2027-01-01T00:00:11.935 I Energy history day 20261231 stored (22 days kept)
2027-01-01T00:15:16.711 I Spot Price: fetched 2027-01-01 (NL)
2027-01-01T11:55:00.525 T me(0x49) R thermostat(0x17), RC20Set(0xA8), length: 27
2027-01-01T13:37:36.121 T thermostat(0x17) W me(0x49), RC20Set(0xA8), data: 01 00 FF F6 01 06 00 01 0D 01 00 FF FF 01 02 02 02 00 00 05 1F 05 1F 02 0E 00 FF
2027-01-01T13:37:36.391 T me(0x49) R thermostat(0x17), RC20Set(0xA8), length: 3 (offset 27)
2027-01-01T13:37:36.532 T thermostat(0x17) W me(0x49), RC20Set(0xA8), data: 00 00 22 (offset 27)
2027-01-01T13:37:36.866 T me(0x49) R thermostat(0x17), RC20Temp(0x90), length: 7
2027-01-01T13:37:36.909 T thermostat(0x17) W me(0x49), RC20Temp(0x90), data: 01 01 02 20 24 26 28
2027-01-01T13:37:37.188 T me(0x49) R thermostat(0x17), RC20Timer(0x8F), length: 27
2027-01-01T13:37:37.338 T thermostat(0x17) W me(0x49), RC20Timer(0x8F), data: 04 2A 03 36 04 66 01 8A 24 2A 23 36 24 66 21 8A 44 2A 43 36 44 66 41 8A 64 2A 63
2027-01-01T13:37:37.694 T me(0x49) R thermostat(0x17), RC20Timer(0x8F), length: 27 (offset 27)
2027-01-01T13:37:37.863 T thermostat(0x17) W me(0x49), RC20Timer(0x8F), data: 36 64 66 61 8A 84 2A 83 36 84 66 81 8A A4 30 A1 8A C4 30 C1 8A E7 90 E7 90 E7 90 (offset 27)
2027-01-01T13:37:38.092 T me(0x49) R thermostat(0x17), RC20Timer(0x8F), length: 27 (offset 54)
2027-01-01T13:37:38.250 T thermostat(0x17) W me(0x49), RC20Timer(0x8F), data: E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 90 E7 (offset 54)
2027-01-01T13:37:38.641 T boiler(0x08) B all(0x00), MC110Status(0x2A), data: 00 00 00 00 00 00 00 00 B0 00 00 80 00 00 80 00 80 00 80 00 00
2027-01-01T13:37:38.852 T me(0x49) R thermostat(0x17), RC20Timer(0x8F), length: 6 (offset 81)
2027-01-01T13:37:38.904 T thermostat(0x17) W me(0x49), RC20Timer(0x8F), data: 90 E7 90 01 00 00 (offset 81)
2027-01-01T13:37:38.969 T boiler(0x08) B all(0x00), UBAMonitorWW(0x34), data: 3E 01 D2 80 00 21 00 00 01 00 00 4A 20 00 96 51 00 80 00
2027-01-01T13:37:39.197 T boiler(0x08) B all(0x00), UBAMonitorFast(0x18), data: 05 02 3D 00 00 00 00 40 40 01 D2 80 00 02 1E 00 00 10 30 48 00 CB 00 00 00
`;

const systemLog = async (page) => {
  const events = LOG.trim()
    .split('\n')
    .map((line, i) => {
      const [t, level, ...message] = line.split(' ');
      return `data: ${JSON.stringify({ t, l: level === 'T' ? 8 : 6, i: i + 1, n: 'emsesp', m: message.join(' ') })}\n\n`;
    });
  await page.route('**/es/log', (route) => route.fulfill({ contentType: 'text/event-stream', body: events.join('') }));
  await fake(page, { logSettings: { level: 8, max_messages: 50, compact: true, psram: true, developer_mode: true } });
  await page.getByText('UBAMonitorFast').waitFor();
};

const SHOTS = [
  { name: 'web_dashboard', path: '/dashboard' },
  // the whole Home page on a wide screen, rendered at half size
  { name: 'web_home', path: '/dashboard', size: { width: 2048, height: 1280 }, scale: 0.5 },
  { name: 'web_settings', path: '/settings' },
  { name: 'web_status', path: '/status' },
  { name: 'web_devices', path: '/devices', prep: openBoiler },
  {
    name: 'web_edit',
    path: '/devices',
    prep: async (page) => {
      await openBoiler(page);
      await page.locator('tr', { hasText: 'selected flow temperature' }).first().click();
      await page.waitForTimeout(1000);
    }
  },
  { name: 'web_mqtt', path: '/settings/mqtt' },
  { name: 'web_log', path: '/status/log', prep: systemLog },
  // only the dialog; examples for the conditions section of the Scheduler docs
  {
    name: 'web_conditions_1',
    path: '/scheduler',
    element: 'dialog[open]',
    prep: addSchedule('Condition', 'status == 1 && solar/cylbottomtemp > (temperaturesensor/boiler_backflow + 4)', {
      name: 'assist_on',
      cmd: 'analogsensor/relais',
      value: '1'
    })
  },
  {
    name: 'web_conditions_2',
    path: '/scheduler',
    element: 'dialog[open]',
    prep: addSchedule('Timer', '00:01', {
      name: 'heatingcurve',
      cmd: 'boiler/selflowtemp',
      value: '(custom/seltemp - boiler/outdoortemp) * 2.8 + 5'
    })
  },
  // examples for the Scheduler and Special Functions docs
  {
    name: 'web_scheduler',
    path: '/scheduler',
    element: 'dialog[open]',
    prep: addSchedule('Weekly', '23:00', { name: 'night_mode', cmd: 'hc1/mode', value: 'night' }, ['Fri', 'Sat'])
  },
  {
    name: 'web_scheduler_a',
    ext: 'jpg',
    path: '/scheduler',
    element: 'dialog[open]',
    prep: addSchedule('Timer', '00:00', { name: 'start_rTemp', cmd: 'thermostat/hc1/remotetemp', value: '18' })
  },
  { name: 'web_scheduler_b', ext: 'jpg', path: '/scheduler', element: '.tbl-wrap', prep: scheduleTable },
  { name: 'web_scheduler_custom', path: '/customentities', element: 'dialog[open]', prep: editCustomEntity },
  {
    name: 'web_scheduler_flowtemp',
    path: '/scheduler',
    element: 'dialog[open]',
    prep: addSchedule('Timer', '00:01', {
      name: 'manual_flowtemp',
      cmd: 'boiler/selflowtemp',
      value: 'custom/my_own_flowtemp/value'
    })
  },
  // the other pages in the docs
  { name: 'web_main-screen', path: '/devices', size: { width: 1417, height: 1162 }, prep: openBoiler },
  { name: 'web_login', path: '/', size: { width: 480, height: 640 }, signedOut: true },
  { name: 'web_customentities', path: '/customentities', element: 'dialog[open]', prep: addCustomEntity },
  { name: 'web_customizations', path: '/customizations', prep: customizeEntity },
  // the open list sticks out of the dialog
  { name: 'web_sensor', path: '/sensors', element: 'dialog[open], .lbx-list', prep: digitalOut },
  { name: 'web_sensors', path: '/sensors', prep: sensorTypes },
  { name: 'web_users', path: '/settings/security/apikeys', prep: newApiKey }
];

const up = () =>
  fetch(BASE).then(
    () => true,
    () => false
  );

let server;
if (!process.env.BASE_URL && !(await up())) {
  console.log('starting pnpm standalone');
  // own process group, so the whole pnpm/concurrently tree can be stopped
  server = spawn('pnpm', ['standalone'], { cwd: path.join(ROOT, 'interface'), detached: true, stdio: 'ignore' });
  // don't let the child keep node alive, the exit handler stops it
  server.unref();
  const stop = () => {
    try {
      process.kill(-server.pid);
    } catch {}
  };
  process.on('exit', stop);
  process.on('SIGINT', () => process.exit(130));
  for (let i = 0; i < 60 && !(await up()); i++) await new Promise((r) => setTimeout(r, 1000));
  if (!(await up())) throw new Error(`${BASE} did not come up within 60s`);
}

const browser = await chromium.launch();
const context = await browser.newContext({ viewport: { width: 1280, height: 800 }, colorScheme: 'dark' });
const mainPage = await context.newPage();

try {
  await mainPage.goto(BASE + '/');
  await mainPage.waitForLoadState('networkidle');
  // another dev server (e.g. the docs site) may hold the port, stop before overwriting any image
  if (!(await mainPage.locator('link[href="/app/manifest.json"]').count())) {
    throw new Error(`${BASE} is not the EMS-ESP WebUI, stop that server or set BASE_URL`);
  }
  const password = mainPage.locator('input[type="password"]');
  if (await password.count()) {
    await mainPage.locator('input').first().fill('admin');
    await password.fill('admin');
    await password.press('Enter');
    await password.waitFor({ state: 'detached' });
  }

  for (const shot of SHOTS) {
    if (only.length && !only.includes(shot.name)) continue;
    let page = mainPage;
    if (shot.size) {
      const other = await browser.newContext({
        viewport: shot.size,
        deviceScaleFactor: shot.scale ?? 1,
        colorScheme: 'dark',
        ...(!shot.signedOut && { storageState: await context.storageState() })
      });
      page = await other.newPage();
    }
    await page.goto(BASE + shot.path);
    // pages with an event stream (e.g. the log) never go idle
    await page.waitForLoadState('networkidle', { timeout: 5000 }).catch(() => {});
    await page.waitForTimeout(1500);
    if (shot.prep) {
      try {
        await shot.prep(page);
      } catch (e) {
        const failed = path.join(OUT, `${shot.name}_failed.png`);
        await page.screenshot({ path: failed });
        console.error(`${shot.name} failed, see ${failed}`);
        throw e;
      }
    }
    const { width, height } = page.viewportSize();
    await page.mouse.move(width - 1, height - 1);
    await page.waitForTimeout(500);
    const file = path.join(OUT, `${shot.name}.${shot.ext ?? 'png'}`);
    const elements = shot.element ? await page.locator(shot.element).all() : [];
    if (elements.length > 1) {
      // the smallest area with all of them
      const boxes = await Promise.all(elements.map((e) => e.boundingBox()));
      const x = Math.min(...boxes.map((b) => b.x));
      const y = Math.min(...boxes.map((b) => b.y));
      const width = Math.max(...boxes.map((b) => b.x + b.width)) - x;
      const height = Math.max(...boxes.map((b) => b.y + b.height)) - y;
      await page.screenshot({ path: file, clip: { x, y, width, height } });
    } else await (elements[0] ?? page).screenshot({ path: file });
    console.log('saved', file);
  }
} finally {
  await browser.close();
}
