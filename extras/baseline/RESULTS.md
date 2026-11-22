# ESP32-S3 GPIO4 baseline

On November 22, 2026, GPIOViewer 1.7.1 on Core 3.3.12 showed the sketch’s 8-bit PWM at 0 and 128. The two cases to carry into Core 4 are **reusing GPIO4 after detach** and **leaving PWM working when another translation unit configures it**. Both produced incorrect readings in the hosted app. [Repeat the experiment](README.md)

## What the app showed

Both paths start from a fresh board reset and fresh browser tabs. Each command ran on GPIO4, with at least two seconds between its serial acknowledgement and the browser capture. The board view used **ESP32-S3-Wroom-1**. The plotter had GPIO4 selected and its chart visible for every entry below. The serial and board results reproduced on a second pass.

| Command | Sketch with GPIOViewer macros | Separate Arduino `.cpp` |
| --- | --- | --- |
| `a` · Set input pull-up | Board **Digital High**. Plot **1**. | Board **Analog**. Plot **820**. |
| `b` · Attach 5 kHz, 8-bit PWM and write 0 | Both calls succeeded. Board **PWM 0**. Plot **0**. | Both calls succeeded. Board **Analog**. Plot **652**. |
| `c` · Write 128 | Write succeeded. Board **PWM 128**, **50%**. Plot **128**. | Write failed. Board **Analog**. Plot **823**. |
| `d` · Write 0 | Write succeeded. Board **PWM 0**. Plot **0**. | Write failed. Board **Analog**. Plot **759**. |
| `e` · Detach and set input pull-down | Detach succeeded. Board still showed **PWM**, **0%**, with a fluctuating raw value. Plot **692** at capture. | Detach failed. The sketch then called `pinMode(INPUT_PULLDOWN)`. Board **Analog**. Plot **647**. |

The raw values above are individual app samples. During a fluctuating phase the pin detail, board chart, and SSE capture can legitimately show different numbers at their respective capture times. The 5 kHz setting is the argument passed to Arduino. The app reports sampled duty and pin classification. [Serial acknowledgements, GPIO4 SSE samples, modes and chart readings](core3/gpio4.json)

| Screenshot from the hosted app | What to look for |
| --- | --- |
| [Sketch at half duty](core3/sketch-half-duty-pin.png) and [its plot](core3/sketch-half-duty-plot.png) | Pin details show PWM at 128. The chart tracks 128, but its GPIO4 chip keeps its initial Analog icon. |
| [Sketch after detach](core3/sketch-after-detach.png) | Pin details still say PWM and Output. The displayed raw value exceeds the configured 8-bit range while the bar reads 0%. |
| [Separate caller after the failed write of 128](core3/separate-duty-write.png) | Pin details show Analog and mode “Not set”. |

## What the firmware reported

- On the sketch path, the `gpio-state` event for half duty was `{"4":{"s":128,"v":128,"t":1}}`. After detach an observed sample was `{"4":{"s":0,"v":813,"t":1}}`. The firmware itself still reported PWM. The existing tracked-pin lookup keeps the old attachment and its missing-bus branch leaves the raw value unset. [Firmware implementation](../../src/gpio_viewer.h)
- On the separate path, all five board captures showed Analog and `/pinmodes` returned `[]` throughout. The failed writes and detach show that the problem also affects the sketch. The behavior is consistent with the viewer calling `analogRead()` on an untracked ADC-capable pin at zero duty and the core assigning the pin to ADC. The run did not trace Peripheral Manager ownership directly. [Viewer sampling](../../src/gpio_viewer.h) · [Core 3.3.12 ADC implementation](https://github.com/espressif/arduino-esp32/blob/3.3.12/cores/esp32/esp32-hal-adc.c)
- On the sketch path, `/pinmodes` recorded GPIO4 mode `"5"` after pull-up and appended `"9"` after pull-down. Pin details showed “Not set” at pull-up and “Output” after detach. `/pinfunctions` identified GPIO4 as both ADC- and touch-capable. The separate `/free_psram` route returned HTTP 200 with malformed JSON even though `/espinfo` reported 8 MB PSRAM. [Captured REST responses](core3/rest.json)

## Builds and board

The board identified as an ESP32-S3 rev 0.1 on COM21 with 16 MB QIO flash and 8 MB OPI PSRAM. Both profiles specify the existing default partition layout, UART for serial, ESP Async WebServer 3.12.1, and Async TCP 3.6.1. The Core 3 upload used the same partition table bytes read from the board and full-chip erase was disabled. The hosted app was 2.3.5 on port 8080 with 100 ms sampling. [Board and dependency settings](sketch.yaml)

- **Core 3.3.12** compiled, uploaded, and ran both paths. Arduino CLI reported 977,785 bytes of program storage and 48,884 bytes of global variables. The running board reported ESP-IDF v5.5.5.
- **Core 4.0.0** compiled and linked the same sketch and GPIOViewer 1.7.1 with the same board options and placeholder Wi-Fi credentials. The named-profile build with Arduino CLI 1.6.0 reported 1,050,450 bytes of program storage and 50,592 bytes of global variables. Core 4 runtime behavior remains unverified.

## Checks for the next implementation

After the Core 3 split, repeat both paths and compare their behavior with this record. For Core 4, require all LEDC operations to succeed on both paths, including the write after zero duty. The app should show PWM 0 → 128 → 0 and then digital Low after detach. Verify that both views update their pin type, the plot keeps the raw readings, and monitoring preserves the sketch’s peripheral ownership. [Core 4 acceptance criteria](../../CORE_4_SUPPORT_PLAN.md#core-4-runtime-inspection-acceptance-criteria)
