import { expect, open, test } from './fixtures';

test('removes the crash dump', async ({ page }) => {
  // answered here, the mock would keep it erased for the other tests
  let coredump = 'task=loopTask pc=0x4012293f';
  await page.route('**/rest/systemStatus', async (route) => {
    const response = await route.fetch();
    await route.fulfill({ json: { ...(await response.json()), coredump } });
  });
  await page.route('**/api', async (route) => {
    expect(route.request().postDataJSON()).toMatchObject({
      device: 'system',
      cmd: 'coredump'
    });
    coredump = '';
    await route.fulfill({ status: 200 });
  });

  await open(page, '/settings/downloadUpload');
  await page.getByRole('button', { name: 'Crash Dump: Remove' }).click();
  await page
    .getByRole('dialog')
    .getByRole('button', { name: 'Remove', exact: true })
    .click();

  await expect(page.getByRole('dialog')).toBeHidden();
  await expect(page.getByRole('button', { name: /Crash Dump/ })).toHaveCount(0);
});
