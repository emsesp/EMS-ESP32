# EMS-ESP memory footprint tracker

Dec 14, 2026 · Paul

This tracks the changes from the memory review of the fork's `dev` at `8255d7d9` (version `3.10.0-dev.31-6`). The goal is more free **internal** heap. On PSRAM boards, any allocation of 256 bytes or less (`CONFIG_SPIRAM_MALLOC_ALWAYSINTERNAL=256` in our framework package) and every task stack still come from internal RAM, so the gains are in small long-lived objects, small high-churn objects and fixed stacks. Large buffers mostly use PSRAM already. Each item can be tested on its own. The savings are estimates from struct sizes and the build output, not measurements, unless the Measured column says otherwise.

Status values: To do · In progress · Done · Won't fix

## How to measure

Use the same board, the same settings and the same uptime (for example 10 minutes after boot, with MQTT connected and HA discovery done). Record the baseline once and then after each item:

- `show system` in the console: **Internal heap free/largest block**, **Free heap/Max alloc/Min free**, and the loop task stack line.
- For peak items (M3, M4, M7, M9), also note **Min free** after the event: an MQTT reconnect (HA discovery burst), saving a large customization, a reboot with all devices, or the web log page open for 5 minutes.
- Build output: the `RAM:` line (static RAM) for M5 and M10.

| Board | Commit | Internal free / largest (KB) | Min free (KB) | Static RAM (B) | Notes |
| --- | --- | --- | --- | --- | --- |
| `s_16M_P` (E32 V2) | `8255d7d9` baseline | | | | |
| `s3_16M_P` | `8255d7d9` baseline | | | 60,624 | |
| `s_4M` (no PSRAM) | `8255d7d9` baseline | | | | |

## First: measure the task stacks

| # | Change | Where | Fix | Boards | Est. saving | How to test | Measured | Status |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| M0 | Only the loop task's stack high-water mark is shown, so the other 8 KB stacks can't be tuned safely | `system.cpp` 1475 (`show system`) | Also print min free / total for `async_tcp`, `mqttclient`, `uart_event_task` and `command_task` (`xTaskGetHandle` + `uxTaskGetStackHighWaterMark`) | All | None (enables tuning) | Run for a day with web UI use, MQTT with TLS, a webhook and a firmware check; note the lowest values from the new `Task stack min free (bytes):` line in `show system` | | In progress. `show system` now also lists the stack high-water mark of `async_tcp`, `mqttclient`, `uart_event_task` and `command_task` (tasks that aren't running are left out). `s_16M_P`: +272 B flash, no RAM change. Device measurement to do |

## Changes

Ordered by expected gain. M1, M3, M4 and M5 are the cheapest and safest to start with.

