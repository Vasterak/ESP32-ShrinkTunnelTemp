#include "definitions.h"
#include <ezButton.h>
#include <WiFi.h>

ezButton buttonEncoder(ENC_SW_PIN, INTERNAL_PULLUP);
WiFiServer server(WEB_SERVER_PORT);

volatile int  buttonCounter = 0;
volatile bool buttonDirection = false;   // false = right, true = left
volatile int8_t subSteps = 0;
volatile uint8_t prevState = 0;
int buttonCounterLast = 0;
int buttonPressCounter = 0;

// Lookup table for rotary encoder state transitions
// Index = (prevState << 2) | newState, state = (CLK << 1) | DT
// +1 = one quarter-step clockwise, -1 = counter-clockwise, 0 = invalid/bounce
static const int8_t ENC_TABLE[16] = {
     0, -1, +1,  0,
    +1,  0,  0, -1,
    -1,  0,  0, +1,
     0, +1, -1,  0
};

void IRAM_ATTR handleEncoderChange()
{
    uint8_t newState = (digitalRead(ENC_CLK_PIN) << 1) | digitalRead(ENC_DT_PIN);
    if (newState == prevState) return;

    int8_t step = ENC_TABLE[(prevState << 2) | newState];
    prevState = newState;
    if (step == 0)
        return;

    subSteps += step;

    // This is encoder dependent, change in "definitions.h" The one I have is 2 steps per detent, if set it to 4 you would need to move encoder 2 positions to get a count change
    if (subSteps >= ENC_STEPS)
    {
        subSteps = 0;
        buttonCounter+=1;
        buttonDirection = false;
    }

    else if (subSteps <= -ENC_STEPS)
    { 
        subSteps = 0;
        buttonCounter-=1;
        buttonDirection = true;
    }
}

void setup()
{
    Serial.begin(SERIAL_BAUD_RATE);

    //Setup rotary encoder
    buttonEncoder.setDebounceTime(BUTTON_DEBOUNCE_MS);
    pinMode(ENC_CLK_PIN, INPUT_PULLUP);
    pinMode(ENC_DT_PIN,  INPUT_PULLUP);
    prevState = (digitalRead(ENC_CLK_PIN) << 1) | digitalRead(ENC_DT_PIN);
    attachInterrupt(digitalPinToInterrupt(ENC_CLK_PIN), handleEncoderChange, CHANGE);
    attachInterrupt(digitalPinToInterrupt(ENC_DT_PIN),  handleEncoderChange, CHANGE);

    //Setup display
        //Don't have yet, will add later

    //Setup WiFi
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.print("Connecting to WiFi");
    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        Serial.print("...Connecting to ");
        Serial.println(WIFI_SSID);
    }
    
    Serial.println("Connected to WiFi");
    Serial.print("Board IP Address: ");
    Serial.println(WiFi.localIP());
    
    //Setup web server
    server.begin();
}

void handleWebClient()
{
    WiFiClient client = server.available();
    if (!client) return;

    // Read until the end of the HTTP request headers (blank line), with a timeout
    unsigned long start = millis();
    String line;
    while (client.connected() && millis() - start < 1000)
    {
        if (!client.available()) continue;
        char c = client.read();
        if (c == '\n')
        {
            if (line.length() == 0) break;   // blank line = end of headers
            line = "";
        }
        else if (c != '\r')
            line += c;
    }

    client.println("HTTP/1.1 200 OK");
    client.println("Content-Type: text/html");
    client.println("Connection: close");
    client.println();
    client.println("<!DOCTYPE html><html><head><meta http-equiv=\"refresh\" content=\"1\"></head><body>");
    client.print("<h1>buttonPressCounter: ");
    client.print(buttonPressCounter);
    client.println("</h1>");
    client.print("<h1>buttonCounter: ");
    client.print(buttonCounter);
    client.println("</h1>");
    client.println("</body></html>");
    client.stop();
}

void loop()
{
    handleWebClient();

    buttonEncoder.loop();

    if (buttonEncoder.isPressed())
    {
        buttonPressCounter++;
        Serial.print("Button Pressed: ");
        Serial.println(buttonPressCounter);
    }

    if (buttonEncoder.isReleased())
        Serial.println("Button Released");

    if (buttonCounter != buttonCounterLast)
    {
        Serial.print(buttonDirection ? "left " : "right ");
        Serial.print("Button Counter: ");
        Serial.println(buttonCounter);
        buttonCounterLast = buttonCounter;
    }
}