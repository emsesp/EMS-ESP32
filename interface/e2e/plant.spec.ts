import { expect, open, test } from './fixtures';

test('the Schematic page shows the plant and opens the pages of its parts', async ({
  page
}) => {
  await open(page, '/dashboard/plant');
  const picture = page.locator('svg.sys-plant-svg');
  await expect(picture).toBeVisible();
  await expect(picture).toHaveClass(/wide/);
  // the name of the page is only in its header, with a line of help below it
  await expect(page.getByRole('heading', { name: 'Schematic' })).toBeVisible();
  await expect(page.locator('.sys-tile-head')).toHaveCount(0);
  await expect(page.locator('.sys-sub')).toContainText('Click on a part');
  await picture.getByRole('link', { name: 'Heating Circuit 1' }).click();
  await expect(page).toHaveURL(/\/dashboard\/hc1$/);
});

test('the Schematic page stacks its parts on a phone', async ({ page }) => {
  await page.setViewportSize({ width: 375, height: 812 });
  await open(page, '/dashboard/plant');
  const picture = page.locator('svg.sys-plant-svg');
  await expect(picture).toBeVisible();
  await expect(picture).not.toHaveClass(/wide/);
  // the picture fits the screen
  const box = (await picture.boundingBox())!;
  expect(box.x + box.width).toBeLessThanOrEqual(375);
});
