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
  // the thermostat of the mock API has a program for Monday, the card shows only the one of today
  const day = ['su', 'mo', 'tu', 'we', 'th', 'fr', 'sa'][new Date().getDay()];
  await patchValues(page, '\xae00 mo 00:00 T1', `\xb0${day} 08:00c 22:00e`);
  await page.goto('/dashboard/hc1');
  const today = page.locator('.sys-sched-today');
  const line = today.locator('.sys-bar-readout');
  await expect(line).toHaveText('08:00–22:00 Comfort');
  await today.locator('.sys-sched-track').hover({ position: { x: 5, y: 5 } });
  await expect(line).toHaveText('00:00–08:00 Eco');
  await page.mouse.move(0, 0);
  await expect(line).toHaveText('08:00–22:00 Comfort');
});
