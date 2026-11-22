#pragma once

#define IS_VERSION_3_OR_HIGHER true

// Keep the 1.7.1 comma expressions and record each request before calling Arduino.
#define ledcAttach(pin, freq, resolution) \
    (ledcChannelPinCount < maxChannels ? ledcChannelPin[ledcChannelPinCount][0] = (pin), ledcChannelPin[ledcChannelPinCount++][1] = (resolution) : 0), \
        ledcAttach((pin), (freq), (resolution))
#define ledcAttachChannel(pin, freq, resolution, channel) \
    (ledcChannelPinCount < maxChannels ? ledcChannelPin[ledcChannelPinCount][0] = (pin), ledcChannelPin[ledcChannelPinCount++][1] = (resolution) : 0), \
        ledcAttachChannel((pin), (freq), (resolution), (channel))

#define pinMode(pin, mode) \
    (pinModeCount < maxGPIOPins ? pinmode[pinModeCount][0] = (pin), pinmode[pinModeCount++][1] = (mode) : 0), \
        pinMode((pin), (mode))
