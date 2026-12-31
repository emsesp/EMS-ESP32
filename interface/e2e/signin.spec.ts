import { expect, test } from './fixtures';

test.use({ signedIn: false });

test.beforeEach(async ({ page }) => {
  await page.goto('/');
});

test('signs in with the default admin account', async ({ page }) => {
  await page.getByLabel('Username').fill('admin');
  await page.getByLabel('Password', { exact: true }).fill('admin');
  await page.getByRole('button', { name: 'Sign in' }).click();

  await expect(page.locator('.main')).toBeVisible();
  expect(
    await page.evaluate(() => localStorage.getItem('access_token'))
  ).toBeTruthy();
});

test.describe(() => {
  test.use({ expectedErrors: [/status of 401/] });

  // the mock accepts any password, so answer like the firmware does
  test('rejects a wrong password', async ({ page }) => {
    await page.route('**/rest/signIn', (route) => route.fulfill({ status: 401 }));
    await page.getByLabel('Username').fill('admin');
    await page.getByLabel('Password', { exact: true }).fill('wrong');
    await page.getByRole('button', { name: 'Sign in' }).click();

    await expect(page.getByText('Incorrect Username or Password')).toBeVisible();
    await expect(page.locator('.main')).toHaveCount(0);
  });
});

test.describe(() => {
  test.use({ expectedErrors: [/status of 403/] });

  test('shows why a host name is refused', async ({ page }) => {
    const reason = "EMS-ESP can't be opened as ems-esp.fritz.box.";
    await page.route('**/rest/signIn', (route) =>
      route.fulfill({ status: 403, contentType: 'text/plain', body: reason })
    );
    await page.getByLabel('Username').fill('admin');
    await page.getByLabel('Password', { exact: true }).fill('admin');
    await page.getByRole('button', { name: 'Sign in' }).click();

    await expect(page.getByText(reason)).toBeVisible();
  });
});

test('requires both fields', async ({ page }) => {
  await page.getByRole('button', { name: 'Sign in' }).click();

  await expect(page.getByText('username Is Required')).toBeVisible();
  await expect(page.getByText('password Is Required')).toBeVisible();
});
