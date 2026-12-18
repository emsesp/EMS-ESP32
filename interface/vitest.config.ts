import { defineConfig } from 'vitest/config';

// Separate from vite.config.ts, whose dev config loads the mock server plugin.
// Tests cover plain TypeScript (validators, utils), so no Preact plugin or DOM is needed.
export default defineConfig({
  resolve: {
    tsconfigPaths: true
  },
  test: {
    include: ['src/**/*.test.ts'],
    environment: 'node',
    setupFiles: ['src/test/setup.ts']
  }
});
