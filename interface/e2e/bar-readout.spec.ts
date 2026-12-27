import { expect, test } from './fixtures';

// the line under the bars of the Energy, Starts and Spot Price cards follows the mouse or a finger #3652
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

test('the card keeps its height on a day the burner did not run', async ({
  page
}) => {
  // the burner counters in place of the compressor ones, with a day without a run and one without data
  await page.route(/energyHistory\?period=day/, async (route) => {
    const response = await route.fetch();
    const json = (await response.json()) as {
      counters: string[];
      present: string[];
      points: { v: (number | null)[] }[];
    };
    const burner = ['burn_starts', 'burn_min', 'heat_starts', 'heat_min'];
    json.present = [
      ...json.present.filter((id) => !id.startsWith('comp_')),
      ...burner
    ];
    json.points.forEach(({ v }, day) =>
      burner.forEach((id, i) => {
        v[json.counters.indexOf(id)] =
          day === 4 ? 0 : day === 5 ? null : [10, 200, 8, 150][i]!;
      })
    );
    await route.fulfill({ response, json });
  });
  await page.goto('/dashboard');
  const card = cardOf(page, 'Starts & Run Time');
  await card.getByText('Burner', { exact: true }).click();
  const chart = card.locator('.sys-energy-hist-chart svg');
  const line = card.locator('.sys-bar-readout');
  // a day without a run has no bar to hover over
  const point = async (day: number) => {
    const box = (await chart.boundingBox())!;
    const days = await chart.locator('g').count();
    await chart.hover({
      position: { x: (box.width * (day + 0.5)) / days, y: box.height / 2 }
    });
  };
  await point(3);
  await expect(line).toContainText('Hot Water');
  const height = (await card.boundingBox())!.height;
  for (const day of [4, 5]) {
    await point(day);
    await expect(line).not.toContainText('Hot Water');
    expect((await card.boundingBox())!.height, `day ${day}`).toBe(height);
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
  test('sliding a finger along the chart shows one day after the other', async ({
    page
  }) => {
    await page.goto('/dashboard');
    const card = cardOf(page, 'Energy Use');
    const line = card.locator('.sys-bar-readout b');
    const chart = card.locator('.sys-energy-hist-chart svg');
    await chart.scrollIntoViewIfNeeded();
    const box = (await chart.boundingBox())!;
    const cdp = await page.context().newCDPSession(page);
    const touch = (type: 'touchStart' | 'touchMove', part: number) =>
      cdp.send('Input.dispatchTouchEvent', {
        type,
        touchPoints: [{ x: box.x + box.width * part, y: box.y + box.height - 10 }]
      });
    await touch('touchStart', 0.1);
    let before = await line.innerText();
    for (const part of [0.3, 0.5, 0.7]) {
      await touch('touchMove', part);
      await expect(line).not.toHaveText(before);
      before = await line.innerText();
    }
    await cdp.send('Input.dispatchTouchEvent', {
      type: 'touchEnd',
      touchPoints: []
    });
    await expect(page.getByRole('dialog')).toHaveCount(0);
  });
});
