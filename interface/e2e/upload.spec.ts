import { expect, open, test } from './fixtures';

test.use({ expectedErrors: [/Failed to load resource/] });

for (const [name, answer, message] of [
  ['a lost connection', undefined, 'Upload Failed: Connection Lost'],
  ['a refused file', 503, /wrong file type/]
] as const) {
  test(`firmware upload reports ${name}`, async ({ page }) => {
    // answered here, the mock remembers a confirmed password for the other tests
    await page.route('**/rest/confirmPassword', (route) =>
      route.fulfill({ json: { confirmed: true } })
    );
    await page.route('**/rest/uploadFile*', (route) =>
      answer ? route.fulfill({ status: answer }) : route.abort()
    );
    await open(page, '/settings/version');
    await page.locator('input[type=file]').setInputFiles({
      name: 'EMS-ESP-test.bin',
      mimeType: 'application/octet-stream',
      buffer: Buffer.alloc(100)
    });
    await page.getByRole('button', { name: 'Upload', exact: true }).click();
    await expect(page.getByText(message)).toBeVisible();
  });
}
