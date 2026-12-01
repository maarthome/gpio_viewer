# GPIOViewer repository guide

GPIOViewer monitors GPIO, PWM, ADC, heap, and PSRAM on ESP32 boards. The Arduino library serves an HTML entry point and sends telemetry to a separate Vue web app through ESP Async WebServer. Supported Arduino-ESP32 cores are 3.x and 4.x.

## Key files and layout
- `src/gpio_viewer.h` is the public entry point. It selects the pin backend and includes sketch-facing hooks last.
- `src/detail/viewer.h` owns the public class, Wi-Fi, HTTP/SSE server, hosted-app shim, and sampling loop. `src/detail/core3/` and `src/detail/core4/` contain core-specific pin inspection and hooks.
- `gpio_viewer.ino`: Dev/test sketch that exercises GPIO/PWM/analog tasks; uses `secrets.h` for WiFi creds.
- `examples/gpioviewer/gpioviewer.ino`: Minimal usage example expected to ship with the library (keep includes/comments aligned with README).
- `examples/platformio`: PlatformIO example (`platformio.ini`, `src/main.cpp`) showing library usage.
- `sketch.yaml` defines the development build profiles. The GPIO4 hardware fixture has its own profiles in `extras/baseline/sketch.yaml`.
- Generated/ephemeral: `build/` outputs (bins, map, compile_commands), `.vscode/` configs; leave untouched unless intentionally regenerating locally.

## Build and upload
| Arduino-ESP32 core | Development profile at repository root | Shipped profile in `examples/gpioviewer` |
| --- | --- | --- |
| 3.x | `Core_3` | `example` |
| 4.x | `Core_4` | `example_v4` |

- From the repo root, build the development sketch with `arduino-cli compile --profile Core_3`. To validate the shipped example against this checkout, use the staged local library procedure in `CORE_4_SUPPORT_PLAN.md`. The S3 hardware profile in `extras/baseline/README.md` selects the verified flash layout and disables full-chip erase.
- PlatformIO example: `cd examples/platformio && pio run` or `pio run -t upload` (adjust `default_envs`/board if needed).
- Dependencies are pulled by the toolchains: ESPAsyncWebServer >=3.9.4, AsyncTCP >=3.4.10, SimpleRotary for the dev sketch. Ensure ESP32 core v3.x is installed.

## Coding notes and pitfalls
- Users must include `<gpio_viewer.h>` **first** so the macro wrappers for `pinMode`/`ledcAttach*` hook correctly; changing this breaks pin tracking.
- WiFi mode must be `WIFI_STA`; AP/AP_STA are explicitly unsupported. `connectToWifi` only handles STA.
- SSE endpoints and event names are coupled to the hosted UI: `/events` stream events named `gpio-state`, `free_heap`, and `free_psram`; REST endpoints `/release`, `/sampling`, `/free_psram`, `/espinfo`, `/partition`, `/pinmodes`, and `/pinfunctions` must remain stable unless you also update the frontend.
- Defining `NO_PIN_FUNCTIONS` before the include suppresses the `/pinfunctions` route and v4 Touch/Wake-capable discovery. Core 3 still discovers ADC/touch capabilities and samples ADC pins.
- Default HTTP port is `8080`; `setPort` allows override. Sampling interval defaults to `100ms` (`setSamplingInterval` to change).
- If adding features that affect assets, update `baseURL` in `src/gpio_viewer.h` to point at the correct hosted bundle or add bundling logic.
- Keep `release` string and `library.properties` version in sync when cutting releases.

## Validation expectations
- Before shipping library changes, build the development sketch and shipped example against the checkout. For changes to pin inspection or tracking, use the GPIO4 hardware fixture and its recorded app observations.

- Use the core and dependency versions pinned in each sketch's `sketch.yaml`. Validate v4-only changes with `Core_4` and `example_v4`. Use `Core_3` and `example` when the change affects the v3 build.
- For firmware updates on the connected board, compile and upload the requested profile through Arduino Maker Workshop MCP. Call `list_connected_sketches` first and use `list_ports` to discover the current port before uploading the compiled build. Both development profiles currently set `EraseFlash=all`.
- After uploading, verify the running build over Wi-Fi with `/espinfo`, `/release`, or the endpoint that exercises the change. Use `TODO.md` for open implementation and hardware validation checks.
- For CLI validation, run `arduino-cli compile --profile Core_4` from the repository root or `arduino-cli compile --profile example_v4` from `examples/gpioviewer`. Arduino IDE's bundled CLI is available as a fallback. Run `pio run` from `examples/platformio` to validate that example.
- The shipped Arduino example profiles pin a Library Manager release. To test the example against a source checkout, copy `examples/gpioviewer` to a temporary folder named `gpioviewer`. In the copy's `sketch.yaml`, replace `- GPIOViewer (version)` with `- dir: 'absolute path to the checkout'` and compile the selected profile there. The Arduino Library Manager indexer requires string entries in the shipped profiles.

## Web app and telemetry

- The Vue source lives in the sibling repository `../GPIOViewerVueApplication`. The board's HTML loads the published bundle at `baseURL` in `src/gpio_viewer.h`. Coordinate changes to `baseURL` and the asset URL in the Vue repository's `vite.config.ts` when the hosting path changes.
- `/events` sends `gpio-state`, `free_heap`, and `free_psram`. Core v4 also sends `pin-ownership` snapshots. Each snapshot replaces the previous GPIO-to-assignment map.
- Preserve the existing REST contracts at `/release`, `/sampling`, `/free_psram`, `/espinfo`, `/partition`, `/pinmodes`, and `/pinfunctions`. Use optional `/espinfo` fields for new board-level diagnostics and `/pinfunctions` for capabilities. The web app should handle firmware that omits optional fields.
- Validate Vue changes with `npm run build`, `npm test`, and `npm run test:e2e`. Use the Vite dev server to check local source and direct Playwright output to a temporary folder. The production build resolves assets at the hosted URL.
- Record user-facing web changes under the relevant version in the Vue repository's `CHANGELOG.md` and label features that require Arduino-ESP32 core v4.

## Releases and local files

- Keep `release` in `src/gpio_viewer.h` and `version` in `library.properties` in sync when cutting a library release. `/release` reports the firmware's `release` value.
- Keep Wi-Fi credentials in ignored `secrets.h`. The PlatformIO example uses `_secrets.h` as a template. Keep generated `build/` and `.vscode/` files local.
- Provide a short suggested commit message for each repository changed.
