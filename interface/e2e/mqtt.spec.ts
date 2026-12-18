import { expect, open, signInToken, test } from './fixtures';

const ENDPOINT = '/rest/mqttSettings';

// the mock keeps settings in memory, so put them back for the next test and for `pnpm standalone`
let original: unknown;

test.describe.configure({ mode: 'serial' });

test.beforeEach(async ({ request }) => {
  original = await (await request.get(ENDPOINT)).json();
});

test.afterEach(async ({ request, baseURL }) => {
  await request.post(ENDPOINT, {
    data: original,
    headers: { Authorization: `Bearer ${await signInToken(baseURL!)}` }
  });
});

test('saves a changed port', async ({ page }) => {
  await open(page, '/settings/mqtt');
  const port = page.getByLabel('Port', { exact: true });
  await expect(port).toHaveValue('1883');

  await port.fill('1884');
  await expect(page.getByText('1 changed setting')).toBeVisible();

  const [saved] = await Promise.all([
    page.waitForRequest((r) => r.method() === 'POST' && r.url().endsWith(ENDPOINT)),
    page.getByRole('button', { name: 'Save' }).click()
  ]);
  expect(saved.postDataJSON()).toMatchObject({ port: 1884, host: '192.168.1.4' });
  await expect(page.getByText('1 changed setting')).toBeHidden();

  await page.reload({ waitUntil: 'commit' });
  await expect(page.getByLabel('Port', { exact: true })).toHaveValue('1884');
});

test('does not save an invalid port', async ({ page }) => {
  await open(page, '/settings/mqtt');
  let posted = false;
  page.on('request', (r) => {
    if (r.method() === 'POST' && r.url().endsWith(ENDPOINT)) posted = true;
  });

  await page.getByLabel('Port', { exact: true }).fill('70000');
  await page.getByRole('button', { name: 'Save' }).click();

  await expect(page.getByText('Must be between 0 and 65535')).toBeVisible();
  await expect(page.getByLabel('Port', { exact: true })).toBeFocused();
  expect(posted).toBe(false);
});

test('discards changes', async ({ page }) => {
  await open(page, '/settings/mqtt');
  const host = page.getByLabel('Broker Address');

  await host.fill('broker.example');
  await page.getByRole('button', { name: 'Discard' }).click();

  await expect(host).toHaveValue('192.168.1.4');
  await expect(page.getByText('1 changed setting')).toBeHidden();
});
