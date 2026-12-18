import type { Locales } from 'i18n/i18n-types';

const ALL_LOCALES: Locales[] = [
  'bg',
  'cs',
  'de',
  'en',
  'fr',
  'hu',
  'it',
  'nl',
  'no',
  'pl',
  'sk',
  'sv',
  'tr',
  'zh'
];

const listOf = (value: string | null | undefined): string[] =>
  (value ?? '')
    .split(',')
    .map((locale) => locale.trim())
    .filter(Boolean);

// Two optional allow-lists: VITE_APP_LOCALES at build time, and the <meta name="emsesp-locales">
// that progmem-generator.js --locales adds to index.html for firmware that embeds only some
// language chunks (en + de on 4 MB boards). `en` is always kept as the fallback.
const lists = [
  listOf(import.meta.env.VITE_APP_LOCALES),
  listOf(
    typeof document !== 'undefined'
      ? document
          .querySelector('meta[name="emsesp-locales"]')
          ?.getAttribute('content')
      : undefined
  )
].filter((list) => list.length > 0);

export const AVAILABLE_LOCALES: Locales[] = ALL_LOCALES.filter(
  (locale) => locale === 'en' || lists.every((list) => list.includes(locale))
);
