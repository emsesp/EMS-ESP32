import { expect, open, test } from './fixtures';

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
