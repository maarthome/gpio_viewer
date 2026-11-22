#pragma once
#include <Arduino.h>

constexpr uint8_t baselinePin = 4;
bool runSeparatePinPhase(char phase);

// Internal linkage gives each translation unit its own copy. Only the sketch
// includes GPIOViewer before this function and sees its Arduino call macros.
static bool runPinPhase(char phase)
{
    switch (phase)
    {
    case 'a':
        pinMode(baselinePin, INPUT_PULLUP);
        return true;
    case 'b':
        // Group the legacy comma-expression macro to keep the real attach result.
        return (ledcAttach(baselinePin, 5000, 8)) && ledcWrite(baselinePin, 0);
    case 'c':
        return ledcWrite(baselinePin, 128);
    case 'd':
        return ledcWrite(baselinePin, 0);
    case 'e':
    {
        const bool detached = ledcDetach(baselinePin);
        pinMode(baselinePin, INPUT_PULLDOWN);
        return detached;
    }
    default:
        return false;
    }
}
