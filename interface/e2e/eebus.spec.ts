import { expect, open, test } from './fixtures';

// the tests share the gateway of the mock API
test.describe.configure({ mode: 'serial' });

// msgpack of { nodes: [] }
const NO_VALUES = Buffer.from([0x81, 0xa5, ...Buffer.from('nodes'), 0x90]);

test('does not pair when the found devices changed while asking', async ({
  page
}) => {
  const written: unknown[] = [];
  page.on('request', (r) => {
    if (r.url().includes('writeDeviceValue')) written.push(r.postDataJSON());
  });

  await open(page, '/dashboard');
  const card = page.locator('.sys-tile', { hasText: 'EEBUS' });
  await card.getByRole('button', { name: 'Search' }).click();
  const pair = card.getByRole('button', { name: 'Pair', exact: true }).first();
  await expect(card.getByRole('progressbar')).toBeVisible();
  // the mock finds the devices after 8 s, the card asks every 5 s
  await pair.click({ timeout: 20000 });

  await page.route(/deviceData\?id=15/, (route) =>
    route.fulfill({ contentType: 'application/msgpack', body: NO_VALUES })
  );
  await page
    .getByRole('dialog')
    .getByRole('button', { name: 'Pair', exact: true })
    .click();
  await expect(page.getByText('has changed')).toBeVisible();
  expect(written).toEqual([{ id: 15, c: 'eebuspairing', v: 'search' }]);
});

test('shows the card when its values are added after the page was opened', async ({
  page
}) => {
  // the first list of names is still empty (msgpack [])
  await page.route(
    /deviceEntities\?id=15/,
    (route) =>
      route.fulfill({
        contentType: 'application/msgpack',
        body: Buffer.from([0x90])
      }),
    { times: 1 }
  );
  await open(page, '/dashboard');
  await expect(page.locator('.sys-tile', { hasText: 'EEBUS' })).toBeVisible({
    timeout: 20000 // the page reloads every 15 s
  });
});

test('asks before pairing and unpairing on the Devices page and in the lists of the Dashboard', async ({
  page
}) => {
  test.setTimeout(60000);
  const written: unknown[] = [];
  page.on('request', (r) => {
    if (r.url().includes('writeDeviceValue')) written.push(r.postDataJSON());
  });
  const dialog = page.getByRole('dialog');
  const choose = async (value: string) => {
    await page.getByText('EEBUS pairing').first().click();
    await dialog.getByRole('button', { name: 'Value' }).click();
    await page.getByRole('option', { name: value, exact: true }).click();
    await dialog.getByRole('button', { name: /Run|Update/ }).click();
  };

  await open(page, '/devices?device=15');
  await choose('search'); // doesn't ask
  await expect.poll(() => written.length).toBe(1);

  await expect(async () => {
    await page.reload();
    await expect(page.getByText('Demo-ControlBox-1')).toBeVisible({ timeout: 1000 });
  }).toPass({ timeout: 20000 });
  await choose('pair 1');
  await expect(dialog.getByText('0102 0304 0506')).toBeVisible();
  await dialog.getByRole('button', { name: 'Pair', exact: true }).click();
  await expect.poll(() => written.length).toBe(2);

  await choose('unpair');
  await expect(dialog.getByText('Demo-ControlBox-1')).toBeVisible();
  await dialog.getByRole('button', { name: 'Cancel' }).click();
  expect(written).toHaveLength(2);

  await open(page, '/dashboard');
  await page.getByRole('link', { name: 'page from EEBUS' }).click();
  await page.getByRole('button', { name: 'All Values' }).click();
  await page.getByRole('button', { name: 'EEBUS pairing', exact: true }).click();
  await page.getByRole('option', { name: 'Unpair', exact: true }).click();
  await page.getByRole('button', { name: /Save|Apply/ }).click();
  await expect(dialog.getByText('Demo-ControlBox-1')).toBeVisible();
  expect(written).toHaveLength(2);
  await dialog.getByRole('button', { name: 'Unpair', exact: true }).click();
  await expect.poll(() => written.length).toBe(3);
  expect(written[2]).toEqual({ id: 15, c: 'eebuspairing', v: 'unpair' });
});
