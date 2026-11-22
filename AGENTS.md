# AGENTS: GPIO Viewer

## What this repo is
- Arduino library that serves a web UI (assets hosted at `https://thelastoutpostworkshop.github.io/microcontroller_devkit/gpio_viewer_1_5/`) to monitor GPIO, PWM, ADC, heap, and PSRAM data from ESP32 boards via Async WebServer + Server-Sent Events.
- ESP32 Arduino core **v3+ is required**; older cores intentionally `#error`. Library release string lives in `src/gpio_viewer.h` (`release`) and `library.properties` (`version`).

## Key files and layout
- `src/gpio_viewer.h` is the public entry point. It selects the pin backend and includes the sketch-facing hooks last.
- `src/detail/viewer.h` owns the public class, Wi-Fi, the HTTP/SSE server, the hosted-app shim, and the sampling loop. `src/detail/core3/` owns pin inspection and macro tracking. The Core 4 entry currently delegates to that backend until runtime inspection is implemented.
- `gpio_viewer.ino`: Dev/test sketch that exercises GPIO/PWM/analog tasks; uses `secrets.h` for WiFi creds.
- `examples/gpioviewer/gpioviewer.ino`: Minimal usage example expected to ship with the library (keep includes/comments aligned with README).
- `examples/platformio`: PlatformIO example (`platformio.ini`, `src/main.cpp`) showing library usage.
- `sketch.yaml` defines the development build profiles. The GPIO4 hardware fixture has its own profiles in `extras/baseline/sketch.yaml`.
- Generated/ephemeral: `build/` outputs (bins, map, compile_commands), `.vscode/` configs; leave untouched unless intentionally regenerating locally.

## Build and upload
- From the repo root, build the development sketch with `arduino-cli compile --profile Core_3`. To validate the shipped example against this checkout, use the staged local library procedure in `CORE_4_SUPPORT_PLAN.md`. The S3 hardware profile in `extras/baseline/README.md` selects the verified flash layout and disables full-chip erase.
- PlatformIO example: `cd examples/platformio && pio run` or `pio run -t upload` (adjust `default_envs`/board if needed).
- Dependencies are pulled by the toolchains: ESPAsyncWebServer >=3.9.4, AsyncTCP >=3.4.10, SimpleRotary for the dev sketch. Ensure ESP32 core v3.x is installed.

## Coding notes and pitfalls
- Users must include `<gpio_viewer.h>` **first** so the macro wrappers for `pinMode`/`ledcAttach*` hook correctly; changing this breaks pin tracking.
- WiFi mode must be `WIFI_STA`; AP/AP_STA are explicitly unsupported. `connectToWifi` only handles STA.
- SSE endpoints and event names are coupled to the hosted UI: `/events` stream events named `gpio-state`, `free_heap`, and `free_psram`; REST endpoints `/release`, `/sampling`, `/free_psram`, `/espinfo`, `/partition`, `/pinmodes`, and `/pinfunctions` must remain stable unless you also update the frontend.
- In the 1.7.1 Core 3 backend, defining `NO_PIN_FUNCTIONS` before the include suppresses the `/pinfunctions` route. Core 3 still discovers ADC/touch capabilities and samples ADC pins.
- Default HTTP port is `8080`; `setPort` allows override. Sampling interval defaults to `100ms` (`setSamplingInterval` to change).
- If adding features that affect assets, update `baseURL` in `src/gpio_viewer.h` to point at the correct hosted bundle or add bundling logic.
- Keep `release` string and `library.properties` version in sync when cutting releases.

## Validation expectations
- Before shipping library changes, build the development sketch and shipped example against the checkout. For changes to pin inspection or tracking, use the GPIO4 hardware fixture and its recorded app observations.

## Sensitive and local-only data
- `secrets.h` (WiFi credentials) is `.gitignore`d; do not expose or commit its contents. PlatformIO example uses `_secrets.h` as a template.
- Avoid committing `build/` artifacts or `.vscode/` configs; they are local/editor outputs.
