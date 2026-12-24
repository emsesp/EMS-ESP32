import { expect, open, test } from './fixtures';

// a thermostat with another pattern than the CR50: read-only, here without a program B (#3623)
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

// a CR50: heating and setback alternate, only the times can be changed (#3623)
test('a fixed pattern keeps its modes and sends only the changed times', async ({
  page
}) => {
  await page.route('**/rest/switchProgram**', async (route) => {
    const response = await route.fetch();
    await route.fulfill({
      response,
      json: {
        ...(await response.json()),
        rc300: false,
        times_only: true,
        programs: 1
      }
    });
  });
  const writes: string[] = [];
  await page.route('**/rest/writeDeviceValue', async (route) => {
    writes.push(String(route.request().postDataJSON().v));
    await route.fulfill({ status: 200 });
  });

  await open(page, '/dashboard/hc1');
  await page.locator('.sys-sched-row').first().click();
  const dialog = page.getByRole('dialog');
  const times = dialog.locator('input[type=time]');
  await expect(times).toHaveCount(4); // 06:00 08:00 17:00 22:00
  await expect(dialog.getByRole('combobox')).toHaveCount(0);
  await expect(dialog.getByRole('button', { name: 'Remove' })).toHaveCount(2);

  const save = dialog.getByRole('button', { name: /apply/i });
  // out of order: refused
  await times.nth(0).fill('09:00');
  await save.click();
  await expect(dialog).toBeVisible();
  expect(writes).toEqual([]);

  // both later: the setback has to move first
  await times.nth(1).fill('10:00');
  await save.click();
  await expect(dialog).toBeHidden();
  expect(writes.map((w) => JSON.parse(w) as unknown)).toEqual([
    { day: 'mo', no: 1, time: '10:00', mode: 'eco', program: 1 },
    { day: 'mo', no: 0, time: '09:00', mode: 'comfort', program: 1 }
  ]);
});
