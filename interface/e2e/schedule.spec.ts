import { expect, open, test } from './fixtures';

// a CR50: read-only and without a program B (#3623)
test('a read-only program can be opened but not edited', async ({ page }) => {
  await page.route('**/rest/switchProgram**', async (route) => {
    const response = await route.fetch();
    await route.fulfill({
      response,
      json: { ...(await response.json()), rc300: false, programs: 1 }
    });
  });
  await open(page, '/dashboard/hc1');
  await expect(page.getByText('Tap a day to view its switch times.')).toBeVisible();
  await expect(page.getByText('Program B')).toHaveCount(0);

  await page.locator('.sys-sched-row').first().click();
  const dialog = page.getByRole('dialog');
  await expect(dialog.getByText('06:00')).toBeVisible();
  await expect(dialog.locator('input')).toHaveCount(0);
  await expect(dialog.getByRole('button', { name: 'Add' })).toHaveCount(0);
  await dialog.getByRole('button', { name: 'Close' }).last().click();
  await expect(dialog).toBeHidden();
});

test('an RC300 program can still be edited', async ({ page }) => {
  await open(page, '/dashboard/hc1');
  await expect(page.getByText('Program B')).toBeVisible();
  await page.locator('.sys-sched-row').first().click();
  await expect(page.getByRole('dialog').locator('input[type=time]')).toHaveCount(4);
});
