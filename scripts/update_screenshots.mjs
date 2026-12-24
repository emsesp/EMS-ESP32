// Regenerates the WebUI screenshots in media/ that are shown in README.md, and web_conditions_* for the docs.
//
// Usage, from the repo root:
//   node scripts/update_screenshots.mjs              # all screenshots
//   node scripts/update_screenshots.mjs web_log      # only the named ones
// then check the images in media/ and commit them.
//
// If nothing answers on http://localhost:3000 the standalone WebUI with the mock API
// (cd interface && pnpm standalone) is started, and stopped again when done.
//
// Uses playwright-core from interface/node_modules. If Chromium is missing, install it with:
//   cd interface && npx playwright-core install chromium
//
// Options (environment variables):
//   BASE_URL  WebUI address (default http://localhost:3000, no server is started when set)
//   OUT_DIR   output folder (default media/)
//
// Screenshots are 1280x800 (web_conditions_* only the dialog) in dark mode, signed in as admin/admin.
// ha.png is not covered, it comes from Home Assistant.

import { spawn } from 'child_process';
import { createRequire } from 'module';
import path from 'path';

const ROOT = path.resolve(import.meta.dirname, '..');
const require = createRequire(path.join(ROOT, 'interface', 'package.json'));
const { chromium } = require('playwright-core');

const BASE = process.env.BASE_URL || 'http://localhost:3000';
const OUT = process.env.OUT_DIR || path.join(ROOT, 'media');
const only = process.argv.slice(2);

const openBoiler = async (page) => {
  await page.getByText('Buderus GB125', { exact: true }).first().click();
  await page.waitForTimeout(1500);
};

// the Add Schedule dialog filled in; the command it runs is only faked in this page, not saved on the server
const addSchedule = (type, time, command) => async (page) => {
  await page.route('**/rest/commands', (route) =>
    route.fulfill({ json: { commands: [{ id: 1, guest: true, ...command }] } })
  );
  await page.reload();
  await page.getByRole('button', { name: 'Add', exact: true }).click();
  const dialog = page.locator('dialog[open]');
  await dialog.getByRole('button', { name: type, exact: true }).click();
  await dialog.locator('textarea, input[type="time"]').fill(time);
  await dialog.getByLabel('Name', { exact: true }).fill(command.name);
  await dialog.getByText('Active', { exact: true }).click();
};

const SHOTS = [
  { name: 'web_dashboard', path: '/dashboard' },
  // the whole Home page on a wide screen, rendered at half size
  { name: 'web_home', path: '/dashboard', wide: true },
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
  // the mock streams a log line every 0.5s, ~7s fills the panel without scrolling
  { name: 'web_log', path: '/status/log', prep: (page) => page.waitForTimeout(7000) },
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
  }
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
let widePage;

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
    if (shot.wide && !widePage) {
      // same sign-in, 2048x1280 layout saved as 1024x640
      const wide = await browser.newContext({
        viewport: { width: 2048, height: 1280 },
        deviceScaleFactor: 0.5,
        colorScheme: 'dark',
        storageState: await context.storageState()
      });
      widePage = await wide.newPage();
    }
    const page = shot.wide ? widePage : mainPage;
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
    const file = path.join(OUT, `${shot.name}.png`);
    await (shot.element ? page.locator(shot.element) : page).screenshot({ path: file });
    console.log('saved', file);
  }
} finally {
  await browser.close();
}
