#ifndef _GPIOVIEWER_
#define _GPIOVIEWER_

#if __has_include(<esp_arduino_version.h>)
#include <esp_arduino_version.h>
#endif

#if !defined(ESP_ARDUINO_VERSION_MAJOR) || ESP_ARDUINO_VERSION_MAJOR < 3
#error "GPIOViewer requires Arduino ESP32 core version 3 or newer"
#else

#include <Arduino.h>

inline const char *release = "1.7.1";
inline String mdnsHostname = "gpioviewer";
inline const String baseURL = "https://thelastoutpostworkshop.github.io/microcontroller_devkit/gpio_viewer_1_5/";
inline String arduinoCoreVersion;

namespace gpio_viewer_detail
{
inline bool servePinFunctions = true;
#ifdef NO_PIN_FUNCTIONS
// A sketch-local opt-out also applies when another translation unit calls begin().
inline const bool pinFunctionsOptOut = (servePinFunctions = false);
#endif
}

enum pinTypes
{
    digitalPin = 0,
    PWMPin = 1,
    analogPin = 2
};

#if ESP_ARDUINO_VERSION_MAJOR == 3
#include "detail/core3/backend.h"
#else
#include "detail/core4/backend.h"
#endif

#include "detail/viewer.h"

#ifdef GPIOVIEWER_ESP32CORE_VERSION_3
#include "detail/core3/hooks.h"
#endif

#endif
#endif
