import type { Page } from '@playwright/test';

import { expect, open, signInToken, test } from './fixtures';

test('the Schematic page shows the plant and opens the pages of its parts', async ({
  page
}) => {
  await open(page, '/dashboard/plant');
  const picture = page.locator('svg.sys-plant-svg');
  await expect(picture).toBeVisible();
  await expect(picture).toHaveClass(/wide/);
  // the name of the page is only in its header, with a line of help below it
  await expect(page.getByRole('heading', { name: 'Schematic' })).toBeVisible();
  await expect(page.locator('.sys-tile-head')).toHaveCount(0);
  await expect(page.locator('.sys-sub')).toContainText('Click on a part');
  await picture.getByRole('link', { name: 'Heating Circuit 1' }).click();
  await expect(page).toHaveURL(/\/dashboard\/hc1$/);
});

test('Full Screen shows only the picture', async ({ page }) => {
  await open(page, '/dashboard/plant');
  const full = page.locator('.sys-plant:fullscreen');
  await page.getByRole('button', { name: 'Full Screen' }).click();
  await expect(full).toBeVisible();
  // the whole picture fits, without scrolling
  await expect(full.locator('svg.sys-plant-svg')).toBeInViewport({ ratio: 1 });
  // a tablet has no Escape key
  await full.getByRole('button', { name: 'Close' }).click();
  await expect(full).toHaveCount(0);
  await expect(page.getByRole('button', { name: 'Close' })).toBeHidden();
  await expect(page.getByRole('heading', { name: 'Schematic' })).toBeVisible();
});

for (const [name, width, height, wide] of [
  ['portrait', 800, 1280, false],
  ['landscape', 1280, 800, true]
] as const) {
  test(`the kiosk address fills a tablet in ${name}`, async ({ page }) => {
    await page.setViewportSize({ width, height });
    await page.goto('/dashboard/plant?kiosk');
    const picture = page.locator('svg.sys-plant-svg');
    await expect(picture).toHaveClass(wide ? /wide/ : /^((?!wide).)*$/);
    await expect(picture).toBeInViewport({ ratio: 1 });
    const kiosk = await page.locator('.sys-kiosk').boundingBox();
    expect(kiosk).toEqual({ x: 0, y: 0, width, height });
    // the picture takes the whole width, apart from the margin of its tile
    expect((await picture.boundingBox())!.width).toBeGreaterThan(width - 40);
    await expect(page.getByRole('button', { name: 'Full Screen' })).toHaveCount(0);
    await expect(page.getByRole('button', { name: 'Assign Sensors' })).toHaveCount(
      0
    );
    // the menus are covered, a tap on a part reaches it and shows its normal page
    await picture.getByRole('link', { name: 'Heating Circuit 1' }).click();
    await expect(page).toHaveURL(/\/dashboard\/hc1$/);
    await expect(page.locator('.sys-kiosk')).toHaveCount(0);
  });
}

test('the close button leaves the kiosk', async ({ page }) => {
  await page.goto('/dashboard/plant?kiosk');
  await page.locator('.sys-kiosk').getByRole('button', { name: 'Close' }).click();
  await expect(page).toHaveURL(/\/dashboard\/plant$/);
  await expect(page.locator('.sys-kiosk')).toHaveCount(0);
  await expect(page.getByRole('heading', { name: 'Schematic' })).toBeVisible();
});

test.describe('signed out', () => {
  test.use({ signedIn: false });

  // opens a page as this user, with a clock the test can move
  const openAs = async (
    page: import('@playwright/test').Page,
    baseURL: string | undefined,
    username: string,
    path: string
  ) => {
    const token = await signInToken(baseURL!, username);
    await page.addInitScript(
      (accessToken) => localStorage.setItem('access_token', accessToken),
      token
    );
    await page.clock.install();
    await open(page, path);
    await expect(page.locator('.sys-kiosk, .sys-title').first()).toBeVisible();
  };
  const token = (page: import('@playwright/test').Page) =>
    page.evaluate(() => localStorage.getItem('access_token'));
  const IDLE = '01:01:00'; // the default is an hour

  test('an idle guest stays on the kiosk and returns to it from a part', async ({
    page,
    baseURL
  }) => {
    await openAs(page, baseURL, 'guest', '/dashboard/plant?kiosk');
    await page.clock.fastForward(IDLE);
    expect(await token(page)).toBeTruthy();
    const circuit = page.getByRole('link', { name: 'Heating Circuit 1' });
    for (let i = 0; i < 2; i++) {
      await circuit.click();
      await expect(page).toHaveURL(/\/dashboard\/hc1$/);
      // leaving starts a full idle period
      await page.clock.fastForward('30:00');
      await expect(page).toHaveURL(/\/dashboard\/hc1$/);
      await page.clock.fastForward(IDLE);
      await expect(page).toHaveURL(/\/dashboard\/plant\?kiosk$/);
      await expect(page.locator('.sys-kiosk')).toBeVisible();
      expect(await token(page)).toBeTruthy();
    }
  });

  for (const [username, path] of [
    ['admin', '/dashboard/plant?kiosk'],
    ['guest', '/dashboard/hc1?kiosk']
  ] as const) {
    test(`an idle ${username} is signed out on ${path}`, async ({
      page,
      baseURL
    }) => {
      await openAs(page, baseURL, username, path);
      await page.clock.fastForward(IDLE);
      await expect(page.getByLabel('Username')).toBeVisible();
      expect(await token(page)).toBeNull();
    });
  }

  test('the kiosk address is kept when signing in', async ({ page }) => {
    await page.goto('/dashboard/plant?kiosk');
    await page.getByLabel('Username').fill('admin');
    await page.getByLabel('Password', { exact: true }).fill('admin');
    await page.getByRole('button', { name: 'Sign in' }).click();
    await expect(page.locator('.sys-kiosk svg.sys-plant-svg')).toBeVisible();
    await expect(page).toHaveURL(/\/dashboard\/plant\?kiosk/);
  });
});

