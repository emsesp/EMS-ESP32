import { expect, test } from './fixtures';

// the other cards stay in their column while the Temperature History card is used, and it is only as tall as
// the tab it shows #3648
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
      expect(
        (await places()).map(([x]) => x),
        tab
      ).toEqual(before.map(([x]) => x));
      const gap = await card.evaluate(
        (c) =>
          c.getBoundingClientRect().bottom -
          Math.max(
            ...Array.from(c.querySelectorAll('.sys-temps-legend button, p'))
              .filter((el) => getComputedStyle(el).visibility === 'visible')
              .map((el) => el.getBoundingClientRect().bottom)
          )
      );
      expect(gap, `empty space below ${tab}`).toBeLessThan(40);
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

test('the heat loss is on Home and can be hidden and shown again', async ({
  page
}) => {
  await page.goto('/dashboard');
  const card = page.locator('.sys-card', { hasText: 'Heat Loss of the House' });
  await expect(card).toContainText('W/K');
  // a hidden card doesn't load its days, it still has to be there in Edit layout
  const key = 'state:dashboard-hidden:admin';
  await page.evaluate((k) => localStorage.setItem(k, '["loss"]'), key);
  await page.reload();
  await expect(page.locator('.sys-card', { hasText: 'Energy Use' })).toBeVisible();
  await expect(card).toHaveCount(0);
  await page.getByRole('button', { name: 'Edit layout' }).click();
  await expect(card).toBeVisible();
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

// send of useRequest is a new function on every render: as an effect dependency it requests again after every answer
test('the cards load their data once, not in a loop', async ({ page }) => {
  const counts: Record<string, number> = {};
  page.on('request', (request) => {
    const { pathname, search } = new URL(request.url());
    if (pathname.startsWith('/rest/'))
      counts[pathname + search] = (counts[pathname + search] ?? 0) + 1;
  });
  await page.goto('/dashboard');
  await expect(page.locator('.sys-card').first()).toBeVisible();
  await page.waitForTimeout(3000);
  expect(counts['/rest/price']).toBeGreaterThan(0);
  expect(counts['/rest/energyHistory?period=heat']).toBeGreaterThan(0);
  expect(Object.entries(counts).filter(([, n]) => n > 3)).toEqual([]);
});

test('a hidden tab stops polling and catches up when it is shown', async ({
  page
}) => {
  let requests = 0;
  page.on('request', (r) => {
    if (new URL(r.url()).pathname === '/rest/activity') requests++;
  });
  const setHidden = (hidden: boolean) =>
    page.evaluate((h) => {
      Object.defineProperty(document, 'hidden', { value: h, configurable: true });
      document.dispatchEvent(new Event('visibilitychange'));
    }, hidden);
  await page.clock.install();
  await page.goto('/status/activity');
  await expect.poll(() => requests).toBeGreaterThan(0);
  await setHidden(true);
  const before = requests;
  await page.clock.runFor(30000);
  expect(requests).toBe(before);
  await setHidden(false);
  await expect.poll(() => requests).toBe(before + 1);
});

test.describe('when the gateway is busy', () => {
  test.use({ expectedErrors: [/503/] });
  test('the heat loss card comes back after a failed request', async ({ page }) => {
    let requests = 0;
    await page.route('**/rest/energyHistory?period=heat', (route) =>
      ++requests === 1 ? route.fulfill({ status: 503 }) : route.continue()
    );
    await page.clock.install();
    await page.goto('/dashboard');
    await expect.poll(() => requests).toBe(1);
    const card = page.locator('.sys-card', { hasText: 'Heat Loss of the House' });
    await expect(card).toHaveCount(0);
    await page.clock.fastForward('05:01');
    await expect(card).toBeVisible();
  });
});
