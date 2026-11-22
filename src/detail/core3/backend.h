#pragma once

#include <Arduino.h>
#include <esp32-hal-periman.h>
#include <soc/gpio_struct.h>
#include <soc/soc_caps.h>

// Selecting this backend also selects its sketch interception hooks.
#define GPIOVIEWER_ESP32CORE_VERSION_3

#ifdef GPIO_PIN_COUNT
#define maxGPIOPins GPIO_PIN_COUNT
#else
#define maxGPIOPins 49
#endif

#if defined(GPIO_PIN_COUNT) && (GPIO_PIN_COUNT > 32)
#define SUPPORT_EXTENDED_GPIO
#endif

// Sketch hooks and viewer instances share one set of records across translation units.
constexpr uint8_t maxChannels = 64;
inline uint8_t ledcChannelPin[maxChannels][2];
inline uint8_t ledcChannelPinCount = 0;
inline uint8_t pinmode[maxGPIOPins][2];
inline uint8_t pinModeCount = 0;

namespace gpio_viewer_detail
{
struct PinModeRecord
{
    uint8_t pin;
    uint8_t mode;
};

struct PinList
{
    uint8_t pins[maxGPIOPins];
    uint8_t count = 0;
};

class PinBackend
{
public:
    void begin()
    {
#ifdef SOC_ADC_SUPPORTED
        readADCPinsConfiguration();
#endif
#if defined(SOC_TOUCH_SENSOR_NUM) && SOC_TOUCH_SENSOR_NUM > 0
        readTouchPinsConfiguration();
#endif
    }

    void setSkipPeripheralPins(bool skip)
    {
        skipPeripheralPins = skip;
    }

    uint8_t modeCount() const { return pinModeCount; }
    PinModeRecord pinModeAt(uint8_t index) const { return {pinmode[index][0], pinmode[index][1]}; }
    const PinList &adcPins() const { return adc; }
    const PinList &touchPins() const { return touch; }

    int readGPIO(int gpioNum, uint32_t *originalValue, pinTypes *pintype)
    {
        int value;
        if (isTrackedPwmPin(gpioNum))
        {
            // This is an explicitely defined PWM Pin
            value = mapLedcReadTo8Bit(gpioNum, originalValue);
            *pintype = PWMPin;
            return value;
        }

        uint32_t ledc_value = ledcRead(gpioNum);
        if (ledc_value != 0)
        {
            // This is an implicit PWM Pin (direct analogWrite call without explicit ledcAttach)
            value = mapLedcReadTo8Bit(gpioNum, originalValue);
            *pintype = PWMPin;

            return ledc_value;
        }

        if (skipPeripheralPins && isPinOnPeripheralBus(gpioNum))
        {
            *pintype = digitalPin;
            *originalValue = 0;
            return 0;
        }

#ifdef SOC_ADC_SUPPORTED
        uint32_t analog_value = readADCPin(gpioNum);
        if (analog_value != 0)
        {
            *originalValue = analog_value;
            *pintype = analogPin;
            // Map value using the default resolution of 12 bits
            value = map(analog_value, 0, 4095, 0, 255);
            return value;
        }
#endif

        // Assume this is a digital pin
        *pintype = digitalPin;
        value = digitalRead(gpioNum);
        *originalValue = value;
        if (value == 1)
        {
            return 256;
        }
        return 0;
    }

private:
    PinList adc;
    PinList touch;
    bool skipPeripheralPins = true;

    int mapLedcReadTo8Bit(int gpioNum, uint32_t *originalValue)
    {
        ledc_channel_handle_t *bus = (ledc_channel_handle_t *)perimanGetPinBus(gpioNum, ESP32_BUS_TYPE_LEDC);
        if (bus != NULL)
        {
            uint8_t resolution;
            resolution = bus->channel_resolution;
            uint32_t maxDutyCycle = (1 << resolution) - 1;
            *originalValue = ledcRead(gpioNum);
            return map(*originalValue, 0, maxDutyCycle, 0, 255);
        }
        return 0;
    }
    bool isTrackedPwmPin(int gpioNum)
    {
        for (int i = 0; i < ledcChannelPinCount; i++)
        {
            if (ledcChannelPin[i][0] == gpioNum)
            {
                return true;
            }
        }
        return false;
    }
    bool isPinModeSet(int gpioNum)
    {
        for (int i = 0; i < pinModeCount; i++)
        {
            if (pinmode[i][0] == gpioNum)
            {
                return true;
            }
        }
        return false;
    }

