#include <gpio_viewer.h>
#include "pin_phases.h"
#include "secrets.h"

GPIOViewer viewer;
constexpr uint16_t viewerPort = 8080;
char selectedPath = '1';
bool viewerStarted = false;

void reportStatus()
{
    Serial.printf("BASELINE STATUS path=%c pin=%u wifi=%s ip=%s port=%u\n",
                  selectedPath, baselinePin,
                  WiFi.status() == WL_CONNECTED ? "connected" : "disconnected",
                  WiFi.localIP().toString().c_str(), viewerPort);
}

void setup()
{
    Serial.begin(115200);
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);
    viewer.setPort(viewerPort);
}

void loop()
{
    if (!viewerStarted && WiFi.status() == WL_CONNECTED)
    {
        viewer.begin();
        viewerStarted = true;
        reportStatus();
    }

    if (Serial.available() > 0)
    {
        const char command = static_cast<char>(Serial.read());
        if (command == '?')
        {
            reportStatus();
        }
        else if (command == '1' || command == '2')
        {
            selectedPath = command;
            Serial.printf("BASELINE PATH path=%c\n", selectedPath);
        }
        else if (command >= 'a' && command <= 'e')
        {
            const bool ok = selectedPath == '1' ? runPinPhase(command) : runSeparatePinPhase(command);
            Serial.printf("BASELINE PHASE path=%c phase=%c ok=%d\n", selectedPath, command, ok);
        }
    }
    delay(5);
}