| # | Change | Where | Fix | Boards | Est. saving (internal) | How to test | Measured | Status |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| M1 | The command worker task is created at boot with an 8 KB internal stack, though it only runs user commands, profiles, alert mails and alert webhooks, which most users don't have. Its stack can't move to PSRAM: commands can write NVS, and IDF asserts on flash writes from a PSRAM stack | `WebCommandService.cpp` 47–58 | Create the queue and task on the first `queueCommand`/`queueProfile`/`queueMail`/`queueWebhook` call, guarded so two tasks can't create it at once | PSRAM boards | **~8 KB** permanent, for users without commands, profiles or alerts | Boot without commands: internal free goes up ~8 KB. Then run a command, a profile, an alert mail and a webhook test: each still runs, and the task appears once | | To do |
| M2 | Wi-Fi and lwIP buffers stay in internal RAM on the classic ESP32: `CONFIG_SPIRAM_TRY_ALLOCATE_WIFI_LWIP` is on for S2/S3 in our framework package, but off for `esp32` | `emsesp/esp32-arduino-lib-builder` defconfig (not this repo) | Enable it for `esp32`. It only tries PSRAM and falls back to internal, so `s_4M`/`s_16M` (same libs, no PSRAM) are unaffected | `s_16M_P` and other ESP32 + PSRAM boards | **Tens of KB** under network load (Wi-Fi dynamic buffers and lwIP pbufs); exact figure to measure | Wi-Fi and Ethernet: Min free during a large `/api/system` call and an HA discovery burst; web UI speed; OTA upload; check rev1 ESP32 chips with the PSRAM cache workaround | | To do |
| M3 | MQTT outbox nodes (~48 B each) are allocated with plain `new`, so they land in internal RAM, though the payloads already use `ps_malloc`. Up to 300 queued during HA discovery, plus constant churn on every publish | `lib/espMqttClient/src/Outbox.h` 103 (`emplace`, `emplaceFront`, node removal) | `heap_caps_malloc(sizeof(Node), MALLOC_CAP_SPIRAM)`, falling back to `malloc`, with placement `new`; call the destructor and `heap_caps_free` on removal. The lib is vendored, so no post-build patch | PSRAM boards | **Up to ~15 KB** peak, plus less fragmentation | MQTT reconnect with HA discovery on: compare Min free and largest block; QoS 0 and 1; queue-full path still works | | To do |
| M4 | Remaining `JsonDocument`s use the default allocator, so every copied string (ArduinoJson 7 `StringNode`) is a separate internal allocation | `FSPersistence.h` 29/49/103, `SecurityManager.cpp` 151 (POST bodies), `mqtt.cpp` 286–287 and 599, `command.cpp` 378/451, `system.cpp` 415/1207/1320, `emsesp.cpp` 898, `modbus.cpp` 360/393, `WebAPIService.cpp` 44/64/69 | `JsonDocument doc(PSRAM_DOC)`. The allocator already falls back to `malloc` without PSRAM | PSRAM boards | Lower peaks: **several KB** while loading or saving large settings files (customizations, custom entities, schedules) and POST bodies; less churn per MQTT command | Save a large customization and reboot: compare Min free and largest block; send MQTT commands in a loop and watch largest block | | To do |
| M5 | `Mqtt::own_publishes_[300]` is 2,400 B of `.bss` on every board, added in `82dd4311` (13 Dec), but only used with "publish to command topics" on | `mqtt.h` 338–346, `mqtt.cpp` 53, 223, 239, 504 | Allocate the ring when `publish_single2cmd_` is turned on (PSRAM where available), free it when it's turned off; `own_echo` and `note_own_publish` return early when it's null | All | **2.4 KB** permanent (static RAM, from `nm`) | Build: `RAM:` line drops ~2.4 KB. With the option on, a value published to a command topic is still not executed again | | To do |
| M6 | Customization entity IDs are `std::vector<std::string>`; each ID ("mask + name\|custom name") is longer than the 15-character inline-string limit, so each is its own internal allocation | `WebCustomizationService.h` 71; ~25 uses in `WebCustomizationService.cpp` and `emsdevice.cpp` 726, 1497, 1599–1625 | `std::vector<stringPSRAM, AllocatorPSRAM<stringPSRAM>>`, adjusting the `push_back`s and comparisons | PSRAM boards | **~40–50 B per customized entity** permanent (e.g. ~5 KB for 100) | Device with many excluded or renamed entities: internal free before and after; customizations still apply after a reboot; edit and save in the UI | | To do |
| M7 | Each telegram (36 B + 12 B `make_shared` control block) is created and freed in internal RAM for every bus message; up to 100 Rx and 160 Tx can queue (startup fetches) | `telegram.cpp` 330, 345, 532, 646, 740 | `std::allocate_shared<Telegram>(AllocatorPSRAM<Telegram>(), ...)` | PSRAM boards | **Up to ~12 KB** peak at startup, plus less churn | Reboot with all devices: Min free; normal bus traffic for an hour: largest block stays stable; `watch` and raw sends still work | | To do |
| M8 | The console command tree is built by a static initializer at boot (21 commands, each a multimap node with two string vectors and two `std::function`s) and stays resident even if no console is ever opened | `console.cpp` 578 `EMSESPShell::commands_` | Function-local static built the first time a shell (serial, telnet or web console) starts | All | **~3 KB** permanent (estimate, measure first) | Boot without opening a console: internal free; then open telnet and the web console: all commands work | | To do |
| M9 | Each queued web log SSE message is a small internal string, and the library allows 32 per client | `platformio.ini` (`SSE_MAX_QUEUED_MESSAGES`, already there commented out as `=1`) | `-D SSE_MAX_QUEUED_MESSAGES=8` | All | **~6 KB per open log page** (only while open) | Open the log page at DEBUG level for 5 minutes: Min free; log still keeps up and no messages are lost | | To do |
| M10 | ReadyMail's `QBDecoder.h` declares two 512-byte tables `static int` without `const`, so they sit in `.data` | ReadyMail `src/core/QBDecoder.h` 53, 63 (upstream) | Upstream PR: `static const int` (or `uint8_t`, 256 B). No local patch | PSRAM and 16 MB boards (mail on) | **1 KB** permanent | Build: `RAM:` line drops ~1 KB; send a test mail | | To do |
| M11 | `DeviceValue` keeps both `options` and `options_single`, which are never both set | `emsdevicevalue.h` | One pointer plus a flag bit | Mainly `s_4M` and boards without PSRAM (vector is in PSRAM elsewhere) | **4 of ~40 B per entity** (~2 KB per 500 entities) | `s_4M`: internal free with a boiler and thermostat; enums show and write correctly in UI, MQTT and API; `pio run -e native-test` passes | | To do |

## Checked and ruled out

These were checked so they don't need re-investigating:

- Framework settings are already tuned in our framework package: `SPIRAM_MALLOC_ALWAYSINTERNAL=256`, Bluetooth off, smaller Wi-Fi/lwIP/ETH buffers. The repo's `sdkconfig.defaults` isn't used by the build.
- mbedTLS internal allocation doesn't matter: all TLS (MQTT, HTTP client, mail) uses BearSSL through ESP_SSLClient, with its buffers in PSRAM.
- Command callbacks: `MAKE_CF_CB` captures only `this`, which fits inside `std::function` without a heap allocation; the command list is in PSRAM.
- Already in PSRAM: MQTT subscriptions, the web log and syslog queues, scheduler, alerts, profiles, custom entities, sensors, and the entity/telegram vectors (reserved, then shrunk once registration settles).
- Serial console: only starts after Ctrl-D in release builds, so its TRACE log queue costs nothing by default. The web log already shrinks itself on boards without PSRAM.
- Web routes go through one catch-all handler. Energy history is file-backed. Modbus uses the async server, with no extra tasks.
- EMS-ESP's own static RAM is ~10 KB of the 57 KB total on `s3_16M_P`; the rest is the framework (Wi-Fi, mDNS's 1,460 B send buffer, interrupt stacks, core dump stack).
