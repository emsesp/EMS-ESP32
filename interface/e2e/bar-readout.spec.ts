import { expect, test } from './fixtures';

// the line under the bars of the Energy, Starts and Spot Price cards follows the mouse or a tap #3652
const cardOf = (page: import('@playwright/test').Page, title: string) =>
  page.locator('.sys-card', { has: page.getByText(title, { exact: true }) });

test('pointing at a bar shows its values', async ({ page }) => {
  await page.clock.setFixedTime(new Date().setHours(12, 0, 0, 0)); // the hour must not change meanwhile
  await page.goto('/dashboard');
  for (const [title, bars] of [
    ['Energy Use', '.sys-energy-hist-chart g'],
    ['Starts & Run Time', '.sys-energy-hist-chart g'],
    ['Spot Price', '.sys-price-bar']
  ] as const) {
    const card = cardOf(page, title);
    const line = card.locator('.sys-bar-readout');
    await expect(line, title).toBeVisible();
    const latest = await line.innerText();
    const height = (await card.boundingBox())!.height;
    await card.locator(bars).nth(2).hover();
    await expect(line, title).not.toHaveText(latest);
    expect((await card.boundingBox())!.height, title).toBe(height);
    await page.mouse.move(0, 0);
    await expect(line, title).toHaveText(latest, { useInnerText: true });
  }
});

test.describe('touch', () => {
  test.use({ hasTouch: true, viewport: { width: 390, height: 844 } });

  test('the first tap on a day shows its values, the second asks to hide it', async ({
    page
  }) => {
    await page.goto('/dashboard');
    const card = cardOf(page, 'Energy Use');
    const line = card.locator('.sys-bar-readout');
    await expect(line).toBeVisible();
    const latest = await line.innerText();
    const day = card.locator('.sys-energy-hist-chart g').nth(2);
    await day.tap();
    await expect(line).not.toHaveText(latest);
    await expect(page.getByRole('dialog')).toHaveCount(0);
    await day.tap();
    await expect(page.getByRole('dialog')).toBeVisible();
  });
});
