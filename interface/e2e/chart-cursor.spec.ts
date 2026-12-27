import { expect, test } from './fixtures';

// the cursor of the line charts and of today's time program, moved with a finger or the mouse
const cardOf = (page: import('@playwright/test').Page, title: string) =>
  page.locator('.sys-card', { has: page.getByText(title, { exact: true }) });

// changes a value of the mock API in its msgpack answers, where a short text starts with its length
const patchValues = (
  page: import('@playwright/test').Page,
  from: string | RegExp,
  to: string
) =>
  page.route(/\/rest\/device(Data|Entities)/, async (route) => {
    const response = await route.fetch();
    const body = (await response.body()).toString('latin1').replace(from, to);
    await route.fulfill({ response, body: Buffer.from(body, 'latin1') });
  });

test.describe('touch', () => {
  test.use({ hasTouch: true, viewport: { width: 390, height: 844 } });

  test('scrolling the page over a chart leaves nothing chosen', async ({ page }) => {
    await page.clock.setFixedTime(new Date().setHours(12, 0, 0, 0)); // not in the part touched
    await page.goto('/dashboard');
    await page.waitForLoadState('networkidle'); // the cards don't move anymore
    const cdp = await page.context().newCDPSession(page);
    const touch = (type: 'touchStart' | 'touchMove' | 'touchEnd', x = 0, y = 0) =>
      cdp.send('Input.dispatchTouchEvent', {
        type,
        touchPoints: type === 'touchEnd' ? [] : [{ x, y }]
      });
    for (const [title, plot] of [
      ['Time Program', '.sys-sched-week'],
      ['Energy Use', '.sys-energy-hist-chart svg'],
      ['Temperature History', 'svg[style]']
    ] as const) {
      const card = cardOf(page, title);
      const chart = card.locator(plot);
      const line = card.locator('.sys-bar-readout');
      await chart.evaluate((e) => e.scrollIntoView({ block: 'center' }));
      const box = (await chart.boundingBox())!;
      const now = await line.innerText();
      const [x, y] = [box.x + 100, box.y + 40];
      await touch('touchStart', x, y);
      await expect(line, title).not.toHaveText(now, { useInnerText: true });
      for (let i = 1; i <= 8; i++) await touch('touchMove', x, y - i * 10);
      await touch('touchEnd');
      await expect(line, title).toHaveText(now, { useInnerText: true });
      expect((await chart.boundingBox())!.y, title).toBeLessThan(box.y); // it did scroll
    }
  });

  test('a day that was opened does not stay chosen', async ({ page }) => {
    await page.clock.setFixedTime(new Date().setHours(12, 0, 0, 0)); // not in the part touched
    await page.goto('/dashboard');
    await page.waitForLoadState('networkidle'); // the cards don't move anymore
    const card = cardOf(page, 'Time Program');
    const line = card.locator('.sys-bar-readout');
    const now = await line.innerText();
    await card
      .locator('.sys-sched-track')
      .first()
      .tap({ position: { x: 5, y: 5 } });
    await page.getByRole('dialog').getByRole('button', { name: 'Cancel' }).click();
    await expect(line).toHaveText(now, { useInnerText: true });
  });

  test('sliding a finger moves the cursor of the line charts', async ({ page }) => {
    await page.goto('/dashboard');
    const cdp = await page.context().newCDPSession(page);
    for (const [title, plot] of [
      ['Heat Curve', '.sys-curve svg g[style]'],
      ['Heat Loss of the House', '.sys-curve svg g[style]'],
      ['Temperature History', 'svg[style]']
    ] as const) {
      const card = cardOf(page, title);
      const line = card.locator('.sys-bar-readout');
      await card.locator(plot).scrollIntoViewIfNeeded();
      const box = (await card.locator(plot).boundingBox())!;
      const touch = (type: 'touchStart' | 'touchMove', part: number) =>
        cdp.send('Input.dispatchTouchEvent', {
          type,
          touchPoints: [{ x: box.x + box.width * part, y: box.y + box.height * 0.6 }]
        });
      const height = (await card.boundingBox())!.height;
      await touch('touchStart', 0.15);
      let before = await line.innerText();
      for (const part of [0.25, 0.35, 0.45]) {
        await touch('touchMove', part);
        await expect(line, title).not.toHaveText(before);
        before = await line.innerText();
      }
      expect((await card.boundingBox())!.height, title).toBe(height);
      await cdp.send('Input.dispatchTouchEvent', {
        type: 'touchEnd',
        touchPoints: []
      });
    }
  });
});

