import { test as base, expect } from '@playwright/test';
import { readFileSync } from 'fs';

export { expect };

// read from the source like check-layout.js, importing routes.tsx would pull in every page
export const ROUTES = [
  ...readFileSync('src/app/routes.tsx', 'utf8').matchAll(/path: '([^']+)'/g)
].map(([, path]) => path!);

export const signInToken = async (baseURL: string, username = 'admin') => {
  const response = await fetch(`${baseURL}/rest/signIn`, {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ username, password: username })
  });
  expect(response.ok, 'sign in to the mock API').toBe(true);
  return ((await response.json()) as { access_token: string }).access_token;
};

interface Fixtures {
  // false for tests that start on the sign-in page
  signedIn: boolean;
  // console errors a test causes on purpose, e.g. the browser logging a 401
  expectedErrors: RegExp[];
  // console errors and uncaught exceptions; each test fails if any were logged
  pageErrors: string[];
}

export const test = base.extend<Fixtures>({
  signedIn: [true, { option: true }],
  expectedErrors: [[], { option: true }],

  pageErrors: [
    async ({ page, expectedErrors }, use) => {
      const errors: string[] = [];
      page.on('pageerror', (error) => errors.push(error.message));
      page.on('console', (message) => {
        const text = message.text();
        if (
          message.type() === 'error' &&
          !expectedErrors.some((re) => re.test(text))
        )
          errors.push(text);
      });
      await use(errors);
      expect(errors, 'errors in the browser console').toEqual([]);
    },
    { auto: true }
  ],

  page: async ({ page, signedIn, baseURL }, use) => {
    const token = signedIn ? await signInToken(baseURL!) : '';
    await page.addInitScript((accessToken) => {
      localStorage.setItem('lang', 'en');
      if (accessToken) localStorage.setItem('access_token', accessToken);
    }, token);
    await use(page);
  }
});

// not 'load' or 'networkidle': the log page keeps an event stream open
export const open = async (page: import('@playwright/test').Page, path: string) => {
  await page.goto(path, { waitUntil: 'commit' });
  await page.locator('.main').waitFor();
};
