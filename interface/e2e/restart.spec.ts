import { expect, open, test } from './fixtures';

const NORMAL = 0;
const PENDING_RESTART = 4;

// requests fail on purpose, the browser and alova log each of them
test.use({ expectedErrors: [/Failed to load resource|^Network Error$/] });

// restarts from the Status page. The answer is a status, or undefined for a request that fails
const restart = async (
  page: import('@playwright/test').Page,
  answer: () => number | undefined
) => {
  await open(page, '/status');
  await page.getByRole('button', { name: 'Restart' }).click();
  // the mock's restart changes the status for the other tests too
  await page.route('**/api', (route) => route.fulfill({ status: 200 }));
  await page.route('**/rest/systemStatus', (route) => {
    const status = answer();
    return status === undefined
      ? route.abort()
      : route.fulfill({ json: { status } });
  });
  await page.getByRole('dialog').getByRole('button', { name: 'Restart' }).click();
  await expect(page.locator('.sysmon')).toBeVisible();
};

// one second at a time, so each check is answered before the next
const seconds = async (page: import('@playwright/test').Page, count: number) => {
  for (let i = 0; i < count; i++) {
    await page.clock.runFor(1000);
  }
};

test('a failed check only shows an error after a minute without an answer', async ({
  page
}) => {
  await page.clock.install();
  let failed = 0;
  let online = false;
  await restart(page, () => {
    if (online) return PENDING_RESTART;
    failed++;
    return undefined;
  });
  const error = page.getByText('Network Error');
  await seconds(page, 30);
  expect(failed).toBeGreaterThan(5);
  await expect(error).toBeHidden();
  await seconds(page, 40);
  await expect(error).toBeVisible();
  // it answers again
  online = true;
  await seconds(page, 2);
  await expect(error).toBeHidden();
});

test('no more checks while the page reloads', async ({ page }) => {
  let checks = 0;
  await restart(page, () => {
    checks++;
    return NORMAL;
  });
  // a slow network: the reload never gets an answer
  let reloads = 0;
  await page.route(
    (url) => url.pathname === '/',
    () => {
      reloads++;
    }
  );
  await expect.poll(() => reloads).toBe(1);
  // real time, the page's clock can't be driven while it reloads
  await new Promise((resolve) => setTimeout(resolve, 3000));
  expect(checks).toBe(1);
});
