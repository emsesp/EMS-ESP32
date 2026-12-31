import { expect, test } from './fixtures';

const LOGO = 'img.st-bbq';

// what the firmware sends, the mock's own state is shared between the tests
const setStatus = (
  page: import('@playwright/test').Page,
  values: () => Record<string, string | boolean | undefined>
) =>
  page.route('**/rest/systemStatus', async (route) => {
    const response = await route.fetch();
    await route.fulfill({
      response,
      json: { ...((await response.json()) as object), ...values() }
    });
  });

test('nothing about certificates without a key in the firmware', async ({
  page
}) => {
  await setStatus(page, () => ({ gateway_status: undefined }));
  await page.goto('/status/hardwarestatus');
  await expect(page.locator(LOGO)).toBeVisible();
  await expect(page.getByText('Gateway Certificate')).toHaveCount(0);
});

test('a verified gateway', async ({ page }) => {
  await setStatus(page, () => ({
    official_build: true,
    gateway_status: 'verified',
    gateway_model: 'E32V2'
  }));
  await page.goto('/status/hardwarestatus');
  await expect(page.getByText('Verified BBQKees Gateway E32V2')).toBeVisible();
  await expect(page.locator(LOGO)).toBeVisible();
  await expect(page.getByRole('button', { name: 'Add' })).toHaveCount(0);

  await page.goto('/help');
  await expect(page.locator('.summary')).toContainText('gateway verified (E32V2)');
  await expect(page.locator('.summary')).not.toContainText('custom build');
});

test('the summary for a bug report names a custom build', async ({ page }) => {
  await setStatus(page, () => ({ official_build: false }));
  await page.goto('/help');
  await expect(page.locator('.summary')).toContainText(', custom build');
});

test('an unverified board has no BBQKees name or logo', async ({ page }) => {
  await setStatus(page, () => ({
    gateway_status: 'unverified',
    gateway_model: '',
    model: '',
    board: 'CUSTOM'
  }));
  await page.goto('/status/hardwarestatus');
  await expect(page.getByText('Unverified hardware')).toBeVisible();
  await expect(page.getByText('contact your seller')).toBeVisible();
  await expect(page.locator(LOGO)).toHaveCount(0);
  await expect(page.getByRole('link', { name: 'online help' })).toHaveCount(0);
  await expect(page.locator('.main')).not.toContainText('BBQKees');
});

test.describe(() => {
  test.use({ expectedErrors: [/status of 400/] });

  test('adding a certificate', async ({ page }) => {
    let added = false;
    await setStatus(page, () => ({
      gateway_status: added ? 'verified' : 'unregistered',
      gateway_model: added ? 'E32V2' : '',
      gateway_mac: 'A4:CF:12:34:56:78'
    }));
    await page.route('**/api', async (route) => {
      const { cmd, data } = route.request().postDataJSON() as Record<string, string>;
      expect(cmd).toBe('gatewaycert');
      added = data === 'EMSESP-GW1|good';
      await route.fulfill({ status: added ? 200 : 400, json: {} });
    });

    await page.goto('/status/hardwarestatus');
    await expect(page.getByText('not yet registered')).toBeVisible();
    await expect(page.locator(LOGO)).toBeVisible();
    await expect(page.getByRole('link', { name: 'online help' })).toHaveAttribute(
      'href',
      'https://docs.emsesp.org/Gateway-Certificate'
    );
    await page.getByRole('button', { name: 'Add' }).click();

    const dialog = page.getByRole('dialog');
    await expect(dialog.getByText('A4:CF:12:34:56:78')).toBeVisible();
    await dialog.getByRole('textbox').fill('wrong');
    await dialog.getByRole('button', { name: 'Save' }).click();
    await expect(dialog.getByText('not valid for this gateway')).toBeVisible();

    await dialog.getByRole('textbox').fill(' EMSESP-GW1|\ngood ');
    await dialog.getByRole('button', { name: 'Save' }).click();
    await expect(dialog).toHaveCount(0);
    await expect(page.getByText('Verified BBQKees Gateway E32V2')).toBeVisible();
  });
});
