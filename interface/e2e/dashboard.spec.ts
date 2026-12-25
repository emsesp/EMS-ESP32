import { expect, test } from './fixtures';

// the other cards stay where they are while the Temperature History card is used
for (const width of [700, 1050, 1400, 2100]) {
  test(`cards don't move when switching the temperatures at ${width}px`, async ({
    page
  }) => {
    await page.setViewportSize({ width, height: 1000 });
    await page.goto('/dashboard');
    const card = page.locator('.sys-card', {
      has: page.locator('.sys-temps-groups')
    });
    const tabs = card.locator('.sys-temps-groups');
    await expect(tabs).toBeVisible();
    // against the grid, as the page may scroll
    const places = () =>
      page.locator('.sys-card').evaluateAll((cards) =>
        cards.map((c) => {
          const box = c.getBoundingClientRect();
          const grid = c.parentElement!.getBoundingClientRect();
          return [box.x - grid.x, box.y - grid.y].map(Math.round);
        })
      );
    await page.waitForTimeout(1500); // the cards load their data and are placed

    const before = await places();
    // pointing in the chart, before anything is clicked
    const chart = card.locator('svg[viewBox="0 0 340 170"]');
    for (const x of [30, 90, 150, 210]) {
      await chart.hover({ position: { x, y: 60 } });
      await page.waitForTimeout(200); // cards are placed after a change
      expect(await places(), `pointing at ${x}`).toEqual(before);
    }

    for (const tab of ['Hot Water', 'Heat Pump', 'Heating']) {
      await tabs.getByText(tab, { exact: true }).click();
      await page.waitForTimeout(200);
      expect(await places(), tab).toEqual(before);
    }
  });
}

test('cards stay in their column when another card is folded', async ({ page }) => {
  await page.setViewportSize({ width: 1400, height: 1000 });
  await page.goto('/dashboard');
  await expect(page.locator('.sys-temps-groups')).toBeVisible();
  await page.waitForTimeout(1500);
  const columns = () =>
    page
      .locator('.sys-card')
      .evaluateAll((cards) => cards.map((c) => (c as HTMLElement).style.gridColumn));
  const before = await columns();
  await page
    .locator('.sys-card', { hasText: 'Energy Use' })
    .locator('[aria-expanded]')
    .first()
    .click();
  await page.waitForTimeout(300);
  await expect(page.locator('.sys-tile-collapsed')).toHaveCount(1);
  expect(await columns()).toEqual(before);
});

// the day bars can't take focus, so the browser drew a focus ring on Cancel
test('the hide day dialog opens without a focus ring', async ({ page }) => {
  await page.goto('/dashboard');
  await page
    .locator('.sys-card', { hasText: 'Energy Use' })
    .locator('svg g[style*="pointer"]')
    .first()
    .click();
  const cancel = page.getByRole('dialog').getByRole('button', { name: 'Cancel' });
  await expect(cancel).toBeVisible();
  await expect(page.locator('dialog.dialog:focus')).toHaveCount(1);
  await expect(page.locator('.btn:focus-visible')).toHaveCount(0);
  await page.keyboard.press('Tab');
  await expect(cancel).toBeFocused();
  await page.keyboard.press('Escape');
  await expect(cancel).toHaveCount(0);
});