test('the Schematic page stacks its parts on a phone', async ({ page }) => {
  await page.setViewportSize({ width: 375, height: 812 });
  await open(page, '/dashboard/plant');
  const picture = page.locator('svg.sys-plant-svg');
  await expect(picture).toBeVisible();
  await expect(picture).not.toHaveClass(/wide/);
  // the picture fits the screen
  const box = (await picture.boundingBox())!;
  expect(box.x + box.width).toBeLessThanOrEqual(375);
});

const placeOf = (page: Page, sensor: string) =>
  page.getByRole('button', { name: `${sensor} (` });
const choosePlace = async (page: Page, sensor: string, place: string) => {
  const trigger = placeOf(page, sensor);
  await expect(trigger).toBeVisible();
  // left there by a run that was cut off: picking it again saves nothing
  if ((await trigger.innerText()) === place) return;
  // the picture shows the choice at once, so wait until the gateway has it
  const stored = page.waitForResponse(
    (r) => r.url().includes('/rest/viewLevels') && r.request().method() === 'POST'
  );
  await trigger.click();
  await page.getByRole('option', { name: place, exact: true }).click();
  await stored;
};

test.describe('sensor places', () => {
  // one after the other: a save reads and writes the whole store of the mock, so two at once can lose one
  test.describe.configure({ mode: 'default' });

  test('a sensor of the gateway can be placed in the picture and taken out', async ({
    page
  }) => {
    await open(page, '/dashboard/plant');
    const picture = page.locator('svg.sys-plant-svg');
    const chip = picture.locator('title', { hasText: 'Dallas_1' });
    await page.getByRole('button', { name: 'Assign Sensors' }).click();
    // the system sensors of the gateway are not offered
    await expect(placeOf(page, 'Pressure')).toBeVisible();
    await expect(placeOf(page, 'gateway_temperature')).toHaveCount(0);
    await expect(placeOf(page, 'core_voltage')).toHaveCount(0);
    await choosePlace(page, 'Dallas_1', 'Heating Circuit 1: Return');
    await page.getByRole('dialog').getByRole('button', { name: 'Close' }).click();
    await expect(page.getByRole('dialog')).toHaveCount(0);
    await expect(chip).toHaveCount(1);
    // kept on the gateway
    await page.reload();
    await expect(chip).toHaveCount(1);
    await page.getByRole('button', { name: 'Assign Sensors' }).click();
    await expect(placeOf(page, 'Dallas_1')).toHaveText('Heating Circuit 1: Return');
    await choosePlace(page, 'Dallas_1', 'Not Shown');
    await expect(chip).toHaveCount(0);
  });

  test('sensor places saved in one browser survive a save in another', async ({
    page,
    context
  }) => {
    await open(page, '/dashboard/plant');
    const other = await context.newPage();
    const token = await page.evaluate(() => localStorage.getItem('access_token'));
    await other.addInitScript((accessToken) => {
      localStorage.setItem('lang', 'en');
      localStorage.setItem('access_token', accessToken!);
    }, token);
    // both pages read the stored choices before either of them saves
    await open(other, '/dashboard/plant');

    const chip = (p: typeof page, sensor: string) =>
      p.locator('svg.sys-plant-svg title', { hasText: sensor });
    const assign = async (p: typeof page, sensor: string, place: string) => {
      await p.getByRole('button', { name: 'Assign Sensors' }).click();
      await choosePlace(p, sensor, place);
      await expect(chip(p, sensor)).toHaveCount(1);
    };
    await assign(page, 'Dallas_2_outside', 'Hot Water');
    await assign(other, 'Zolder', 'At the Top');
    await page.reload();
    await expect(chip(page, 'Dallas_2_outside')).toHaveCount(1);
    await expect(chip(page, 'Zolder')).toHaveCount(1);

    // leave the mock as it was
    await page.getByRole('button', { name: 'Assign Sensors' }).click();
    await choosePlace(page, 'Dallas_2_outside', 'Not Shown');
    await choosePlace(page, 'Zolder', 'Not Shown');
    await expect(chip(page, 'Zolder')).toHaveCount(0);
  });
});
