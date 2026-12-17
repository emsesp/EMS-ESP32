// Finds untranslated firmware strings in src/core/locale_translations.h and drafts them with DeepL,
// for a native speaker to review. A language is missing when its slot is absent or "" (the firmware
// shows English then). Drafts end with * like the file's other machine translations.
// Rows with more strings than languages are listed and left alone: their languages are shifted.
// Tag rows (tag_hc1, …), icons (mdi:…) and rows that every translated language left in English are skipped.
// Needs DEEPL_API_KEY in the environment, except with --list.
// usage: pnpm translate-core [options]
//        (default)       translate and print, the file is not changed
//        --list          list what is missing, no DeepL calls
//        --write         translate and update locale_translations.h
//        --lang de,nl    only these languages (default: all but en)
//        --limit N       only the first N rows (for a quick test)
//        --help          show this text
import { readFileSync, writeFileSync } from 'fs';
import { relative } from 'path';

import {
  CORE_FILE,
  CORE_LANGS,
  ENTRY_START,
  ROOT,
  formatCoreEntry,
  parseCoreEntry
} from './core-locale.js';
import { scriptArgs } from './script-args.js';

const { values: args } = scriptArgs(import.meta.url, {
  lang: { type: 'string' },
  limit: { type: 'string' },
  list: { type: 'boolean', default: false },
  write: { type: 'boolean', default: false }
});

const langs = args.lang ? args.lang.toLowerCase().split(',') : CORE_LANGS.slice(1);
const unknown = langs.filter((l) => l === 'en' || !CORE_LANGS.includes(l));
if (unknown.length) {
  console.error(
    `Unknown language(s) ${unknown.join(', ')}. Known: ${CORE_LANGS.slice(1).join(', ')}`
  );
  process.exit(2);
}
const limit = args.limit === undefined ? Infinity : Number(args.limit);
if (!(limit >= 1)) {
  console.error('--limit must be a positive number');
  process.exit(2);
}

const DEEPL_LANG = { no: 'NB', zh: 'ZH-HANS' };
const CONTEXT =
  'Names of values, settings and states of a home heating system (boiler, heat pump, thermostat, ' +
  'solar, hot water) in EMS-ESP, an open-source heating gateway. They are short labels in a web ' +
  'interface and in Home Assistant: keep them short, and lowercase unless the language capitalises nouns.';
