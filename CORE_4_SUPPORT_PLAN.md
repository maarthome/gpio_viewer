# GPIO Viewer support plan for Arduino-ESP32 Core 4

## Current status

**PRs 1 and 2 are complete.** The Core 3 pin code is behind the public header, and the refactor reproduced all ten GPIO4 observations on the ESP32-S3-WROOM-1. The development sketch and shipped example compiled on Core 3.3.12. The GPIO4 fixture also compiled on Core 4.0.0 through its temporary compatibility backend. [Hardware results](extras/baseline/RESULTS.md#pr-2-verification-after-the-core-3-split)

**Next — PR 3.** Implement Core 4 peripheral ownership and PWM readback with the sketch hooks disabled. Start with zero-duty PWM from a separate `.cpp`: the next duty write must succeed while the viewer samples. Then verify digital Low after detach in the board view and plotter. [Runtime acceptance criteria](#core-4-runtime-inspection-acceptance-criteria)

### Done

- [x] Added the `Core_3` (3.3.12) and `Core_4` (4.0.0) ESP32-S3 profiles with the same async library versions. [Build profiles](sketch.yaml)
- [x] Compiled the development sketch and shipped example on Core 3.3.12. Verified that the example used GPIOViewer from this checkout.
- [x] Reviewed the firmware, Espressif headers, and Vue app. Agreed on one public `<gpio_viewer.h>` include, separate core implementations, and a feature-parity check before making runtime inspection the Core 4 default.

**PR 1 · Capture the baseline — complete**

- [x] Ran both GPIO4 call paths on Core 3.3.12 and saved the sketch, board settings, serial results, REST and SSE samples, and hosted board and plotter readings. [Reference run](extras/baseline/RESULTS.md)
- [x] Compiled and linked the same sketch for Core 4.0.0 with the same S3 board options and pinned dependencies. [Build results](extras/baseline/RESULTS.md#builds-and-board)

**PR 2 · Separate the implementations — complete**

- [x] Extracted the Core 3 backend while keeping `<gpio_viewer.h>`, the public `GPIOViewer` class, and a single web server implementation. [Implementation layout](#separate-core-3-and-core-4-behind-one-public-header)
- [x] Rebuilt the unmodified development sketch, shipped example, and GPIO4 fixture on Core 3.3.12. Verified repeated header inclusion, shared tracking across two source files, and the sketch-level `NO_PIN_FUNCTIONS` option.
- [x] Reproduced all ten phases using the hosted app. Checked the Generic and WROOM-1 board views, the selected chart, REST, and SSE. [PR 2 comparison and screenshot](extras/baseline/RESULTS.md#pr-2-verification-after-the-core-3-split)

### Remaining work

**PR 3 · Implement Core 4 runtime inspection — pending**

- [ ] Implement ownership and PWM first, followed by pin modes, ADC, and touch. Run the [feature comparison](#core-4-runtime-inspection-acceptance-criteria) with interception disabled after each step.
- [ ] On GPIO4, verify that a separately compiled caller can write 128 after attaching at zero duty while the viewer samples. Verify successful detach, digital Low, and updated pin type in both app views. [Core 3 failure cases](extras/baseline/RESULTS.md)
- [ ] Record the result for every user-visible feature. Where inspection falls short, implement and verify the smallest automatic fallback that preserves the feature.

**PR 4 · Qualify and release — pending**

- [ ] Pass the [compile and hardware matrix](#4-verify-both-core-lines-and-release), including the Core 3.0.0 floor, the shipped examples, and PlatformIO. Add the compile matrix to CI.
- [ ] Implement and test the planned Vue fixes for initial pin state, pin-type changes, and disabled pin discovery. Verify the current hosted app with Core 4 and the revised app with GPIOViewer 1.7.1. [Companion app changes](#3-companion-app-changes-in-gpioviewervueapplication)
- [ ] Record the verified configurations and include-order guidance, update the README and examples, and synchronize the two library version strings for release.

**After the compatibility release**, tackle PWM diagnostics, read-only pin configuration, calibrated voltages, and ESP32-S31 board support. [Follow-up features](#follow-up-features-and-apis)

### First hardware experiment

Use the ESP32-S3 reference sketch on GPIO4 with the pad unconnected. In the hosted app select **ESP32-S3-Wroom-1**. Start with a fresh boot for each call path. Path 1 exercises the normal sketch with the GPIOViewer hooks in scope. Path 2 makes the same Arduino calls from a separately compiled `.cpp` file. Drive each phase over USB serial and allow at least one second to inspect it. [Reference sketch and capture instructions](extras/baseline/README.md)

For each path, capture the GPIO4 indicator, pin details, Plotter, REST responses, and raw SSE events. Follow GPIO4 from digital pull-up through 8-bit PWM at 0, 128, and 0, then back to digital pull-down. The Core 4 candidate should show PWM at zero duty and switch to digital Low on detach even though the raw value stays zero. Record missing events or stale displays alongside the serial acknowledgement. Repeat the same run after the backend split and on the Core 4 candidate. [Baseline results](extras/baseline/RESULTS.md)

## Compatibility contract

- Target **runtime inspection by default on Core 4**, with GPIOViewer’s `pinMode`, `ledcAttach`, and `ledcAttachChannel` hooks disabled. Enable that default once the feature comparison in section 4 passes. If readback misses an existing user-visible feature, retain the smallest hook that supplies it automatically for the affected configuration. Existing users should get the feature with their current sketch.
- Keep `#include <gpio_viewer.h>` as the single public entry point on Core 3.x and 4.x. The installed Arduino core selects the implementation automatically. Preserve the `GPIOViewer` class, its public methods, Wi-Fi STA setup, port 8080, the 100 ms default sampling interval, and the Core 3 minimum. Keep the first-include guidance wherever macro-based call tracking is needed.
- Keep the current hosted UI working with the existing HTTP routes and SSE event names. Preserve the `gpio-state` pin entries `{s, v, t}`, including raw readings in `v`, type codes in `t`, and the digital-high display value of 256 in `s`. Keep the payload formats of `free_heap` and `free_psram`.
- Retain `/release`, `/sampling`, `/free_psram`, `/espinfo`, `/partition`, `/pinmodes`, and the conditional `/pinfunctions` REST routes. Capture representative v1.7.1 responses before changing the library. The Vue app gets PSRAM from the `free_psram` SSE event and `/espinfo`. Fixing malformed JSON in the separate `GET /free_psram` route requires a firmware regression check and a check for other consumers.

## 1. Establish the build baseline

Core 4.0.0 uses ESP-IDF 6.1.1. Keep Core 3.0.0 as the minimum, use the recorded 3.3.12 build as the regression baseline, and include 3.3.13 in release qualification. [Espressif 4.0.0 release](https://github.com/espressif/arduino-esp32/releases/tag/4.0.0) · [Espressif 3.3.13 release](https://github.com/espressif/arduino-esp32/releases/tag/3.3.13)

1. Build the development sketch with the existing `arduino-cli compile --profile Core_3` and `arduino-cli compile --profile Core_4` profiles, then build the shipped example under `examples/gpioviewer` with the checkout as its library. The root `example` profile pins GPIOViewer 1.7.0 and the nested one pins 1.7.1. For candidate validation, use `dir: ../..` in the nested profile or a staged equivalent, and check the compiler's library path. Use placeholder credentials for repeatable development builds. [Arduino CLI sketch profiles](https://arduino.github.io/arduino-cli/1.6/sketch-project-file/)
2. Both development profiles pin ESP Async WebServer **3.12.1** and Async TCP **3.6.1**. If a dependency fails, reduce the failure to a small async HTTP/SSE sketch and find a published dependency pair for the affected core line. Record the combinations that pass, including a compatible pair for the 3.0.0 floor. [ESPAsyncWebServer 3.12.1](https://github.com/ESP32Async/ESPAsyncWebServer/releases/tag/v3.12.1) · [AsyncTCP 3.6.1](https://github.com/ESP32Async/AsyncTCP/releases/tag/v3.6.1)
3. Pin the PlatformIO example to verified packages for each core line and point its validation build at the checkout. Candidate pioarduino pins are **55.03.313** for Core 3.3.13 and **61.04.00** for Core 4.0.0. PlatformIO's official Espressif32 **8.0.0** is also a Core 3.3.12 option. Update the README and the example together once the builds pass. [pioarduino Core 3 package](https://github.com/pioarduino/platform-espressif32/releases/tag/55.03.313) · [pioarduino Core 4 package](https://github.com/pioarduino/platform-espressif32/releases/tag/61.04.00) · [PlatformIO Espressif32 8.0.0](https://github.com/platformio/platform-espressif32/releases/tag/v8.0.0)

## 2. Implement compatibility in the firmware

### Separate Core 3 and Core 4 behind one public header

The public header selects a private backend using `ESP_ARDUINO_VERSION_MAJOR`. The common viewer asks that backend for pin readings, requested modes, and ADC/touch lists. Core 4 currently forwards to the extracted Core 3 implementation. PR 3 replaces that forwarding header and qualifies the runtime behavior. [Public header](src/gpio_viewer.h) · [Core 4 entry](src/detail/core4/backend.h)

| Location | Responsibility |
| --- | --- |
| `src/gpio_viewer.h` | Public header with a guard covering the entire file. Include the backend for major 3 or major 4, then the common `GPIOViewer` class. Include any required sketch-facing macro wrappers last, after the Arduino declarations and library implementation. |
| `src/detail/core3/` | Core 3 pin inspection, requested-mode tracking, LEDC metadata, and version-specific ADC, touch, and GPIO readback. Keep the tested 3.x fallback and its macro definitions here. |
| `src/detail/core4/` | Currently forwards to the Core 3 backend. PR 3 implements PeriMan and ESP-IDF 6 runtime inspection here, along with any targeted fallback the feature comparison requires. |
| `src/detail/viewer.h` | One implementation of the public class, sampling loop, Wi-Fi/server lifecycle, REST handlers, and SSE serialization. It calls the selected backend and consumes ordinary pin numbers, types, and values. Each backend owns its driver headers and handle types. |

The tracking tables are shared across sketch translation units. On Core 3, defining `NO_PIN_FUNCTIONS` suppresses the route while retaining 1.7.1 discovery and sampling behavior. Switch Core 4 away from the legacy hooks when the runtime comparison passes. [Core 3 inspection](src/detail/core3/backend.h) · [Sketch hooks](src/detail/core3/hooks.h)

### Preprocessor defines to use in the library

**Touch discovery on Core 4.** On ESP32-S3, ESP-IDF 5.5.5 defines `SOC_TOUCH_SENSOR_NUM`. ESP-IDF 6.1.1 supplies `SOC_TOUCH_MIN_CHAN_ID` and `SOC_TOUCH_MAX_CHAN_ID`. Both GPIOViewer and the tagged Core 4.0.0 implementation of `digitalPinToTouchChannel()` still test the old count. Changing only GPIOViewer’s guard leaves the Arduino helper returning −1 on that configuration. Gate discovery on the numeric value of `SOC_TOUCH_SENSOR_SUPPORTED` and the absence of the library’s `NO_PIN_FUNCTIONS` flag. Keep the working Core 3 mapping path. For IDF 6.1.1, isolate a read-only lookup in `touch_sensor_channel_io_map[]` from `hal/touch_sensor_periph.h`, using the inclusive channel bounds and validating the resulting GPIO. On S3, channels 1–14 map to pads and channel 0 is internal. Check that a known S3 touch pad appears in `/pinfunctions` on both core lines and that a C3 reports an empty Touch list when discovery is enabled. [Core 4 GPIO helper](https://github.com/espressif/arduino-esp32/blob/4.0.0/cores/esp32/esp32-hal-gpio.c) · [IDF 5.5.5 S3 defines](https://github.com/espressif/esp-idf/blob/v5.5.5/components/soc/esp32s3/include/soc/soc_caps.h) · [IDF 6.1.1 S3 defines](https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32s3/include/soc/soc_caps.h) · [IDF 6.1.1 S3 touch map](https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_hal_touch_sens/esp32s3/touch_sensor_periph.c)

| Decision | Defines and use |
| --- | --- |
| Arduino vs. ESP-IDF version | Use `ESP_ARDUINO_VERSION >= ESP_ARDUINO_VERSION_VAL(4, 0, 0)` for Arduino behavior such as direct LEDC writes. Use `ESP_IDF_VERSION` and `ESP_IDF_VERSION_VAL(...)` for driver APIs and moved headers. `ESP_ARDUINO_VERSION_STR` is already available at the 3.0.0 floor for `/espinfo`. [Core 3 version header](https://github.com/espressif/arduino-esp32/blob/3.0.0/cores/esp32/esp_arduino_version.h) · [Core 4 version header](https://github.com/espressif/arduino-esp32/blob/4.0.0/cores/esp32/esp_arduino_version.h) |
| GPIO bounds and numbering | Size arrays and bound loops with `SOC_GPIO_PIN_COUNT`. Use `GPIO_IS_VALID_GPIO(n)` before sampling and `GPIO_IS_VALID_OUTPUT_GPIO(n)` for output capability. Read the pin configuration for its actual direction. S31 has a count of 62 with holes at 29 and 41. On variants that set `BOARD_HAS_PIN_REMAP` and omit `BOARD_USES_HW_GPIO_NUMBERS`, translate Arduino pin numbers exactly once so the wire IDs match the physical GPIOs printed on the board diagram. [IDF GPIO macros](https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_hal_gpio/include/hal/gpio_types.h) · [S31 capabilities](https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/esp32s31/include/soc/soc_caps.h) · [Arduino pin remapping](https://github.com/espressif/arduino-esp32/blob/4.0.0/cores/esp32/io_pin_remap.h) |
| ADC and PWM | Use value checks for `SOC_ADC_SUPPORTED` and `SOC_LEDC_SUPPORTED` around the corresponding declarations and calls. Core 4 declares `analogReadComparator()` under `CONFIG_IDF_TARGET_ESP32S31`. Use that exact guard for S31 diagnostics. `SOC_LEDC_TIMER_BIT_WIDTH` is a hardware ceiling and `SOC_LEDC_CHANNEL_NUM` is a per-group count. Scale duty using the configured timer resolution. [Core 4 ADC header](https://github.com/espressif/arduino-esp32/blob/4.0.0/cores/esp32/esp32-hal-adc.h) · [Core 4 LEDC implementation](https://github.com/espressif/arduino-esp32/blob/4.0.0/cores/esp32/esp32-hal-ledc.c) |
| Peripheral ownership | `SOC_I2C_SUPPORTED`, `SOC_GPSPI_SUPPORTED`, and `SOC_PARLIO_SUPPORTED` are capability macros. The `ESP32_BUS_TYPE_*` names they guard are C enum members, so `#ifdef` silently drops those branches. Prefer the current core’s PeriMan ownership and name lookups when adding labels. [Core 4 PeriMan declarations](https://github.com/espressif/arduino-esp32/blob/4.0.0/cores/esp32/esp32-hal-periman.h) |
| Wi-Fi and PSRAM | Core 4 exposes its Wi-Fi API when `SOC_WIFI_SUPPORTED || CONFIG_ESP_HOSTED_ENABLED` is true. Account for hosted Wi-Fi if qualifying a companion-radio board. Keep the runtime STA connection check. `SOC_SPIRAM_SUPPORTED` describes silicon capability and `BOARD_HAS_PSRAM` reflects board build settings. Use `psramFound()` to decide whether the running device can supply PSRAM telemetry. [Core 4 Wi-Fi header](https://github.com/espressif/arduino-esp32/blob/4.0.0/libraries/WiFi/src/WiFi.h) · [Core 4 PSRAM implementation](https://github.com/espressif/arduino-esp32/blob/4.0.0/cores/esp32/esp32-hal-psram.c) |

ESP-IDF 6.1.1 also offers `SOC_HAS(module)` and `SOC_IS(target)`. Keep uses of those helpers in the Core 4 backend. The Core 3 backend can use the direct capability macros above. [ESP-IDF capability helpers](https://github.com/espressif/esp-idf/blob/v6.1.1/components/soc/include/soc/soc_caps_eval.h)

Apply the enum check to `/espinfo` as well. GPIOViewer currently wraps `ESP_RST_USB`, `ESP_RST_JTAG`, and `ESP_RST_EFUSE` cases in `#ifdef`. Both IDF 5.1.4 and 6.1.1 declare them as enum members. Use those cases directly across the supported versions so the device reports a meaningful reset reason. [IDF 5.1.4 reset reasons](https://github.com/espressif/esp-idf/blob/v5.1.4/components/esp_system/include/esp_system.h) · [IDF 6.1.1 reset reasons](https://github.com/espressif/esp-idf/blob/v6.1.1/components/esp_system/include/esp_system.h)

### Migrate from macro interception to runtime pin inspection

Make the current owner and hardware configuration the primary inputs to the live viewer. The existing macros see calls only in translation units that include the header. While the tracking table has room, `pinMode(pins[i++], OUTPUT)` evaluates the index twice and can configure a different pin from the one recorded.

1. **Detect PWM ownership first.** In `readGPIO()`, query `perimanGetPinBusType()` for the physical GPIO. If LEDC owns it, read the raw duty with `ledcRead()`. This covers zero duty and PWM started by `analogWrite()` in a separately compiled library. Recheck ownership on subsequent samples so detach and pin reuse are reflected. Neither core provides a public per-pin resolution getter. Isolate resolution lookup in `mapLedcReadTo8Bit()`, verify shared-timer changes on each core, and avoid retaining a driver handle across detachment. [Core 3 PeriMan](https://github.com/espressif/arduino-esp32/blob/3.0.0/cores/esp32/esp32-hal-periman.h) · [Core 4 LEDC API](https://github.com/espressif/arduino-esp32/blob/4.0.0/cores/esp32/esp32-hal-ledc.h)
2. **Read effective GPIO settings.** Use `gpio_get_io_config()` on supported ESP-IDF 5.5 and 6.x builds for input/output enable, pulls, and open drain. This can expose configuration applied directly through ESP-IDF, outside Arduino’s Peripheral Manager. Keep `/pinmodes` compatible with its existing meaning of explicitly requested sketch modes. A pad left at its reset settings can look identical to one explicitly configured as input. Treat unknown ownership conservatively when deciding whether automatic ADC sampling is safe. [ESP-IDF GPIO readback](https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32/api-reference/peripherals/gpio.html)
3. **Narrow the macro fallback.** Retain call tracking for early Core 3.x where readback is incomplete. For Core 4, test with all three hooks disabled first. Use a hook only for a demonstrated gap, such as a requested pin mode that the available runtime data cannot distinguish. Have each retained macro forward once to a typed inline function. Call the real Arduino API once, preserve its return value, and record LEDC metadata only after successful attachment. Store the latest requested configuration per GPIO, replace it on reconfiguration, and invalidate stale PWM metadata when ownership changes.

### PWM scaling

Core 4 direct LEDC uses `2^resolution` for full duty. Core 3.3.12 can return that same raw value after remapping a legacy full-on write. Keep the raw value in `v`, preserve Core 3's display behavior within range, and keep `s` in 0–255 for explicit and implicit PWM. [LEDC migration guide](https://docs.espressif.com/projects/arduino-esp32/en/latest/migration_guides/ledc_duty_range.html) · [Core 3.3.12 LEDC implementation](https://github.com/espressif/arduino-esp32/blob/3.3.12/cores/esp32/esp32-hal-ledc.c) · [Core 4.0.0 LEDC implementation](https://github.com/espressif/arduino-esp32/blob/4.0.0/cores/esp32/esp32-hal-ledc.c)

### Peripheral ownership and GPIO banks

Replace the `#ifdef` checks on `ESP32_BUS_TYPE_*` enum members with a capability-aware check using `perimanGetPinBusType()`. Verify the default skip and the documented opt-out for I²C, SPI, and UART. [Core 3 PeriMan header](https://github.com/espressif/arduino-esp32/blob/3.0.0/cores/esp32/esp32-hal-periman.h) · [Core 4 PeriMan header](https://github.com/espressif/arduino-esp32/blob/4.0.0/cores/esp32/esp32-hal-periman.h)

Validate GPIOs before reading them and correct the low-bank output-enable check in `readADCPinsConfiguration()`, which currently reads the high bank on wide targets. Prefer the read-only `gpio_get_io_config()` call on verified ESP-IDF 5.5 and 6.x targets and isolate the register fallback for earlier Core 3 releases. [ESP-IDF 5.5.4 GPIO API](https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32/api-reference/peripherals/gpio.html) · [ESP-IDF 6.1.1 GPIO API](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32/api-reference/peripherals/gpio.html)

### ADC and touch

Keep Arduino read APIs and SoC capability checks. Avoid probing outputs, reserved pads, or pins owned by another peripheral. Fix `NO_PIN_FUNCTIONS` so it disables startup discovery and automatic ADC sampling as well as the REST route. Distinguish a valid ADC zero from an unavailable sample when the driver provides that information. Verify ADC behavior with Wi-Fi active and preserve digital and PWM monitoring with the flag enabled. [Arduino ADC API](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/adc.html) · [ESP-IDF 6.0 peripheral migration](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/migration-guides/release-6.x/6.0/peripherals.html)

### HTTP, SSE, and diagnostics

Keep `AsyncWebServer` and `AsyncEventSource`. Espressif's `WebServer::enableSSE()` migration applies to the bundled synchronous server. Verify async startup, multiple clients, reconnects, mDNS, and idle events on both core lines. Give a new client a consistent initial snapshot, including zero-valued pins, and emit a delta when the pin type changes with an equal raw value. Check `/espinfo` and `/partition` for valid JSON and meaningful ESP-IDF version, chip, heap, and PSRAM fields. [Core 4 migration guide](https://docs.espressif.com/projects/arduino-esp32/en/latest/migration_guides/3.x_to_4.0.html)

## 3. Companion app changes in GPIOViewerVueApplication

The reviewed Vue checkout is version **2.3.5** at commit `87f71ee`. It can consume the same wire format from either core. `src/App.vue` reads `window.gpio_settings` and opens `/events`. `BoardImage.vue` clamps `s` to 0–255 for the color and bar, and displays the raw `v`. It can already show an 8-bit PWM raw duty of 256 or a digital High with `s=256, v=1`. `ESPInfo.vue` already displays the Arduino and ESP-IDF versions from `/espinfo`. Run the current hosted client against Core 4 before publishing a new app bundle. [Vue event handling](https://github.com/thelastoutpostworkshop/GPIOViewerVueApplication/blob/87f71ee/src/App.vue) · [Board rendering](https://github.com/thelastoutpostworkshop/GPIOViewerVueApplication/blob/87f71ee/src/components/BoardImage.vue) · [ESP Info view](https://github.com/thelastoutpostworkshop/GPIOViewerVueApplication/blob/87f71ee/src/views/ESPInfo.vue)

### Changes for the planned firmware behavior

The GPIO4 hardware run reproduced a plotter issue in the hosted app. The board showed PWM at 128 and the chart plotted 128, while the GPIO4 chip still showed its initial Analog icon. Use that transition as the first browser regression case. After detach, the firmware itself continued sending the PWM type, so that case also needs a firmware fix. [Screenshots and event samples](extras/baseline/RESULTS.md#what-the-app-showed)

1. **Preserve the initial snapshot across later deltas.** `App.vue` currently replaces `store.currentStates` with each incoming batch. If indicators load after the snapshot and a subsequent delta, the board can miss every pin absent from that delta. Merge entries by GPIO in `src/stores/gpiostore.ts`, use the accumulated state when loading a board, and feed each incoming batch to history once. Exercise first connect, reconnect, and switching boards with a pin held at zero.
2. **Update plot history when a pin changes type.** `addLastPinValues()` assigns `gpioType` only on first sight. On a `t` change, update the stored type and restart that pin’s series so `src/views/Plotter.vue` switches its filters, units, and digital display together. Test PWM → digital when both raw values are zero. Also add plain `INPUT` (1) to `src/const.ts` and the input classification in `src/functions.ts`. Both core lines emit that mode and the app currently omits it. [Plotter](https://github.com/thelastoutpostworkshop/GPIOViewerVueApplication/blob/87f71ee/src/views/Plotter.vue) · [App mode constants](https://github.com/thelastoutpostworkshop/GPIOViewerVueApplication/blob/87f71ee/src/const.ts) · [Core GPIO mode constants](https://github.com/espressif/arduino-esp32/blob/4.0.0/cores/esp32/esp32-hal-gpio.h)
3. **Handle disabled pin discovery.** Have `fetchPinFunctions()` in `src/App.vue` handle the optional route’s 404 before parsing JSON. Keep digital and PWM displays active. In `PinInformation.vue`, distinguish unavailable discovery from a successful response with no functions for the selected pin. Exercise this path on both core lines with `NO_PIN_FUNCTIONS`. [Pin details](https://github.com/thelastoutpostworkshop/GPIOViewerVueApplication/blob/87f71ee/src/components/PinInformation.vue)

### App work for the follow-up features

- Extend `src/types/types.ts` and the pin detail view with optional PWM frequency/resolution, peripheral owner, pin configuration, and signed millivolts as firmware exposes each field. Show units, retain legitimate zero values, and render a missing measurement as unavailable. Keep raw counts in the existing plot series. A millivolt series should have its own unit and accept negative samples. Older firmware can continue supplying only `{s, v, t}`.
- For an ESP32-S31 board, add its photo to `public/devboards_images/`, add aligned GPIO coordinates in `public/indicators/`, and register both in `public/boards.json`. The current Generic View ends at GPIO54. Check at least one exposed GPIO above 54 on the chosen board and omit unavailable or unbonded pads. [Board authoring instructions](https://github.com/thelastoutpostworkshop/GPIOViewerVueApplication/blob/87f71ee/AGENTS.md) · [S31 GPIO reference](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32s31/api-reference/peripherals/gpio.html)

### Browser and deployment checks

Extend the existing Vitest and Playwright cases with Core 3 and Core 4 payloads. The current smoke fixture uses 255 for digital High. Add the firmware’s 256 sentinel, PWM at zero and full duty, an equal-value type transition, an early snapshot followed by a delta, and a missing `/pinfunctions` route. Run `npm test`, `npm run test:e2e`, and `npm run build` in the Vue repo. Check the new client against 1.7.1 firmware and both candidate core builds. [Browser fixtures](https://github.com/thelastoutpostworkshop/GPIOViewerVueApplication/blob/87f71ee/e2e/gpioviewer-smoke.e2e.ts)

Smoke-test the production output through the firmware-generated HTML as well. Under `gpio_viewer_1_5/`, firmware requests `GPIOViewerVue.js` and `assets/main.css`. Vite fixes the JavaScript name but the local build emits a hashed stylesheet. Publish that stylesheet at the expected URL or configure a stable output name. Verify fonts, board images, and indicator JSON load from the same hosted bundle. If the asset directory changes, update the firmware’s `baseURL` and Vite’s asset URL together while retaining the old directory for deployed devices. [Vite configuration](https://github.com/thelastoutpostworkshop/GPIOViewerVueApplication/blob/87f71ee/vite.config.ts)

## 4. Verify both core lines and release

| Core version | Compile coverage |
| --- | --- |
| 3.0.0 | Shipped example on ESP32, ESP32-S3, and ESP32-C3 to check the documented floor. |
| 3.2.0 | Shipped example on ESP32-S3 to exercise the existing mid-series configuration. |
| 3.3.12 | Existing development and shipped-example baselines on ESP32-S3. |
| 3.3.13 and 4.0.0 | Shipped example on ESP32, ESP32-S3, and ESP32-C3, plus the development sketch on ESP32-S3. Include `NO_PIN_FUNCTIONS` and the pinned PlatformIO examples. |

Add a compile-only CI matrix for the documented Core 3 floor and current stable releases of both core lines. Run it for firmware, example, and dependency changes. Keep hardware results in the release checklist.

### Core 4 runtime inspection acceptance criteria

Compare GPIOViewer 1.7.1 on Core 3.3.12 with the Core 4 candidate built with interception disabled. Begin with both GPIO4 call paths on the same ESP32-S3 and hosted app. Match the board view and Plotter to the corresponding serial phase, REST responses, and SSE events. Use the sketch-requested duty and the core’s documented scaling to check displayed values. Extend that fixture for the additional cases below.

| User-visible feature | Evidence required before making runtime inspection the default |
| --- | --- |
| Pin mode and peripheral ownership | Compare an untouched pin with an explicit `pinMode(INPUT)`, then exercise pull-up, pull-down, output, open drain, and reassignment. Check which pins appear in `/pinmodes` and the mode shown in the app. Use a pin configured from a separate `.cpp` file to verify detection beyond the sketch. |
| PWM display and history | For explicit LEDC and implicit `analogWrite()`, check zero, intermediate, and full duty at two resolutions. Verify raw duty, normalized display value, and pin type before and after a shared-timer change or detach. A pin that still looks like PWM but loses its duty scale fails this check. |
| ADC, touch, and coexistence with the sketch | Compare ADC and touch pin lists and analog readings with Wi-Fi active. Check `NO_PIN_FUNCTIONS` and the peripheral-skip setting. Verify that digital inputs and active I²C, SPI, and UART devices continue operating while the viewer samples. |
| Existing sketch and browser interface | Open the board view, pin details, plotter, ESP info, and memory map. Check startup and reconnect, REST and SSE payloads, heap and PSRAM, custom port, and sampling interval. Build the hook-free candidate with `<gpio_viewer.h>` both first and after the Arduino peripheral headers. |

Record pass, fail, or unverified for each supported configuration. A failed or unverified feature keeps the hook-free default pending for that configuration. Verify any targeted fallback against the same case before release. Document include-order independence for configurations that pass with all hooks disabled.

### Cross-core regression checks

Compile the same shipped Arduino and PlatformIO examples against both core lines using only the existing public include and class. Check the compiler dependency files to confirm each build selected only its matching backend. Include the public header from two sketch translation units and verify the build links and both see the same tracked pin state. Repeat the supported opt-out case with `NO_PIN_FUNCTIONS` defined before the public include.

Test the migration on both core lines with a separate `.cpp` file that uses `analogWrite()` without including GPIOViewer. Verify zero-duty PWM, detach followed by digital reuse, and the existing SSE fields. For the fallback, exercise `pinMode(pins[i++], OUTPUT)`, repeated mode changes, and assignment of a failed `ledcAttach()` result. Confirm one increment, the intended physical pin, the latest requested mode in `/pinmodes`, and a false return with no new PWM record. Compare the first-include build with a hooks-disabled build before documenting support for other include orders.

Run the following hardware checks on Core 3.3.13 and 4.0.0. Use ESP32-S3 with PSRAM and ESP32-C3 without PSRAM for the main smoke tests, and an original ESP32 for its GPIO and ADC behavior. Record the actual FQBN, core, dependency versions, and board options used.

- Connect in STA mode and open the current hosted UI by IP and mDNS. Check the default and custom port, every REST route, heap and PSRAM reporting, two simultaneous SSE clients, idle traffic, and the initial pin state on reconnect. Compare flash use, free heap, and stream stability at 100 ms and 25 ms sampling.
- Exercise digital input and output, repeated `pinMode()`, valid GPIOs on both sides of pin 32 where available, and invalid or reserved GPIOs. Run I²C, SPI, and UART traffic while monitoring and verify the viewer leaves active transfers working.
- Command zero, midrange, one count below full scale, and full-scale PWM duty from the sketch. Compare the serial command and LEDC readback with the app’s raw reading, color/bar, Plotter, and SSE `v` and `s`. Exercise `ledcAttachChannel()`, `analogWrite()`, detach and reattach, failed attach, and a timer frequency or resolution change.
- Check ADC and touch capabilities against the board pin map while Wi-Fi is active. On a board with a stable analog source, compare the app's raw reading with the sketch's ADC reading on the same pin, including a grounded input where available. Repeat with `NO_PIN_FUNCTIONS` defined and check a board with known probing conflicts, such as the XIAO ESP32S3 Sense, when available.

Release after the compile matrix, hardware checks, and hosted-client checks pass. Document the verified core, board, and dependency combinations in README and the example comments. Document which configurations still require the first include for call tracking. Update the `release` string and `library.properties` version together. Track board-specific additions against their own hardware results.

## Follow-up features and APIs

Schedule PWM and pin diagnostics, calibrated voltages, and ESP32-S31 board support after the compatibility release. Add telemetry through optional fields or a separate read-only endpoint so the existing SSE and REST consumers can continue to use their current contracts.

| Priority | Feature | API and rollout |
| --- | --- | --- |
| 1 | PWM diagnostics | Show frequency, resolution, raw duty, and duty percentage for active PWM pins. Use `ledcReadFreq(pin)` and the compatibility helper's timer data. Core 3.3.12 and 4.0.0 both return zero frequency at zero duty, so report frequency as unavailable when a reliable timer value is missing. Configure known frequencies and duty values in the sketch, change a shared timer, and compare the app with the sketch's LEDC readback. Label the displayed frequency as the configured timer frequency. [Core 3 LEDC implementation](https://github.com/espressif/arduino-esp32/blob/3.3.12/cores/esp32/esp32-hal-ledc.c) · [Core 4 LEDC implementation](https://github.com/espressif/arduino-esp32/blob/4.0.0/cores/esp32/esp32-hal-ledc.c) |
| 2 | Read-only pin configuration | Add a per-pin diagnostics view for current peripheral ownership, active input/output mode, pulls, drive strength, and open drain. Use `perimanGetTypeName()` for labels, including new owners such as PARLIO where available. Use `gpio_get_io_config()` on verified SDKs and return the available tracked mode and owner on earlier Core 3 releases. Fetch on demand to keep the sampling loop lightweight. [Core 4 PeriMan header](https://github.com/espressif/arduino-esp32/blob/4.0.0/cores/esp32/esp32-hal-periman.h) · [ESP-IDF 6.1.1 GPIO API](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32/api-reference/peripherals/gpio.html) |
| 3 | Selected-pin voltage telemetry | Offer opt-in calibrated millivolts via `analogReadMilliVolts()` or sketch-supplied samples when the sketch already owns the ADC. Keep raw readings available and support signed millivolts where the core exposes them. Honor peripheral ownership and `NO_PIN_FUNCTIONS` for viewer-initiated reads. [Arduino ADC API](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/adc.html) |
| 4 | ESP32-S31 board support | Add a Core 4 compile and hardware lane, verify the board pin map in the hosted UI, and qualify ADC separately. S31's ordinary `analogRead()` returns zero with an error. Use calibrated millivolts for the display and expose the nonlinear `analogReadComparator()` vector only as a distinct diagnostic field if useful. Gate the code on target capabilities. [Core 4.0.0 release](https://github.com/espressif/arduino-esp32/releases/tag/4.0.0) · [Arduino ADC API](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/adc.html) |