test('pointing at the dot of the heat curve shows the flow temperature of now', async ({
  page
}) => {
  await page.goto('/dashboard');
  const card = cardOf(page, 'Heat Curve');
  const line = card.locator('.sys-bar-readout');
  const now = await line.innerText();
  await card.locator('.sys-curve svg g[style]').hover({ position: { x: 9, y: 9 } });
  await expect(line).not.toHaveText(now);
  await card.locator('.sys-curve-dot').hover();
  await expect(line).toHaveText(now);
});

test('the dot of the heat curve can be pointed at below -20 degrees too', async ({
  page
}) => {
  await patchValues(page, /\xcb.{8}(?=.{1,12}damped outdoor)/s, '\xe9'); // -23
  await page.goto('/dashboard');
  const card = cardOf(page, 'Heat Curve');
  const line = card.locator('.sys-bar-readout');
  await expect(line).toContainText('-23°C');
  const now = await line.innerText();
  await card.locator('.sys-curve svg g[style]').hover({ position: { x: 99, y: 9 } });
  await expect(line).not.toHaveText(now);
  await card.locator('.sys-curve-dot').hover();
  await expect(line).toHaveText(now);
});

test('the heat curve card keeps its height when no heat is asked for', async ({
  page
}) => {
  await patchValues(page, /v.(?=\xa1[nu].{1,12}hc1 target flow)/s, 'v\x00');
  await page.goto('/dashboard');
  const card = cardOf(page, 'Heat Curve');
  await expect(card.locator('.sys-curve svg')).toBeVisible();
  await expect(card.locator('.sys-curve-dot')).toHaveCount(0);
  const height = (await card.boundingBox())!.height;
  await card.locator('.sys-curve svg g[style]').hover();
  await expect(card.locator('.sys-bar-readout')).toContainText('flow at');
  expect((await card.boundingBox())!.height).toBe(height);
});

test('the temperature history shows the time of now without a cursor', async ({
  page
}) => {
  await page.clock.setFixedTime(new Date().setHours(23, 47, 0, 0));
  await page.goto('/dashboard');
  const card = cardOf(page, 'Temperature History');
  const line = card.locator('.sys-bar-readout');
  await expect(line).toContainText(':47');
  await card.locator('svg[style]').hover();
  await expect(line).not.toContainText(':47');
});

test('the time program shows the switch times of the part pointed at', async ({
  page
}) => {
  await page.clock.setFixedTime(new Date().setHours(12, 0, 0, 0));
  await page.goto('/dashboard/hc1');
  const weekend = [0, 6].includes(new Date().getDay());
  const today = page.locator('.sys-sched-today');
  const line = today.locator('.sys-bar-readout');
  const now = weekend ? '08:00–22:00 Comfort' : '08:00–17:00 Eco';
  await expect(line).toHaveText(now);
  await today.locator('.sys-sched-track').hover({ position: { x: 5, y: 5 } });
  await expect(line).toHaveText(weekend ? '00:00–08:00 Eco' : '00:00–06:00 Eco');
  await page.mouse.move(0, 0);
  await expect(line).toHaveText(now);
});

test('every day of the time program can be pointed at, in each program and circuit', async ({
  page
}) => {
  await page.goto('/dashboard');
  const card = cardOf(page, 'Time Program');
  const line = card.locator('.sys-bar-readout');
  const pointAtAll = async (what: string) => {
    for (const [i, day] of [
      [0, 'Mon'],
      [2, 'Wed'],
      [6, 'Sun']
    ] as const) {
      const row = card.locator('.sys-sched-row').nth(i);
      await row.locator('.sys-sched-track').hover({ position: { x: 5, y: 5 } });
      await expect(line, what).toHaveText(
        new RegExp(`^${day}00:00–\\d\\d:\\d\\d (On|Off|Eco|Comfort|[\\d.]+ °C)$`)
      );
      await expect(row.locator('.sys-sched-seg').first(), what).toHaveCSS(
        'opacity',
        '1'
      );
      await expect(
        card.locator('.sys-sched-seg[style*="opacity: 1"]'),
        what
      ).toHaveCount(1);
    }
    await page.mouse.move(0, 0);
  };
  await expect(line).not.toBeEmpty(); // the running part of today
  const height = (await card.boundingBox())!.height;
  await pointAtAll('program A');
  expect((await card.boundingBox())!.height).toBe(height);
  await card.getByText('Program B', { exact: true }).click();
  await pointAtAll('program B');
  await expect(line).toBeEmpty(); // it is not the one that is running
  for (const circuit of ['HC 2', 'DHW', 'Circ.']) {
    await card.getByText(circuit, { exact: true }).click();
    await pointAtAll(circuit);
  }
});
