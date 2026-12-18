// Vite plugin that mocks the EMS-ESP Recovery firmware REST API, used by `pnpm recovery`
// Sign in with admin/admin. Uploading any *.bin >= 512KB "flashes" it into the next OTA partition,
// custom*.bin answers 412 (not an official build) until it is sent again with custom=1.
// It starts as if an update in app1 failed to start and the bootloader fell back to the recovery.
import fs from 'fs';
import path from 'path';

// versions come from the firmware headers, so the mock shows the current recovery and dev build
const readVersion = (file, name, fallback) => {
  try {
    const src = fs.readFileSync(
      path.resolve(import.meta.dirname, '..', file),
      'utf8'
    );
    return new RegExp(`#define\\s+${name}\\s+"([^"]+)"`).exec(src)?.[1] ?? fallback;
  } catch {
    return fallback;
  }
};
const RECOVERY_VERSION = readVersion(
  'recovery/recovery_version.h',
  'RECOVERY_VERSION',
  '1.1.2'
);
const EMSESP_VERSION = readVersion(
  'src/emsesp_version.h',
  'EMSESP_APP_VERSION',
  '3.10.0-dev'
);

const MIN_FIRMWARE_SIZE = 512 * 1024;
const RESTART_DOWNTIME_MS = 4000;
const TOKEN = 'mock-recovery-token';
const MB = 1048576;

const state = {
  token: null,
  boot: 'boot',
  downUntil: 0,
  md5: null,
  coredump:
    'task=loopTask pc=0x4012293f cause=0 vaddr=0x00000000 bt=0x4008d09c 0x4008d065 0x40090856 0x4012293f 0x4018091b 0x40207b4d sha=1e0b55050ab1c3f2 reason=abort() was called at PC 0x4012293f on core 1',
  partitions: [
    {
      label: 'boot',
      factory: true,
      address: 0x10000,
      size: 0x480000,
      valid: true,
      official: true,
      image_size: 0.8 * MB,
      version: RECOVERY_VERSION,
      install_date: 0,
      ota_state: ''
    },
    {
      label: 'app0',
      factory: false,
      address: 0x490000,
      size: 0x490000,
      valid: true,
      official: true,
      image_size: 1.86 * MB,
      version: '3.9.1',
      install_date: 1767225600,
      ota_state: 'valid'
    },
    {
      label: 'app1',
      factory: false,
      address: 0x920000,
      size: 0x490000,
      valid: true,
      official: false,
      image_size: 1.91 * MB,
      version: EMSESP_VERSION,
      install_date: 1790000000,
      ota_state: 'aborted'
    }
  ]
};

const failedToStart = (p) => p.ota_state === 'aborted' || p.ota_state === 'invalid';

const started = Date.now();

// same rule as the firmware: an empty partition, then a failed one, otherwise the oldest install date
const nextUploadTarget = () => {
  const ota = state.partitions.filter((p) => !p.factory);
  const rank = (p) => (!p.valid ? 0 : failedToStart(p) ? 1 : 2);
  return ota.reduce((a, b) =>
    rank(b) < rank(a) || (rank(b) === rank(a) && b.install_date < a.install_date)
      ? b
      : a
  ).label;
};

// like the device, only the version until signed in
const status = (authenticated) =>
  authenticated
    ? fullStatus()
    : { recovery_version: RECOVERY_VERSION, authenticated };

const fullStatus = () => ({
  recovery_version: RECOVERY_VERSION,
  authenticated: true,
  hostname: 'ems-esp',
  chip: 'ESP32', // a wired E32V2 with a static IP, WiFi is not used
  flash_size: 16 * MB,
  psram_size: 8 * MB,
  free_heap: 245760,
  mac: '24:0A:C4:00:00:01',
  uptime: Math.floor((Date.now() - started) / 1000),
  reason: '',
  reset_reason: 'panic',
  // set state.coredump to '' to test without a dump
  ...(state.coredump && { coredump: state.coredump }),
  ap_ssid: 'ems-esp-recovery',
  ap_ip: '192.168.4.1',
  ap_clients: 1,
  wifi_ssid: 'MyHomeWiFi',
  wifi_started: false,
  wifi_connected: false,
  static_ip: true,
  disable_reset: false, // set to true to test with the factory reset disabled
  eth_state: 'connected',
  eth_ip: '192.168.1.50',
  running: 'boot',
  boot: state.boot,
  upload_target: nextUploadTarget(),
  partitions: state.partitions
});

