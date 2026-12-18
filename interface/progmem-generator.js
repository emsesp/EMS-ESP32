import { gzipAsync } from '@gfx/zopfli';
import etag from 'etag';
import {
  createWriteStream,
  existsSync,
  readFileSync,
  readdirSync,
  statSync,
  unlinkSync
} from 'fs';
import mime from 'mime-types';
import { relative, resolve, sep } from 'path';

// optional args: --src <dir> --out <file> --index <html file served as /index.html>
// --locales <list> (e.g. en,de): only these UI languages, for the 4 MB boards (WWWData_en_de.h)
const getArg = (name, fallback) => {
  const i = process.argv.indexOf(name);
  return i !== -1 && process.argv[i + 1] ? process.argv[i + 1] : fallback;
};

const ARDUINO_INCLUDES = '#include <Arduino.h>\n\n';
const INDENT = '  ';
const outputPath = getArg('--out', '../src/ESP32React/WWWData.h');
const sourcePath = getArg('--src', './dist');
const indexFile = getArg('--index', 'index.html');
const bytesPerLine = 20;
let totalSize = 0;
let bundleStats = {
  js: { count: 0, uncompressed: 0, compressed: 0 },
  css: { count: 0, uncompressed: 0, compressed: 0 },
  html: { count: 0, uncompressed: 0, compressed: 0 },
  svg: { count: 0, uncompressed: 0, compressed: 0 },
  other: { count: 0, uncompressed: 0, compressed: 0 }
};

// AsyncWebHandler that performs the lookup.
const generateWWWClass = () => `// Bundle Statistics:
// - Total compressed size: ${(totalSize / 1000).toFixed(1)} KB
// - Total uncompressed size: ${(Object.values(bundleStats).reduce((sum, stat) => sum + stat.uncompressed, 0) / 1000).toFixed(1)} KB
// - Compression ratio: ${(((Object.values(bundleStats).reduce((sum, stat) => sum + stat.uncompressed, 0) - totalSize) / Object.values(bundleStats).reduce((sum, stat) => sum + stat.uncompressed, 0)) * 100).toFixed(1)}%
// - Generated on: ${new Date().toISOString()}

struct WWWAsset {
${INDENT}const char *    uri;
${INDENT}const char *    contentType;
${INDENT}const uint8_t * content;
${INDENT}size_t          len;
${INDENT}const char *    etag; // already includes enclosing double quotes
};

static const WWWAsset WWW_ASSETS[] = {
${fileInfo.map((f) => `${INDENT}{"${f.uri}", "${f.mimeType}", ${f.variable}, ${f.size}, "\\"${f.rawHash}\\""},`).join('\n')}
};

static constexpr size_t WWW_ASSETS_COUNT = sizeof(WWW_ASSETS) / sizeof(WWW_ASSETS[0]);
`;

// Optional locale allow-list, from --locales or VITE_APP_LOCALES (e.g. "en,de,nl"). When set,
// locale chunks outside the list are NOT embedded into firmware flash, and index.html tells
// the UI which languages there are. `en` is always kept as the fallback. Unset => embed all.
const ALL_LOCALES = [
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
const localeAllowList = getArg('--locales', process.env.VITE_APP_LOCALES || '')
  .split(',')
  .map((locale) => locale.trim())
  .filter(Boolean);

const isExcludedLocaleChunk = (relativeFilePath) => {
  if (localeAllowList.length === 0) return false;
  const base = relativeFilePath.split(sep).pop();
  const match = /^([a-z]{2})-[A-Za-z0-9_-]+\.js$/.exec(base);
  if (!match) return false;
  const code = match[1];
  // Only treat known locale codes as locale chunks; never drop the en fallback.
  if (!ALL_LOCALES.includes(code) || code === 'en') return false;
  return !localeAllowList.includes(code);
};

const getFilesSync = (dir, files = []) => {
  readdirSync(dir, { withFileTypes: true }).forEach((entry) => {
    const entryPath = resolve(dir, entry.name);
    entry.isDirectory() ? getFilesSync(entryPath, files) : files.push(entryPath);
  });
  return files;
};

const cleanAndOpen = (path) => {
  existsSync(path) && unlinkSync(path);
  return createWriteStream(path, { flags: 'w+' });
};

const getFileType = (filePath) => {
  const ext = filePath.split('.').pop().toLowerCase();
  if (ext === 'js') return 'js';
  if (ext === 'css') return 'css';
  if (ext === 'html') return 'html';
  if (ext === 'svg') return 'svg';
  return 'other';
};

const writeFile = (relativeFilePath, buffer, zipBuffer) => {
  const variable = `ESP_REACT_DATA_${fileInfo.length}`;
  const mimeType = mime.lookup(relativeFilePath);
  const fileType = getFileType(relativeFilePath);
  let size = 0;
  writeStream.write(`const uint8_t ${variable}[] = {`);

  // const hash = crypto.createHash('sha256').update(zipBuffer).digest('hex');
  const hash = etag(zipBuffer); // use smaller md5 instead of sha256
  const rawHash = hash.replace(/^"|"$/g, '');

  zipBuffer.forEach((b) => {
    if (!(size % bytesPerLine)) {
      writeStream.write('\n' + INDENT);
    }
    writeStream.write('0x' + b.toString(16).toUpperCase().padStart(2, '0') + ',');
    size++;
  });

  size % bytesPerLine && writeStream.write('\n');
  writeStream.write('};\n\n');

  // Update bundle statistics
  bundleStats[fileType].count++;
  bundleStats[fileType].uncompressed += buffer.length;
  bundleStats[fileType].compressed += zipBuffer.length;

  fileInfo.push({
    uri:
      relativeFilePath === indexFile
        ? '/index.html'
        : '/' + relativeFilePath.replace(sep, '/'),
    mimeType,
    variable,
    size,
    hash,
    rawHash
  });

  totalSize += size;
};

// the assets table of the existing output file, read before it's overwritten
const readPreviousAssets = (path) => {
  if (!existsSync(path)) return undefined;
  const text = readFileSync(path, 'utf8');
  const assets = new Map();
  for (const m of text.matchAll(
    /\{"([^"]+)", "[^"]*", \w+, (\d+), "\\"(.*?)\\""\}/g
  )) {
    assets.set(m[1], { size: Number(m[2]), etag: m[3] });
  }
  return {
    assets,
    generated: /Generated on: (\S+)/.exec(text)?.[1],
    modified: statSync(path).mtime
  };
};

