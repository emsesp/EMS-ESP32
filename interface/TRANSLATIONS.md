# Web UI translations

How the web UI text is translated, how to add or change a string, and the helper scripts: `pnpm translate-webui` drafts translations with DeepL, `pnpm translate-core` does the same for the firmware's names, and `pnpm check-layout` finds text that doesn't fit and English labels that break title case.

The firmware has its own translations (entity names in `src/core/locale_translations.h`). Apart from [drafting missing ones with DeepL](#firmware-names-pnpm-translate-core) they are not covered here - use the Entity Translation Editor linked below.

## Editing in the browser

For day-to-day translation work you do not need this repo's scripts. Two web apps on the docs site edit the files and write them back so you can commit to GitHub:

- **[WebUI Translation Editor](https://docs.emsesp.org/webui-translation-editor)** - the strings in `interface/src/i18n/<lang>/index.ts` (this document). Loads the `i18n` folder, shows all languages side by side, flags empty values.
- **[Entity Translation Editor](https://docs.emsesp.org/entity-translation-editor)** - firmware entity names in `src/core/locale_translations.h` (MQTT, API, console). Table of every entity, highlights missing translations.

Overview and how to add a whole new language: [Adding Languages](https://docs.emsesp.org/Adding-Languages).

## Where the text lives

- One file per language: `src/i18n/<lang>/index.ts`, a flat object of keys like `SIGN_IN: 'Sign in'`. English (`en`) is the source for new text.
- Languages: cs, de, en, fr, hu, it, nl, no, pl, sk, sv, tr, zh.
- [typesafe-i18n](https://github.com/ivanhofer/typesafe-i18n) generates `src/i18n/i18n-types.ts` (gitignored) from the base locale set in `.typesafe-i18n.json` (currently `en`). Every language must have every key, otherwise TypeScript fails. After changing `baseLocale`, restart `pnpm standalone` (or delete the generated `i18n-*.ts` / `i18n-react.tsx` and run `pnpm typesafe-i18n`) so the generator picks up the new base.
- A few English strings use dummy `{{…|…|…}}` plurals so call sites can pass a case index for Polish (`LL.NETWORK(0)` / `LL.NETWORK(1)`). Other languages keep a plain string; Polish keeps the real forms. Do not remove those English plurals without updating the call sites.
- Code uses the keys through `LL`, for example `LL.SIGN_IN()`.

### Placeholders and plurals

- `{0}` or `{name}` is an argument: `LOGGED_IN: 'Logged in as {name}'` is called as `LL.LOGGED_IN({ name })`. Every translation must keep the same placeholders.
- `{{...}}` is plural syntax and depends on the language: English `'{num} day{{s}}'`, German `'{{Wert|Werte}}'`, Polish `'{{N|n|}}iestandardowe…'`. See the typesafe-i18n docs on plural rules.

## Adding or changing a string

1. Add or change the key in `src/i18n/en/index.ts`.
2. Fill in the other languages: [WebUI Translation Editor](https://docs.emsesp.org/webui-translation-editor), write them yourself, or draft them with DeepL (next section).
3. Run `pnpm typesafe-i18n` (or keep `pnpm standalone` running, which watches the files) and check that `npx tsc --noEmit` passes.
4. Run `pnpm check-layout` if the text appears in a menu, button, tab or table header.
5. Ask a native speaker to review machine translations (lines marked `// DeepL`).

Keep labels short. A menu item has about 130 px; long labels wrap to a second line and are cut off with "…" after that.

**English casing (title case):** short UI labels in `en` (about 2–4 words, no `.!?`) capitalize each main word. Small words stay lowercase (`and`, `of`, `the`, `in`, …). Acronyms (`MQTT`, `API`, `IP`, `Wi-Fi`, …) and proper nouns (`Home Assistant`, `Fahrenheit`, …) stay as written. Examples: `Custom Entities`, `File System`, `Free Memory`, `Sign in` - not `Custom entities` or `Free memory`.

`pnpm check-layout` enforces this on `src/i18n/en/index.ts`. Each alternative of a `{{a|b|c}}` plural is checked on its own. It does **not** check other languages, firmware names in `src/core/locale_translations.h`, help/paragraph text, hard-coded strings outside the i18n files, or whether related labels use the same wording (only capitalization).

## Drafting translations with DeepL: `pnpm translate-webui`

`translate-webui.js` sends English strings to the DeepL API and writes the results into the language files, marked `// DeepL` for review. It doesn't replace reviewed community translations unless you ask it to.

### Setup

Get an API key from your DeepL account (Account → API keys). Keys ending in `:fx` use the free API, others the Pro API. Never commit the key; export it in your shell:

```sh
export DEEPL_API_KEY="your-key"
```

### Usage

Run from `interface/`:

| Command                                 | What it does                                                           |
| --------------------------------------- | ---------------------------------------------------------------------- |
| `pnpm translate-webui --list`           | Lists what would be translated. No DeepL calls, no key needed.         |
| `pnpm translate-webui`                  | Translates and prints the results; files are not changed.              |
| `pnpm translate-webui --write`          | Translates and updates `src/i18n/<lang>/index.ts`.                     |
| `pnpm translate-webui --casing`         | Lists English short labels that are not title case. No DeepL, no key.  |
| `pnpm translate-webui --casing --write` | Rewrites those labels in `src/i18n/en/index.ts`. Other languages stay. |

Options (combine with any of the above):

- `--lang it,nl` limits the run to some languages.
- `--keys SETTINGS,LOGGED_IN` (re)translates these keys, even when a translation exists.
- `--since <git ref>` also retranslates keys whose English text changed since that commit, e.g. `--since origin/dev`.
- `--all` retranslates every key. This replaces reviewed community translations, see [Updating all translations](#updating-all-translations).

Without `--keys`, `--since` or `--all`, only keys a language doesn't have yet are translated.

`--casing` does not call DeepL. It capitalizes each main word of a short English label (`Custom entities` → `Custom Entities`, including each alternative of a `{{a|b|c}}` plural) and, with `--write`, updates `src/i18n/en/index.ts`. Small words (`and`, `of`, `the`, `in`, …) stay lowercase. Other languages are not changed; do not follow it with `--since` unless you really want those keys retranslated.

Typical flow after adding new English strings:

```sh
pnpm translate-webui --list            # check the plan
pnpm translate-webui                   # preview the translations
pnpm translate-webui --write           # write them
pnpm typesafe-i18n && npx tsc --noEmit
pnpm check-layout --route /the/page
```

### What the script takes care of

- **Placeholders**: `{name}` and `{0}` are protected from DeepL. If a translation comes back with different placeholders it's rejected and listed under "Not applied".
- **Plurals**: strings with `{{...}}` in English or in the existing translation (Polish uses them for grammatical cases), and values that aren't plain strings (`STATUS_NAMES`), are never sent. They're listed under "Translate by hand".
- **Consistent terms**: each language's existing translations of core terms (Devices, Entities, Customizations, Dashboard and so on, see `GLOSSARY_KEYS`) become a temporary DeepL glossary, so new text reuses the same words. EMS-ESP, EMS, MQTT, NTP, GPIO, API and Home Assistant are kept as they are. The glossary is deleted after the run.
- **Tone**: formal "you" for German and French, informal for Dutch and Italian, matching the existing files (`FORMALITY` in the script). DeepL ignores this for languages without the distinction.
- **Context**: DeepL is told the text is short UI labels for a heating-system web app, which helps with ambiguous words like "Reset" or "Value".
- **File layout**: an existing line is replaced in place; a missing key is inserted at the same position as in the English file. Prettier formats the changed files.

### Updating all translations

There are two levels. Start with the first; the second throws away the community's work.

**Strings whose English changed** (recommended). Retranslates only keys whose English text differs from a base commit, here the point where this branch left `dev`:

```sh
BASE=$(git merge-base HEAD origin/dev)
pnpm translate-webui --since $BASE --list               # which keys changed (about 80 per language)
pnpm translate-webui --since $BASE --lang de             # preview one language
pnpm translate-webui --since $BASE --write               # all languages
```

**Everything** (`--all`). Retranslates all ~640 plain-string keys in all 12 other languages, about 180,000 characters:

```sh
pnpm translate-webui --all --lang nl                     # preview, compare with the current file
pnpm translate-webui --all --write                       # all languages
```

After either one:

```sh
git diff --stat src/i18n                           # what changed
pnpm typesafe-i18n && npx tsc --noEmit
pnpm check-layout                                  # with `pnpm standalone` running
```

Review the diff before committing: where the old translation was right and DeepL only rephrased it, restore the old line with your editor or `git checkout -p src/i18n/<lang>/index.ts`. Plural and list strings (`{{...}}` in English or in the translation, `STATUS_NAMES`) are never changed by the script; update those by hand if their English changed.

### Reviewing

Find machine translations with:

```sh
rg -n "// DeepL" src/i18n
```

When a native speaker has checked or corrected a line, remove the `// DeepL` marker. Watch out for heating terms (flow temperature, DHW, heat pump modes): DeepL is good at general UI text but sometimes picks the wrong technical word.

Be careful with `--since` on a large range: during the redesign many English strings were reworded, and retranslating all of them would replace community translations even where only the English phrasing changed. Use `--list` first and pick the keys whose meaning changed with `--keys`.

### Cost

The whole English UI is about 16,000 characters, so translating everything into all 12 other languages is about 180,000 characters. Normal use, a few new strings at a time, is a few hundred characters.

## Firmware names: `pnpm translate-core`

`translate-core.js` finds rows in `src/core/locale_translations.h` that are missing a language and drafts them with DeepL. It uses the same `DEEPL_API_KEY` as [above](#setup). Run from `interface/`:

| Command                       | What it does                                                                            |
| ----------------------------- | --------------------------------------------------------------------------------------- |
| `pnpm translate-core --list`  | Lists each row missing a language, with its line number. No DeepL calls, no key needed. |
| `pnpm translate-core`         | Translates and prints the results; the file is not changed.                             |
| `pnpm translate-core --write` | Translates and updates `src/core/locale_translations.h`.                                |
| `pnpm translate-core --help`  | Shows all options. `--lang de,nl` limits the languages, `--limit N` the number of rows. |

- **Missing** means the language's string is absent or `""`. The firmware shows English for those.
- **Drafts end with `*`**, like the file's other machine translations, so a native speaker can find and check them.
- **Skipped**: commented-out rows (`//` and `/* … */`), tags (`tag_hc1`, …), icons (`mdi:…`), and values every translated language kept in English (such as `150mbar`).
- **Rows with more strings than languages** are listed at the end and left alone; fix those by hand. A string in the wrong language's place is not caught when the count is right. `pnpm backtranslate-check --lang <code> --source core` helps to spot those.

Rebuild the firmware to see the new names.

## Checking the layout: `pnpm check-layout`

`check-layout.js` does two things:

1. **English casing** - scans `src/i18n/en/index.ts`, including each `{{a|b|c}}` alternative, for short labels that break title case (for example `Custom entities` → suggested `Custom Entities`). Runs first; does not need the mock server or Chromium. Other languages, firmware names, and long help strings are skipped.
2. **Layout** - opens every page, plus the "add" dialogs, in every language (including Polish case forms and Swedish plurals as the UI actually renders them) at desktop (1280 px), tablet (1000 px) and phone (390 px) width, and lists text that is cut off, truncated or pushed off screen. Prints progress per language/width; a full run takes several minutes. It does not walk unused plural indexes in the translation files.

```sh
pnpm standalone                  # in another terminal: mock API + dev server
pnpm check-layout                # casing + everything, several minutes
pnpm check-layout --lang en --width 1280 --route /status/hardware   # quick smoke test
pnpm check-layout --lang nl,de --width 390 --route /status/log,/settings
```

It exits with an error if either casing or layout problems are found. Layout issues are listed by page, width, element and language. Device names that are shortened on purpose are ignored.

It needs Chromium for `playwright-core`; install it once with `pnpm exec playwright-core install chromium` (not `playwright install` - this project depends on `playwright-core`).

Layout only finds text that doesn't fit, not wrapping that looks awkward, so look at the page too. Not covered: edit and confirm dialogs, dropdown option lists, notifications and the recovery app.

### When something doesn't fit

Fix the component, not the string, so every language benefits. The shared components already handle long text:

- Menu and tab bar labels wrap to two lines (`.nav-label`, `.tab-label` in `Layout.css`).
- Toggle buttons and, on phones, normal buttons wrap their label (`ToggleGroup.css`, `Button.css`).
- Wide tables go in a `<div className="tbl-wrap">` so they scroll inside their card.
- `<html lang>` is set to the current language, so `hyphens: auto` can break long words.

Shorten a translation only when the text is really too long for its purpose, as with Dutch "Aanpassingen van entiteiten" → "Aanpassingen".

## Flash size

At build time the `compactTranslations` plugin in `vite.config.ts` stores each language as a list of values without the keys, which saves about 40 KB of flash. It works on the files as they are; nothing changes for translators. The build fails if a language has keys that English doesn't, or misses keys.
