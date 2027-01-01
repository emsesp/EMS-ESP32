// Cache for formatters to avoid recreation (with size limits to prevent memory leaks)
const MAX_CACHE_SIZE = 50;
const formatterCache = new Map<string, Intl.DateTimeFormat>();
const rtfCache = new Map<string, Intl.RelativeTimeFormat>();
const nfCache = new Map<string, Intl.NumberFormat>();

const isBgLocale = (locale?: string): boolean =>
  !!locale && locale.toLowerCase().startsWith('bg');

/**
 * Format a number for human-readable display using the active WebUI locale.
 * Preserves grouping for 4+ digit numbers in Bulgarian (e.g. "2 048", "17 677,18").
 */
export function formatNumber(
  value: number,
  locale?: string,
  minimumFractionDigits?: number
): string {
  const isBg = isBgLocale(locale);
  const key = `${locale ?? ''}|${minimumFractionDigits ?? ''}`;
  let formatter = nfCache.get(key);
  if (!formatter) {
    if (nfCache.size >= MAX_CACHE_SIZE) {
      const firstKey = nfCache.keys().next().value;
      if (firstKey) {
        nfCache.delete(firstKey);
      }
    }
    const options: Omit<Intl.NumberFormatOptions, 'useGrouping'> & {
      useGrouping?: boolean | 'always' | 'auto' | 'min2';
    } = {};
    if (minimumFractionDigits !== undefined) {
      options.minimumFractionDigits = minimumFractionDigits;
    }
    if (isBg) {
      options.useGrouping = 'always';
    }
    formatter = new Intl.NumberFormat(
      locale || undefined,
      options as Intl.NumberFormatOptions
    );
    nfCache.set(key, formatter);
  }
  return formatter.format(value);
}

// Pre-computed constants
const MS_TO_MINUTES = 60000; // 60 * 1000
const TIME_DIVISIONS = [
  { amount: 60, name: 'seconds' as const },
  { amount: 60, name: 'minutes' as const },
  { amount: 24, name: 'hours' as const },
  { amount: 7, name: 'days' as const },
  { amount: 4.34524, name: 'weeks' as const },
  { amount: 12, name: 'months' as const },
  { amount: Number.POSITIVE_INFINITY, name: 'years' as const }
] as const;

// Cached navigator languages to avoid repeated array spreads
let cachedLanguages: readonly string[] | null = null;

/**
 * Get navigator languages with caching
 */
function getNavigatorLanguages(): readonly string[] {
  if (!cachedLanguages) {
    cachedLanguages = window.navigator.languages;
  }
  return cachedLanguages;
}

const pad2 = (n: number): string => String(n).padStart(2, '0');

const formatBgDate = (date: Date, mode: 'date' | 'minutes' | 'seconds'): string => {
  const d = `${pad2(date.getDate())}.${pad2(date.getMonth() + 1)}.${date.getFullYear()}`;
  if (mode === 'date') {
    return d;
  }
  const hm = `${pad2(date.getHours())}:${pad2(date.getMinutes())}`;
  return mode === 'minutes'
    ? `${d}, ${hm}`
    : `${d}, ${hm}:${pad2(date.getSeconds())}`;
};

/**
 * Create a fast cache key from DateTimeFormat options
 */
function createFormatterKey(
  options: Intl.DateTimeFormatOptions,
  locale?: string
): string {
  // Build key from most common properties for better performance than JSON.stringify
  return `${locale ?? ''}|${options.day}-${options.month}-${options.year}-${options.hour}-${options.minute}-${options.second}-${options.hour12}`;
}

/**
 * Get or create a cached DateTimeFormat instance with LRU-like cache management
 */
function getDateTimeFormatter(
  options: Intl.DateTimeFormatOptions,
  locale?: string
): Intl.DateTimeFormat {
  const key = createFormatterKey(options, locale);

  if (formatterCache.has(key)) {
    // Move to end for LRU behavior
    const formatter = formatterCache.get(key)!;
    formatterCache.delete(key);
    formatterCache.set(key, formatter);
    return formatter;
  }

  // Limit cache size
  if (formatterCache.size >= MAX_CACHE_SIZE) {
    const firstKey = formatterCache.keys().next().value;
    if (firstKey) {
      formatterCache.delete(firstKey);
    }
  }

  const formatter = new Intl.DateTimeFormat(
    locale || getNavigatorLanguages(),
    options
  );
  formatterCache.set(key, formatter);
  return formatter;
}

