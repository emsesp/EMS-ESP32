// Command line options for the scripts in this folder. Adds --help, which prints the script's
// header comment, and turns a bad option into a short message instead of a stack trace.
import { readFileSync } from 'fs';
import { parseArgs } from 'util';

export const scriptArgs = (url, options, allowPositionals = false) => {
  let parsed;
  try {
    parsed = parseArgs({
      options: { ...options, help: { type: 'boolean', default: false } },
      allowPositionals
    });
  } catch (e) {
    console.error(`${e.message}\nSee --help`);
    process.exit(2);
  }
  if (parsed.values.help) {
    const head = readFileSync(new URL(url), 'utf8').match(/^(\/\/.*\n)+/)?.[0] ?? '';
    console.log(head.replace(/^\/\/ ?/gm, ''));
    process.exit(0);
  }
  return parsed;
};
