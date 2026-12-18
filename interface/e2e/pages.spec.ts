import { ROUTES, expect, open, test } from './fixtures';

for (const route of ROUTES) {
  test(`${route} opens without errors`, async ({ page }) => {
    await open(page, route);
    await expect(page.locator('.main')).not.toBeEmpty();
    // let the page's first requests finish, so their errors are caught
    await page.waitForTimeout(500);
  });
}