/**
 * Get or create a cached RelativeTimeFormat instance with cache size management
 */
function getRelativeTimeFormatter(locale: string): Intl.RelativeTimeFormat {
  if (rtfCache.has(locale)) {
    // Move to end for LRU behavior
    const formatter = rtfCache.get(locale)!;
    rtfCache.delete(locale);
    rtfCache.set(locale, formatter);
    return formatter;
  }

  // Limit cache size
  if (rtfCache.size >= MAX_CACHE_SIZE) {
    const firstKey = rtfCache.keys().next().value;
    if (firstKey) {
      rtfCache.delete(firstKey);
    }
  }

  const formatter = new Intl.RelativeTimeFormat(locale, { numeric: 'auto' });
  rtfCache.set(locale, formatter);
  return formatter;
}

/**
 * Format a date as relative time (e.g., "2 hours ago", "in 3 days")
 */
export function formatTimeAgo(locale: string, date: Date): string {
  const now = Date.now();
  const targetTime = date.getTime();
  let duration = (targetTime - now) / 1000;

  const rtf = getRelativeTimeFormatter(locale);

  // Find the appropriate time division
  for (const division of TIME_DIVISIONS) {
    if (Math.abs(duration) < division.amount) {
      return rtf.format(Math.round(duration), division.name);
    }
    duration /= division.amount;
  }

  // This should never be reached due to POSITIVE_INFINITY in divisions
  return rtf.format(Math.round(duration), 'years');
}

/**
 * Format a date-time string to locale-specific format
 */
export const formatDateTime = (dateTime: string, locale?: string): string => {
  if (!dateTime || typeof dateTime !== 'string') {
    return 'Invalid date';
  }

  try {
    // Extract only the first 19 characters (YYYY-MM-DDTHH:mm:ss)
    const cleanDateTime = dateTime.substring(0, 19);
    const date = new Date(cleanDateTime);

    if (isNaN(date.getTime())) {
      return 'Invalid date';
    }

    if (isBgLocale(locale)) {
      return formatBgDate(date, 'seconds');
    }

    const formatter = getDateTimeFormatter(
      {
        day: 'numeric',
        month: 'short',
        year: 'numeric',
        hour: 'numeric',
        minute: 'numeric',
        second: 'numeric',
        hour12: false
      },
      locale
    );

    return formatter.format(date);
  } catch (error) {
    console.warn('Error formatting date:', error);
    return 'Invalid date';
  }
};

export const secondsAgo = (seconds: number) => new Date(Date.now() - seconds * 1000);

/**
 * Format a date to minutes, e.g. "13 Nov 2026, 18:02"
 */
export const formatDateTimeMinutes = (date: Date, locale?: string): string =>
  isBgLocale(locale)
    ? formatBgDate(date, 'minutes')
    : getDateTimeFormatter(
        {
          day: 'numeric',
          month: 'short',
          year: 'numeric',
          hour: 'numeric',
          minute: 'numeric',
          hour12: false
        },
        locale
      ).format(date);

/**
 * Convert a Date object to local date-time string (ISO format without timezone)
 */
export const formatLocalDateTime = (date: Date): string => {
  if (!(date instanceof Date) || isNaN(date.getTime())) {
    return 'Invalid date';
  }

  // Calculate local time offset using pre-computed constant
  const offsetMs = date.getTimezoneOffset() * MS_TO_MINUTES;
  const localTime = date.getTime() - offsetMs;

  // Convert to ISO string and remove timezone info
  return new Date(localTime).toISOString().slice(0, 19);
};

/**
 * Format a date with both short date format and relative time
 */
export const prettyDateTime = (locale: string, date: Date): string => {
  if (!(date instanceof Date) || isNaN(date.getTime())) {
    return 'Invalid date';
  }

  if (!locale || typeof locale !== 'string') {
    locale = 'en';
  }

  const shortDate = isBgLocale(locale)
    ? formatBgDate(date, 'date')
    : getDateTimeFormatter(
        {
          day: 'numeric',
          month: 'short',
          year: 'numeric'
        },
        locale
      ).format(date);
  const relativeTime = formatTimeAgo(locale, date);

  return `${shortDate} (${relativeTime})`;
};
