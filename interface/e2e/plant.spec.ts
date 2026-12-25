import { expect, open, test } from './fixtures';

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

test('a sensor of the gateway can be placed in the picture and taken out', async ({
  page
}) => {
  await open(page, '/dashboard/plant');
  const picture = page.locator('svg.sys-plant-svg');
  const chip = picture.locator('title', { hasText: 'Dallas_1' });
  await page.getByRole('button', { name: 'Assign Sensors' }).click();
  const place = page.getByLabel('Dallas_1 (');
  await place.selectOption('hc1.return');
  await expect(chip).toHaveCount(1);
  // kept on the gateway
  await page.reload();
  await expect(chip).toHaveCount(1);
  await page.getByRole('button', { name: 'Assign Sensors' }).click();
  await expect(place).toHaveValue('hc1.return');
  await place.selectOption('');
  await expect(chip).toHaveCount(0);
});

test('sensor places saved in one browser survive a save in another', async ({
  page,
  context
}) => {
  // tests run side by side on one mock server, so this one uses a sensor and places no other test does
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
    // the picture shows the choice at once, so wait until the gateway has it
    const stored = p.waitForResponse(
      (r) => r.url().includes('/rest/viewLevels') && r.request().method() === 'POST'
    );
    await p.getByLabel(`${sensor} (`).selectOption(place);
    await stored;
    await expect(chip(p, sensor)).toHaveCount(1);
  };
  await assign(page, 'Dallas_2_outside', 'dhw');
  await assign(other, 'Zolder', 'top');
  await page.reload();
  await expect(chip(page, 'Dallas_2_outside')).toHaveCount(1);
  await expect(chip(page, 'Zolder')).toHaveCount(1);

  // leave the mock as it was
  await page.getByRole('button', { name: 'Assign Sensors' }).click();
  await page.getByLabel('Dallas_2_outside (').selectOption('');
  await page.getByLabel('Zolder (').selectOption('');
  await expect(chip(page, 'Zolder')).toHaveCount(0);
});
