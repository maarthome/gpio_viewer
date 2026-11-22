# GPIO Viewer support plan for Arduino-ESP32 Core 4

Espressif's November 2026 release of Arduino-ESP32 **4.0.0** uses ESP-IDF **6.1.1**. Support it in the same GPIOViewer release as Core **3.x**, retaining the documented **3.0.0** minimum. The repository currently lists **3.3.12** as its last tested version. Use that as the regression baseline and **3.3.13** as an additional Core 3 target. [Espressif 4.0.0 release](https://github.com/espressif/arduino-esp32/releases/tag/4.0.0) · [Espressif 3.3.13 release](https://github.com/espressif/arduino-esp32/releases/tag/3.3.13)

## Compatibility contract

- Keep the existing sketch API, first-include requirement for `<gpio_viewer.h>`, Wi-Fi STA setup, default port of 8080, and default sampling interval of 100 ms. Keep the compile-time requirement for Core 3 or newer.
- Keep the current hosted UI working with the existing HTTP routes and SSE event names. Preserve the `gpio-state` pin entries `{s, v, t}`, including raw readings in `v`, type codes in `t`, and the digital-high display value of 256 in `s`. Keep the payload formats of `free_heap` and `free_psram`.
- Retain `/release`, `/sampling`, `/free_psram`, `/espinfo`, `/partition`, `/pinmodes`, and the conditional `/pinfunctions` REST routes. Run the hosted UI and capture representative responses from the v1.7.1 baseline before changing the library. Check the existing `/free_psram` response builder against the client before deciding how to fix its malformed JSON.

## 1. Establish the build baseline

The development sketch and shipped example both compiled during planning with Core 3.3.12, ESP Async WebServer 3.12.1, and Async TCP 3.6.1 on ESP32-S3. The example build resolved GPIOViewer from a staged copy of this checkout.

1. Build the development sketch with `arduino-cli compile --profile next_release`, then build the shipped example under `examples/gpioviewer` with the checkout as its library. The root `example` profile pins GPIOViewer 1.7.0 and the nested one pins 1.7.1. For candidate validation, use `dir: ../..` in the nested profile or a staged equivalent, and check the compiler's library path. Use placeholder credentials for repeatable development builds. [Arduino CLI sketch profiles](https://arduino.github.io/arduino-cli/1.6/sketch-project-file/)
2. Add a separate Core 4 build lane. Start with the current profile's ESP Async WebServer **3.12.1** and Async TCP **3.6.1** on both core lines. If a dependency fails, reduce the failure to a small async HTTP/SSE sketch and find a published dependency pair for the affected core line. Record the combinations that pass, including a compatible pair for the 3.0.0 floor. [ESPAsyncWebServer 3.12.1](https://github.com/ESP32Async/ESPAsyncWebServer/releases/tag/v3.12.1) · [AsyncTCP 3.6.1](https://github.com/ESP32Async/AsyncTCP/releases/tag/v3.6.1)
3. Pin the PlatformIO example to verified packages for each core line and point its validation build at the checkout. Candidate pioarduino pins are **55.03.313** for Core 3.3.13 and **61.04.00** for Core 4.0.0. PlatformIO's official Espressif32 **8.0.0** is also a Core 3.3.12 option. Update the README and the example together once the builds pass. [pioarduino Core 3 package](https://github.com/pioarduino/platform-espressif32/releases/tag/55.03.313) · [pioarduino Core 4 package](https://github.com/pioarduino/platform-espressif32/releases/tag/61.04.00) · [PlatformIO Espressif32 8.0.0](https://github.com/platformio/platform-espressif32/releases/tag/v8.0.0)

## 2. Implement compatibility in the firmware

### Core and SoC checks

In [src/gpio_viewer.h](src/gpio_viewer.h), explicitly include the Arduino version header and clarify that the current `GPIOVIEWER_ESP32CORE_VERSION_3` branch already covers major versions 3 and 4. Share the implementation across both versions. Isolate differences in narrow helpers and use Arduino, ESP-IDF, or SoC checks according to which layer owns the API. Include low-level headers directly and verify GPIO counts, pin-number mappings, and capability flags on each target.

### PWM tracking and scaling