const readBody = (req) =>
  new Promise((resolve, reject) => {
    const chunks = [];
    req.on('data', (c) => chunks.push(c));
    req.on('end', () => resolve(Buffer.concat(chunks)));
    req.on('error', reject);
  });

const send = (res, code, body) => {
  res.statusCode = code;
  if (body !== undefined) {
    res.setHeader('Content-Type', 'application/json');
    res.end(JSON.stringify(body));
  } else {
    res.end();
  }
};

const isAuthorized = (req) =>
  state.token && req.headers.authorization === `Bearer ${state.token}`;

const restart = () => {
  state.token = null;
  state.downUntil = Date.now() + RESTART_DOWNTIME_MS;
};

const uploadedFilename = (body) => {
  const match = /filename="([^"]+)"/.exec(body.subarray(0, 1024).toString());
  return match ? match[1] : '';
};

export default function recoveryMock() {
  return {
    name: 'recovery-mock',
    configureServer(server) {
      server.middlewares.use(async (req, res, next) => {
        const [url, query] = req.url.split('?');
        const params = new URLSearchParams(query ?? '');
        if (!url.startsWith('/rest/')) {
          return next();
        }

        if (Date.now() < state.downUntil) {
          return send(res, 503);
        }

        if (url === '/rest/recovery/status' && req.method === 'GET') {
          return send(res, 200, status(!!isAuthorized(req)));
        }

        if (url === '/rest/signIn' && req.method === 'POST') {
          const { username, password } = JSON.parse(
            (await readBody(req)).toString() || '{}'
          );
          if (username === 'admin' && password === 'admin') {
            state.token = TOKEN;
            return send(res, 200, { access_token: TOKEN });
          }
          return send(res, 401);
        }

        if (!isAuthorized(req)) {
          await readBody(req);
          return send(res, 401);
        }

        // a few bytes of random data in place of a real dump, it's only saved as coredump.bin
        if (url === '/rest/recovery/coredump' && req.method === 'GET') {
          if (!state.coredump) return send(res, 404);
          res.setHeader('Content-Type', 'application/octet-stream');
          res.setHeader(
            'Content-Disposition',
            'attachment; filename="coredump.bin"'
          );
          return res.end(crypto.getRandomValues(new Uint8Array(1024)));
        }

        if (url === '/rest/recovery/coredump' && req.method === 'DELETE') {
          state.coredump = '';
          return send(res, 200);
        }

        if (url === '/rest/recovery/restart' && req.method === 'POST') {
          send(res, 200);
          return restart();
        }

        if (url === '/rest/recovery/format' && req.method === 'POST') {
          if (status(true).disable_reset) return send(res, 403);
          send(res, 200);
          return restart();
        }

        if (url === '/rest/recovery/boot' && req.method === 'POST') {
          const { partition } = JSON.parse((await readBody(req)).toString() || '{}');
          const p = state.partitions.find((x) => x.label === partition);
          if (!p) return send(res, 404);
          if (!p.valid) return send(res, 400);
          if (!p.factory) p.ota_state = 'new';
          state.boot = partition;
          send(res, 200);
          return restart();
        }

        if (url === '/rest/uploadFile' && req.method === 'POST') {
          const body = await readBody(req);
          const filename = uploadedFilename(body);
          if (filename.endsWith('.md5')) {
            state.md5 = '0123456789abcdef0123456789abcdef';
            return send(res, 200, { md5: state.md5 });
          }
          if (
            !filename.endsWith('.bin') ||
            filename.endsWith('littlefs.bin') ||
            body.length < MIN_FIRMWARE_SIZE
          ) {
            state.md5 = null; // like the device, the digest is dropped after a failed upload
            return send(res, 406);
          }
          if (filename.startsWith('EMS-ESP-Recovery')) {
            state.md5 = null;
            return send(res, 409);
          }
          // a file named custom*.bin acts as an unsigned build: refused until the user agrees
          if (filename.startsWith('custom') && params.get('custom') !== '1') {
            return send(res, 412);
          }
          const target = state.partitions.find(
            (x) => x.label === (params.get('partition') ?? nextUploadTarget())
          );
          if (!target || target.factory) {
            state.md5 = null;
            return send(res, 400);
          }
          const official = !filename.startsWith('custom');
          Object.assign(target, {
            valid: true,
            official,
            image_size: body.length,
            version: '',
            install_date: Math.floor(Date.now() / 1000),
            ota_state: ''
          });
          // leave boot alone: the user starts the new firmware from the UI when ready
          const md5_ok = !!state.md5;
          state.md5 = null;
          return send(res, 200, md5_ok ? { official, md5_ok } : { official });
        }

        return send(res, 404);
      });
    }
  };
}
