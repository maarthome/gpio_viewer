# GPIO4 reference run on ESP32-S3

Run this sketch to compare how GPIOViewer reports the same pin operations from two callers. Path 1 calls Arduino with the viewer macros in scope. Path 2 calls Arduino from [direct_arduino.cpp](direct_arduino.cpp), compiled without the viewer header. Both execute the same [five phases](pin_phases.h). The reference board is an ESP32-S3 with 16 MB QIO flash and 8 MB OPI PSRAM. Leave GPIO4 unconnected so the internal pulls determine its digital level. [Recorded results](RESULTS.md)

## Build and connect

1. From the library root, place an ignored `extras/baseline/secrets.h` next to `baseline.ino`. It must provide the two strings `ssid` and `password` for the sketch's Wi-Fi STA connection. The development sketch's local `secrets.h` uses the same names. Compile-only builds can use placeholder strings.
2. Run the commands below from the library root. The sketch-local [profiles](sketch.yaml) select GPIOViewer from this checkout. Both use ESP Async WebServer 3.12.1, Async TCP 3.6.1, the default partition layout, and `EraseFlash=none`. Use the port reported for the reference board by `arduino-cli board list`. The tested CH343 port was `COM21`.

   ```powershell
   arduino-cli compile --profile Core_4 extras/baseline
   arduino-cli compile --profile Core_3 --upload --port COM21 extras/baseline
   arduino-cli monitor --port COM21 --config baudrate=115200
   ```

   The first command checks Core 4.0.0 compilation. The upload command runs the baseline on Core 3.3.12. To repeat with candidate firmware, use its checkout and change the upload profile to `Core_4`.

3. Send `?` in the serial monitor. When the sketch reports `BASELINE STATUS` with `wifi=connected`, open `http://<reported-ip>:8080/` on a computer connected to the board’s network. Select **ESP32-S3-Wroom-1**, confirm the displayed board name, and locate GPIO4 on the diagram. Use **ESP32 Generic View** for a direct comparison with the original PR 1 capture. Open Plotter in another tab and select GPIO4 as soon as it appears. Start the views and event capture before sending the first phase, then leave the displays unfrozen.

## Run each path from a fresh boot

Reset the board, wait for `wifi=connected`, and send `1` for the sketch path or `2` for the separately compiled path. The `BASELINE PATH` line confirms the selection. Send one phase character at a time. The sketch holds that state until the next command. Wait at least one second after each acknowledgement for sampling and allow time to record both views. A line ending is optional.

| Command | Operation on GPIO4 | Intended observation |
| --- | --- | --- |
| `a` | Set `INPUT_PULLUP` | Digital High, raw 1. A captured Arduino pull-up input mode is 5. |
| `b` | Attach LEDC at 5 kHz and 8 bits and write 0 | PWM, raw 0. |
| `c` | Write duty 128 | PWM, raw 128 with a bar near half scale. |
| `d` | Write duty 0 | PWM, raw 0. |
| `e` | Detach LEDC and set `INPUT_PULLDOWN` | Digital Low, raw 0. A captured pull-down input mode is 9. |

Each action emits `BASELINE PHASE path=N phase=X ok=0|1`. The marker records the command result. For `a`, Arduino's `pinMode()` returns void. For `e`, `ok` records the detach result. Record the actual pin type, raw value, input mode, and Plotter behavior even if a phase differs from the table. Between paths reset the board and reload both app tabs to clear firmware tracking and browser history. Reconnect the event capture and select the next path before sending `a`.

## Capture firmware and app observations

In a separate PowerShell window, set the board URL from the serial status and choose a fresh capture directory for the run. Start the SSE request before sending `a`. Stop it with Ctrl+C after recording `e`.

```powershell
$boardUrl = Read-Host 'Enter the board URL including port 8080'
$captureDir = Join-Path $env:TEMP ('gpio4-' + (Get-Date -Format 'yyyyMMdd-HHmmss'))
New-Item -ItemType Directory -Path $captureDir | Out-Null
curl.exe --silent --show-error --no-buffer "$boardUrl/events" --output "$captureDir/events.txt"
```

From another terminal, save the board's `/espinfo`, `/release`, `/sampling`, and `/pinfunctions` responses once per boot. Save `/pinmodes` after each phase. For example, substitute the board URL and actual capture directory in this command.

```powershell
curl.exe --silent --show-error "http://<reported-ip>:8080/pinmodes" --output "<capture-directory>/phase-a-pinmodes.json"
```

For each serial phase record the GPIO4 fields from the `gpio-state` events, the pin label/value and details shown on the board diagram, and the value/type visible in Plotter. Record a missing event when the stream stays connected and GPIO4 is absent during the hold. In particular, phases `d` and `e` share raw value 0 and should have different types. Record the board, core, profile, library/app versions, call path, and observations together. [Baseline results](RESULTS.md)