Use current LEDC ownership in `readGPIO()` and `mapLedcReadTo8Bit()` to recognize PWM even at zero duty. Handle failed attach, detach, pin reuse, and shared channel or timer changes. Keep existing `pinMode()`, `ledcAttach()`, and `ledcAttachChannel()` call sites working. Evaluate each wrapper argument once and preserve LEDC return values. Isolate access to `ledc_channel_handle_t` and account for detachment while the sampling task is running.

Core 4 direct LEDC uses `2^resolution` for full duty. Core 3.3.12 can return that same raw value after remapping a legacy full-on write. Keep the raw value in `v`, preserve Core 3's display behavior within range, and keep `s` in 0–255 for explicit and implicit PWM. [LEDC migration guide](https://docs.espressif.com/projects/arduino-esp32/en/latest/migration_guides/ledc_duty_range.html) · [Core 3.3.12 LEDC implementation](https://github.com/espressif/arduino-esp32/blob/3.3.12/cores/esp32/esp32-hal-ledc.c) · [Core 4.0.0 LEDC implementation](https://github.com/espressif/arduino-esp32/blob/4.0.0/cores/esp32/esp32-hal-ledc.c)

### Peripheral ownership and GPIO banks

Replace the `#ifdef` checks on `ESP32_BUS_TYPE_*` enum members with a capability-aware check using `perimanGetPinBusType()`. Verify the default skip and the documented opt-out for I²C, SPI, and UART. [Core 3 PeriMan header](https://github.com/espressif/arduino-esp32/blob/3.0.0/cores/esp32/esp32-hal-periman.h) · [Core 4 PeriMan header](https://github.com/espressif/arduino-esp32/blob/4.0.0/cores/esp32/esp32-hal-periman.h)

Validate GPIOs before reading them and correct the low-bank output-enable check in `readADCPinsConfiguration()`, which currently reads the high bank on wide targets. Prefer the read-only `gpio_get_io_config()` call on verified ESP-IDF 5.5 and 6.x targets and isolate the register fallback for earlier Core 3 releases. [ESP-IDF 5.5.4 GPIO API](https://docs.espressif.com/projects/esp-idf/en/v5.5.4/esp32/api-reference/peripherals/gpio.html) · [ESP-IDF 6.1.1 GPIO API](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32/api-reference/peripherals/gpio.html)

### ADC and touch

Keep Arduino read APIs and SoC capability checks. Avoid probing outputs, reserved pads, or pins owned by another peripheral. Fix `NO_PIN_FUNCTIONS` so it disables startup discovery and automatic ADC sampling as well as the REST route. Distinguish a valid ADC zero from an unavailable sample when the driver provides that information. Verify ADC behavior with Wi-Fi active and preserve digital and PWM monitoring with the flag enabled. [Arduino ADC API](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/adc.html) · [ESP-IDF 6.0 peripheral migration](https://docs.espressif.com/projects/esp-idf/en/stable/esp32/migration-guides/release-6.x/6.0/peripherals.html)

### HTTP, SSE, and diagnostics

Keep `AsyncWebServer` and `AsyncEventSource`. Espressif's `WebServer::enableSSE()` migration applies to the bundled synchronous server. Verify async startup, multiple clients, reconnects, mDNS, and idle events on both core lines. Give a new client a consistent initial snapshot, including zero-valued pins, and emit a delta when the pin type changes with an equal raw value. Check `/espinfo` and `/partition` for valid JSON and meaningful ESP-IDF version, chip, heap, and PSRAM fields. [Core 4 migration guide](https://docs.espressif.com/projects/arduino-esp32/en/latest/migration_guides/3.x_to_4.0.html)

## 3. Verify both core lines and release

| Core version | Compile coverage |
| --- | --- |
| 3.0.0 | Shipped example on ESP32, ESP32-S3, and ESP32-C3 to check the documented floor. |
| 3.2.0 | Shipped example on ESP32-S3 to exercise the existing mid-series configuration. |
| 3.3.12 | Existing development and shipped-example baselines on ESP32-S3. |
| 3.3.13 and 4.0.0 | Shipped example on ESP32, ESP32-S3, and ESP32-C3, plus the development sketch on ESP32-S3. Include `NO_PIN_FUNCTIONS` and the pinned PlatformIO examples. |

Add a compile-only CI matrix for the documented Core 3 floor and current stable releases of both core lines. Run it for firmware, example, and dependency changes. Keep hardware results in the release checklist.

Run the following hardware checks on Core 3.3.13 and 4.0.0. Use ESP32-S3 with PSRAM and ESP32-C3 without PSRAM for the main smoke tests, and an original ESP32 for its GPIO and ADC behavior. Record the actual FQBN, core, dependency versions, and board options used.

- Connect in STA mode and open the current hosted UI by IP and mDNS. Check the default and custom port, every REST route, heap and PSRAM reporting, two simultaneous SSE clients, idle traffic, and the initial pin state on reconnect. Compare flash use, free heap, and stream stability at 100 ms and 25 ms sampling.
- Exercise digital input and output, repeated `pinMode()`, valid GPIOs on both sides of pin 32 where available, and invalid or reserved GPIOs. Run I²C, SPI, and UART traffic while monitoring and verify the viewer leaves active transfers working.
- Compare displayed PWM with the generated signal at zero, midrange, one count below full scale, and full scale. Exercise `ledcAttachChannel()`, `analogWrite()`, detach and reattach, failed attach, and a timer frequency or resolution change. Confirm `s` is normalized and `v` reflects the raw duty.
- Verify ADC at ground and a known nonzero voltage while Wi-Fi is active, and touch capability discovery on a supported board. Repeat with `NO_PIN_FUNCTIONS` defined. Check a board with known probing conflicts, such as the XIAO ESP32S3 Sense, when available.

Release after the compile matrix and hardware checks pass. Document the verified core, board, and dependency combinations in README and the example comments. Align the README's include-order troubleshooting with the first-include requirement. Update the `release` string and `library.properties` version together. Keep the existing hosted asset bundle for the compatibility release and track board-specific additions against their own hardware results.

## Follow-up features and APIs

Ship these independently of the compatibility release. Add telemetry through optional fields or a separate read-only endpoint so the existing SSE and REST consumers can continue to use their current contracts.

| Priority | Feature | API and rollout |
| --- | --- | --- |
| 1 | PWM diagnostics | Show frequency, resolution, raw duty, and duty percentage for active PWM pins. Use `ledcReadFreq(pin)` and the compatibility helper's timer data. Core 3.3.12 and 4.0.0 both return zero frequency at zero duty, so report frequency as unavailable when a reliable timer value is missing. Verify shared timers and compare frequency and duty against a scope or logic analyzer. [Core 3 LEDC implementation](https://github.com/espressif/arduino-esp32/blob/3.3.12/cores/esp32/esp32-hal-ledc.c) · [Core 4 LEDC implementation](https://github.com/espressif/arduino-esp32/blob/4.0.0/cores/esp32/esp32-hal-ledc.c) |
| 2 | Read-only pin configuration | Add a per-pin diagnostics view for current peripheral ownership, active input/output mode, pulls, drive strength, and open drain. Use `perimanGetTypeName()` for labels, including new owners such as PARLIO where available. Use `gpio_get_io_config()` on verified SDKs and return the available tracked mode and owner on earlier Core 3 releases. Fetch on demand to keep the sampling loop lightweight. [Core 4 PeriMan header](https://github.com/espressif/arduino-esp32/blob/4.0.0/cores/esp32/esp32-hal-periman.h) · [ESP-IDF 6.1.1 GPIO API](https://docs.espressif.com/projects/esp-idf/en/v6.1.1/esp32/api-reference/peripherals/gpio.html) |
| 3 | Selected-pin voltage telemetry | Offer opt-in calibrated millivolts via `analogReadMilliVolts()` or sketch-supplied samples when the sketch already owns the ADC. Keep raw readings available and support signed millivolts where the core exposes them. Honor peripheral ownership and `NO_PIN_FUNCTIONS` for viewer-initiated reads. [Arduino ADC API](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/adc.html) |
| 4 | ESP32-S31 board support | Add a Core 4 compile and hardware lane, verify the board pin map in the hosted UI, and qualify ADC separately. S31's ordinary `analogRead()` returns zero with an error. Use calibrated millivolts for the display and expose the nonlinear `analogReadComparator()` vector only as a distinct diagnostic field if useful. Gate the code on target capabilities. [Core 4.0.0 release](https://github.com/espressif/arduino-esp32/releases/tag/4.0.0) · [Arduino ADC API](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/adc.html) |
