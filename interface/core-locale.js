// Reads the firmware's MAKE_TRANSLATION / MAKE_WORD_TRANSLATION rows in src/core/locale_translations.h,
// shared by backtranslate-check.js and translate-core.js.
import { dirname, resolve } from 'path';
import { fileURLToPath } from 'url';

export const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), '..');
export const CORE_FILE = resolve(ROOT, 'src/core/locale_translations.h');

// order of the strings after the English one
export const CORE_LANGS = [
  'en',
  'de',
  'nl',
  'sv',
  'pl',
  'no',
  'fr',
  'tr',
  'it',
  'sk',
  'cs',
  'hu',
  'zh',
  'bg'
];

const UNESCAPE = { n: '\n', t: '\t', '"': '"', '\\': '\\' };
export const ENTRY_START =
  /^(\s*)(\/\/\s*)?(MAKE_WORD_TRANSLATION|MAKE_TRANSLATION)\(/;

const readString = (line, i) => {
  let out = '';
  let j = i + 1;
  while (j < line.length) {
    const c = line[j];
    if (c === '\\') {
      const mapped = UNESCAPE[line[j + 1]];
      if (mapped === undefined) return null;
      out += mapped;
      j += 2;
    } else if (c === '"') {
      return { value: out, end: j + 1 };
    } else {
      out += c;
      j++;
    }
  }
  return null;
};

export const escapeC = (s) =>
  s
    .replace(/\\/g, '\\\\')
    .replace(/"/g, '\\"')
    .replace(/\n/g, '\\n')
    .replace(/\t/g, '\\t');

// one row on one line; null for comments and anything it can't read.
// values: en, de, …; head: the line up to the English string; tail: the line from the closing bracket
export const parseCoreEntry = (line) => {
  const m = ENTRY_START.exec(line);
  if (!m || m[2]) return null;
  let i = m[0].length;
  const skipWs = () => {
    while (i < line.length && /\s/.test(line[i])) i++;
  };
  skipWs();
  const km = /^\w+/.exec(line.slice(i));
  if (!km) return null;
  const key = km[0];
  i += key.length;
  skipWs();
  if (line[i] !== ',') return null;
  i++;
  const word = m[3] === 'MAKE_WORD_TRANSLATION';
  // MAKE_WORD: en, de, …   MAKE_TRANSLATION: mqtt-key, en, de, …
  const first = word ? 0 : 1;
  const strings = [];
  let head = '';
  for (;;) {
    skipWs();
    if (line[i] !== '"') return null;
    if (strings.length === first) head = line.slice(0, i).trimEnd();
    const s = readString(line, i);
    if (!s) return null;
    strings.push(s.value);
    i = s.end;
    skipWs();
    if (line[i] === ',') {
      i++;
      continue;
    }
    if (line[i] === ')') break;
    return null;
  }
  if (!head) return null; // MAKE_TRANSLATION without an English string
  const values = strings.slice(first);
  return { key, values, head, tail: line.slice(i) };
};

// the line with new values, in the file's `"a", "b"` layout
export const formatCoreEntry = (entry, values) =>
  `${entry.head} ${values.map((v) => `"${escapeC(v)}"`).join(', ')}${entry.tail}`;