    bool isPinOnPeripheralBus(int gpioNum)
    {
        // Skip pins owned by active peripherals to avoid interfering reads.
#ifdef ESP32_BUS_TYPE_I2C_MASTER_SDA
        if (perimanGetPinBus(gpioNum, ESP32_BUS_TYPE_I2C_MASTER_SDA) != NULL)
        {
            return true;
        }
#endif
#ifdef ESP32_BUS_TYPE_I2C_MASTER_SCL
        if (perimanGetPinBus(gpioNum, ESP32_BUS_TYPE_I2C_MASTER_SCL) != NULL)
        {
            return true;
        }
#endif
#ifdef ESP32_BUS_TYPE_I2C_SLAVE_SDA
        if (perimanGetPinBus(gpioNum, ESP32_BUS_TYPE_I2C_SLAVE_SDA) != NULL)
        {
            return true;
        }
#endif
#ifdef ESP32_BUS_TYPE_I2C_SLAVE_SCL
        if (perimanGetPinBus(gpioNum, ESP32_BUS_TYPE_I2C_SLAVE_SCL) != NULL)
        {
            return true;
        }
#endif
#ifdef ESP32_BUS_TYPE_SPI_MASTER_SCK
        if (perimanGetPinBus(gpioNum, ESP32_BUS_TYPE_SPI_MASTER_SCK) != NULL)
        {
            return true;
        }
#endif
#ifdef ESP32_BUS_TYPE_SPI_MASTER_MISO
        if (perimanGetPinBus(gpioNum, ESP32_BUS_TYPE_SPI_MASTER_MISO) != NULL)
        {
            return true;
        }
#endif
#ifdef ESP32_BUS_TYPE_SPI_MASTER_MOSI
        if (perimanGetPinBus(gpioNum, ESP32_BUS_TYPE_SPI_MASTER_MOSI) != NULL)
        {
            return true;
        }
#endif
#ifdef ESP32_BUS_TYPE_SPI_MASTER_SS
        if (perimanGetPinBus(gpioNum, ESP32_BUS_TYPE_SPI_MASTER_SS) != NULL)
        {
            return true;
        }
#endif
#ifdef ESP32_BUS_TYPE_SPI_SLAVE_SCK
        if (perimanGetPinBus(gpioNum, ESP32_BUS_TYPE_SPI_SLAVE_SCK) != NULL)
        {
            return true;
        }
#endif
#ifdef ESP32_BUS_TYPE_SPI_SLAVE_MISO
        if (perimanGetPinBus(gpioNum, ESP32_BUS_TYPE_SPI_SLAVE_MISO) != NULL)
        {
            return true;
        }
#endif
#ifdef ESP32_BUS_TYPE_SPI_SLAVE_MOSI
        if (perimanGetPinBus(gpioNum, ESP32_BUS_TYPE_SPI_SLAVE_MOSI) != NULL)
        {
            return true;
        }
#endif
#ifdef ESP32_BUS_TYPE_SPI_SLAVE_SS
        if (perimanGetPinBus(gpioNum, ESP32_BUS_TYPE_SPI_SLAVE_SS) != NULL)
        {
            return true;
        }
#endif
#ifdef ESP32_BUS_TYPE_UART_RX
        if (perimanGetPinBus(gpioNum, ESP32_BUS_TYPE_UART_RX) != NULL)
        {
            return true;
        }
#endif
#ifdef ESP32_BUS_TYPE_UART_TX
        if (perimanGetPinBus(gpioNum, ESP32_BUS_TYPE_UART_TX) != NULL)
        {
            return true;
        }
#endif
#ifdef ESP32_BUS_TYPE_UART_RTS
        if (perimanGetPinBus(gpioNum, ESP32_BUS_TYPE_UART_RTS) != NULL)
        {
            return true;
        }
#endif
#ifdef ESP32_BUS_TYPE_UART_CTS
        if (perimanGetPinBus(gpioNum, ESP32_BUS_TYPE_UART_CTS) != NULL)
        {
            return true;
        }
#endif
        return false;
    }
#ifdef SOC_ADC_SUPPORTED
    void readADCPinsConfiguration(void)
    {
        // Serial.println("GPIOViewer >> ADC Supported");
        // Serial.printf("GPIOViewer >> %d ADC available, %d channels each \n", SOC_ADC_PERIPH_NUM, SOC_ADC_MAX_CHANNEL_NUM);
        int8_t channel;
        for (int i = 0; i < GPIO_PIN_COUNT; i++)
        {
            if (!GPIO_IS_VALID_GPIO(i))
            {
                continue;
            }
#ifdef CONFIG_IDF_TARGET_ESP32C3
            if (i == 5)
            {
                // Pin 5 on ESP32C3 appears not supported for ADC
                continue;
            }
#endif
            channel = digitalPinToAnalogChannel(i);
            if (channel != -1)
            {
#ifdef SUPPORT_EXTENDED_GPIO
                if (i >= 32)
                {
                    // Check the extended bank using enable1
                    if (GPIO.enable1.val & (1 << (i - 32)))
                    {
                        // Pin is configured as OUTPUT (e.g., SPI may have taken over), skip it
                        continue;
                    }
                }
                else
                {
                    // For pins 0-31, check the base register
                    if (GPIO.enable1.val & (1 << i))
                    {
                        continue;
                    }
                }
#else
                if (GPIO.enable.val & (1 << i))
                {
                    // If GPIO has been configured as OUTPUT (for example by SPI), we cannot read it
                    continue;
                }
#endif
                // This ADC pin can be safely read
                adc.pins[adc.count] = i;
                adc.count++;
            }
        }
        // Serial.printf("GPIOViewer >> %d pins support ADC on your board\n", adc.count);
    }
    bool isPinInADCPins(int gpioNum)
    {
        for (int i = 0; i < adc.count; i++)
        {
            if (adc.pins[i] == gpioNum)
            {
                return true;
            }
        }
        return false;
    }
    uint32_t readADCPin(int gpioNum)
    {
        if (isPinInADCPins(gpioNum) && !(isTrackedPwmPin(gpioNum) || isPinModeSet(gpioNum)))
        {

            uint32_t analogValue = analogRead(gpioNum);
            return analogValue;
        }
        return 0;
    }
#endif

#ifdef SOC_TOUCH_SENSOR_NUM
    void readTouchPinsConfiguration(void)
    {
        // Serial.println("GPIOViewer >> Touch Supported");
        int8_t channel;
        for (int i = 0; i < GPIO_PIN_COUNT; i++)
        {
            channel = digitalPinToTouchChannel(i);
            if (channel != -1)
            {
                touch.pins[touch.count] = i;
                touch.count++;
            }
        }
        // Serial.printf("GPIOViewer >> %d pins support Touch on your board\n", touch.count);
    }
#endif
};
} // namespace gpio_viewer_detail
