import { defineConfig, devices } from '@playwright/test';

const CI = !!process.env.CI;

// Runs the WebUI against the mock API, the same setup as `pnpm standalone`.
// A running `pnpm standalone` is reused locally; CI starts fresh servers.
export default defineConfig({
  testDir: 'e2e',
  fullyParallel: true,
  forbidOnly: CI,
  retries: CI ? 1 : 0,
  reporter: CI ? [['github'], ['list']] : 'list',
  use: {
    baseURL: 'http://localhost:3000',
    locale: 'en-GB',
    trace: 'retain-on-failure'
  },
  projects: [{ name: 'chromium', use: { ...devices['Desktop Chrome'] } }],
  webServer: [
    {
      command: 'bun ../mock-api/restServer.ts',
      port: 3080,
      reuseExistingServer: !CI
    },
    {
      command: 'pnpm exec vite dev',
      url: 'http://localhost:3000',
      env: { BROWSER: 'none' },
      reuseExistingServer: !CI
    }
  ]
});