const PLACEHOLDER = /%[-+ #0]*\d*(?:\.\d+)?[a-zA-Z]|\{[^{}]+\}|EMS-ESP/g;
const BATCH = 50;
const FILE = relative(ROOT, CORE_FILE);

// --- find missing slots -------------------------------------------------------
const lines = readFileSync(CORE_FILE, 'utf8').split('\n');
const rows = []; // { n: line index, entry, missing: [lang] }
const shifted = [];
const unread = [];
let blockComment = false;
lines.forEach((line, n) => {
  // skip /* … */ blocks
  const open = line.lastIndexOf('/*');
  if (blockComment || open >= 0) {
    blockComment = line.lastIndexOf('*/') <= open;
    return;
  }
  const m = ENTRY_START.exec(line);
  if (!m || m[2]) return;
  const entry = parseCoreEntry(line);
  if (!entry) return void unread.push(n + 1);
  if (entry.values.length > CORE_LANGS.length)
    return void shifted.push(`${n + 1} ${entry.key}`);
  // tags (hc1, dhw, …) are abbreviations that stay English where a language has none; mdi: are icons
  const en = entry.values[0]?.trim();
  if (!en || entry.key.startsWith('tag_') || en.startsWith('mdi:')) return;
  // values like "150mbar" that every translated language kept in English
  const done = entry.values.slice(1).filter((v) => v?.trim());
  if (done.length > 1 && done.every((v) => v === entry.values[0])) return;
  const missing = langs.filter((l) => !entry.values[CORE_LANGS.indexOf(l)]?.trim());
  if (missing.length) rows.push({ n, entry, missing });
});
const todo = rows.slice(0, limit);

const warn = () => {
  if (shifted.length)
    console.warn(
      `\nMore strings than languages, fix by hand:\n  ${shifted.join('\n  ')}`
    );
  if (unread.length) console.warn(`\nCould not read line(s): ${unread.join(', ')}`);
};

const count = (l) => todo.filter((r) => r.missing.includes(l)).length;
console.log(
  `${FILE}: ${todo.length} row(s) missing a translation` +
    (Number.isFinite(limit) ? ` [limit ${limit}]` : '') +
    `: ${langs.map((l) => `${l} ${count(l)}`).join(', ')}`
);
if (args.list) {
  for (const r of todo)
    console.log(
      `  ${r.n + 1} ${r.entry.key} "${r.entry.values[0]}": ${r.missing.join(' ')}`
    );
  const chars = todo.reduce(
    (s, r) => s + r.entry.values[0].length * r.missing.length,
    0
  );
  console.log(`${chars} characters to translate`);
  warn();
  process.exit(0);
}
if (!todo.length) {
  warn();
  process.exit(0);
}

// --- DeepL ---------------------------------------------------------------------
const apiKey = process.env.DEEPL_API_KEY;
if (!apiKey) {
  console.error('Set DEEPL_API_KEY to translate, or use --list');
  process.exit(2);
}
const api =
  process.env.DEEPL_API_URL ??
  (apiKey.endsWith(':fx') ? 'https://api-free.deepl.com' : 'https://api.deepl.com');

const translate = async (texts, lang) => {
  const xml = (s) =>
    s.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
  const unxml = (s) =>
    s.replace(/&lt;/g, '<').replace(/&gt;/g, '>').replace(/&amp;/g, '&');
  const batch = texts.map((text) => {
    const found = text.match(PLACEHOLDER) ?? [];
    let i = 0;
    return {
      found,
      xml: xml(text).replace(PLACEHOLDER, (p) => `<x id="${i++}">${p}</x>`)
    };
  });
  const res = await fetch(`${api}/v2/translate`, {
    method: 'POST',
    headers: {
      Authorization: `DeepL-Auth-Key ${apiKey}`,
      'Content-Type': 'application/json'
    },
    body: JSON.stringify({
      text: batch.map((b) => b.xml),
      source_lang: 'EN',
      target_lang: DEEPL_LANG[lang] ?? lang.toUpperCase(),
      tag_handling: 'xml',
      ignore_tags: ['x'],
      context: CONTEXT
    })
  });
  if (!res.ok) throw new Error(`DeepL ${res.status} ${await res.text()}`);
  const { translations } = await res.json();
  return translations.map((t, j) =>
    unxml(
      t.text.replace(
        /<x id="(\d+)">.*?<\/x>/g,
        (_, i) => batch[j].found[Number(i)] ?? ''
      )
    ).trim()
  );
};

const drafts = new Map(); // row -> Map(lang -> text)
const failed = [];
for (const lang of langs) {
  const mine = todo.filter((r) => r.missing.includes(lang));
  try {
    for (let i = 0; i < mine.length; i += BATCH) {
      const part = mine.slice(i, i + BATCH);
      const out = await translate(
        part.map((r) => r.entry.values[0]),
        lang
      );
      part.forEach((r, j) => {
        if (!out[j]) return;
        if (!drafts.has(r)) drafts.set(r, new Map());
        drafts.get(r).set(lang, `${out[j]}*`);
        console.log(`${r.entry.key} [${lang}] ${r.entry.values[0]} → ${out[j]}`);
      });
    }
  } catch (e) {
    failed.push(`${lang}: ${e.message.split('\n')[0]}`);
  }
}

if (args.write && drafts.size) {
  for (const [r, byLang] of drafts) {
    const values = [...r.entry.values];
    for (const [lang, text] of byLang) values[CORE_LANGS.indexOf(lang)] = text;
    // a language that is still missing before a filled one gets "", which the firmware shows as English
    lines[r.n] = formatCoreEntry(
      r.entry,
      Array.from(values, (v) => v ?? '')
    );
  }
  writeFileSync(CORE_FILE, lines.join('\n'));
  console.log(`\nUpdated ${drafts.size} row(s) in ${FILE}`);
} else if (drafts.size) {
  console.log('\nAdd --write to update locale_translations.h');
}
if (failed.length) console.error(`\nFailed: ${failed.join('; ')}`);
warn();
process.exit(failed.length ? 1 : 0);