console.log(`Generating ${outputPath} from ${sourcePath}`);
const previous = readPreviousAssets(resolve(outputPath));
const fileInfo = [];
const writeStream = cleanAndOpen(resolve(outputPath));

writeStream.write(ARDUINO_INCLUDES);

const buildPath = resolve(sourcePath);
const assets = [];
const skippedLocales = [];
for (const filePath of getFilesSync(buildPath)) {
  const relativeFilePath = relative(buildPath, filePath);
  if (isExcludedLocaleChunk(relativeFilePath)) {
    skippedLocales.push(relativeFilePath.split(sep).pop().slice(0, 2));
    continue;
  }
  let buffer = readFileSync(filePath);
  if (localeAllowList.length && relativeFilePath === indexFile) {
    // read by utils/locales.ts, as the same JS bundle is used for every board
    const meta = `<meta name="emsesp-locales" content="${localeAllowList.join(',')}">`;
    const html = buffer.toString('utf8');
    if (!html.includes('<head>'))
      throw new Error(`${indexFile}: no <head> for the locale list`);
    buffer = Buffer.from(html.replace('<head>', `<head>${meta}`));
  }
  assets.push({ relativeFilePath, buffer });
}
if (skippedLocales.length) {
  console.log(
    `Locales ${localeAllowList.join(',')} only, skipped: ${skippedLocales.sort().join(',')}`
  );
}

// Zopfli emits standard gzip, ~4% smaller than zlib level 9
const zipped = await Promise.all(
  assets.map(({ buffer }) => gzipAsync(buffer, { numiterations: 15 }))
);
assets.forEach(({ relativeFilePath, buffer }, i) =>
  writeFile(relativeFilePath, buffer, Buffer.from(zipped[i]))
);

writeStream.write(generateWWWClass());
writeStream.end();

// Calculate and display bundle statistics
const totalUncompressed = Object.values(bundleStats).reduce(
  (sum, stat) => sum + stat.uncompressed,
  0
);
const totalCompressed = Object.values(bundleStats).reduce(
  (sum, stat) => sum + stat.compressed,
  0
);
const compressionRatio = (
  ((totalUncompressed - totalCompressed) / totalUncompressed) *
  100
).toFixed(1);

console.log('\n📊 Bundle Size Analysis:');
console.log('='.repeat(50));
console.log(`Total compressed size: ${(totalSize / 1000).toFixed(1)} KB`);
console.log(`Total uncompressed size: ${(totalUncompressed / 1000).toFixed(1)} KB`);
console.log(`Compression ratio: ${compressionRatio}%`);
console.log('\n📁 File Type Breakdown:');
Object.entries(bundleStats).forEach(([type, stats]) => {
  if (stats.count > 0) {
    const ratio = (
      ((stats.uncompressed - stats.compressed) / stats.uncompressed) *
      100
    ).toFixed(1);
    console.log(
      `${type.toUpperCase().padEnd(4)}: ${stats.count} files, ${(stats.uncompressed / 1000).toFixed(1)} KB → ${(stats.compressed / 1000).toFixed(1)} KB (${ratio}% compression)`
    );
  }
});
console.log('='.repeat(50));

// Compare with the previous output, by URI and etag (the hash of the compressed content)
if (!previous) {
  console.log(`\n🆕 ${outputPath} didn't exist before`);
} else {
  const when = previous.generated ?? previous.modified.toISOString();
  const added = fileInfo.filter((f) => !previous.assets.has(f.uri));
  const changed = fileInfo.filter((f) => {
    const old = previous.assets.get(f.uri);
    return old && old.etag !== f.rawHash;
  });
  const current = new Set(fileInfo.map((f) => f.uri));
  const removed = [...previous.assets.keys()].filter((uri) => !current.has(uri));
  const previousSize = [...previous.assets.values()].reduce(
    (sum, a) => sum + a.size,
    0
  );
  const sizeDiff = totalSize - previousSize;

  if (!added.length && !changed.length && !removed.length) {
    console.log(`\n✅ No changes since the last generation (${when})`);
  } else {
    console.log(`\n🔄 Changes since the last generation (${when}):`);
    changed.forEach((f) =>
      console.log(
        `  ~ ${f.uri} (${previous.assets.get(f.uri).size} → ${f.size} bytes)`
      )
    );
    added.forEach((f) => console.log(`  + ${f.uri} (${f.size} bytes)`));
    removed.forEach((uri) =>
      console.log(`  - ${uri} (${previous.assets.get(uri).size} bytes)`)
    );
    console.log(
      `  Total: ${(previousSize / 1000).toFixed(1)} KB → ${(totalSize / 1000).toFixed(1)} KB (${sizeDiff >= 0 ? '+' : ''}${(sizeDiff / 1000).toFixed(1)} KB)`
    );
  }
}
