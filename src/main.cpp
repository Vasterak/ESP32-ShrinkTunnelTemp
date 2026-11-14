#include "definitions.h"
#include <LiquidCrystal_I2C.h>
#include <ezButton.h>
#include <Adafruit_MAX31865.h>

ezButton btn_encoder(ENC_SW_PIN, INTERNAL_PULLUP);
volatile int8_t btnSubSteps = 0;
volatile uint8_t btnPrevState = 0;
volatile int  btnCounter = 0;
int btnCounterLast = 0;
int btnPressCounter = 0;
volatile bool buttonDirection = false;   // false = right, true = left

LiquidCrystal_I2C lcd(LCD_I2C_ADDR, LCD_COLUMNS, LCD_ROWS); 

Adafruit_MAX31865 tempSensor = Adafruit_MAX31865(TEMP_CS, TEMP_MOSI, TEMP_MISO, TEMP_SCK);


void IRAM_ATTR handleEncoderChange()
{
    uint8_t newState = (digitalRead(ENC_CLK_PIN) << 1) | digitalRead(ENC_DT_PIN);
    if (newState == btnPrevState) return;

    int8_t step = ENC_TABLE[(btnPrevState << 2) | newState];
    btnPrevState = newState;
    if (step == 0)
        return;

    btnSubSteps += step;

    // This is encoder dependent, change in "definitions.h" The one I have is 2 steps per detent,
    //if set it to 4 you would need to move encoder 2 positions to get a count change.
    if (btnSubSteps >= ENC_STEPS)
    {
        btnSubSteps = 0;
        btnCounter+=1;
        buttonDirection = false;
    }

    else if (btnSubSteps <= -ENC_STEPS)
    { 
        btnSubSteps = 0;
        btnCounter-=1;
        buttonDirection = true;
    }
}


void setup()
{
    Serial.begin(SERIAL_BAUD_RATE);

    btn_encoder.setDebounceTime(ENC_DEBOUNCE_MS);
    pinMode(ENC_CLK_PIN, INPUT_PULLUP);
    pinMode(ENC_DT_PIN,  INPUT_PULLUP);
    btnPrevState = (digitalRead(ENC_CLK_PIN) << 1) | digitalRead(ENC_DT_PIN);
    attachInterrupt(digitalPinToInterrupt(ENC_CLK_PIN), handleEncoderChange, CHANGE);
    attachInterrupt(digitalPinToInterrupt(ENC_DT_PIN),  handleEncoderChange, CHANGE);

    lcd.init();
    lcd.backlight();

    tempSensor.begin(MAX31865_2WIRE);

    lcd.setCursor(0,0);
    lcd.print("Temperature:");   
}

void loop()
{
    btn_encoder.loop();

    if (btn_encoder.isPressed())
    {
        btnPressCounter++;
        Serial.print("Button Pressed: ");
        Serial.println(btnPressCounter);
    }

    if (btn_encoder.isReleased())
        Serial.println("Button Released");

    if (btnCounter != btnCounterLast)
    {
        uint16_t rtd = tempSensor.readRTD();
        Serial.print(buttonDirection ? "left " : "right ");
        Serial.print("Button Counter: ");
        Serial.println(btnCounter);
        btnCounterLast = btnCounter;

        Serial.print("RTD value: "); Serial.println(rtd);
        float ratio = rtd;
        ratio /= 32768;
        Serial.print("Ratio = "); Serial.println(ratio,8);
        Serial.print("Resistance = "); Serial.println(TEMP_RREF*ratio,8);
        Serial.print("Temperature = "); Serial.println(tempSensor.temperature(TEMP_RNOMINAL, TEMP_RREF));
        lcd.setCursor(14,0);
        lcd.print(tempSensor.temperature(TEMP_RNOMINAL, TEMP_RREF));

        // Check and print any faults
        uint8_t fault = tempSensor.readFault();
        if (fault)
        {
            Serial.println("Mas spravne zapojeny senzor? Mas spravne zvoleny typ senzoru - PT100/PT100? Nebo spatne nastavene propojky?");
            Serial.print("Fault 0x"); Serial.println(fault, HEX);

            if (fault & MAX31865_FAULT_HIGHTHRESH)
            {
                Serial.println("RTD High Threshold"); 
            }

            if (fault & MAX31865_FAULT_LOWTHRESH)
            {
                Serial.println("RTD Low Threshold"); 
            }

            if (fault & MAX31865_FAULT_REFINLOW)
            {
                Serial.println("REFIN- > 0.85 x Bias"); 
            }

            if (fault & MAX31865_FAULT_REFINHIGH)
            {
                Serial.println("REFIN- < 0.85 x Bias - FORCE- open"); 
            }

            if (fault & MAX31865_FAULT_RTDINLOW)
            {
                Serial.println("RTDIN- < 0.85 x Bias - FORCE- open - "); 
            }

            if (fault & MAX31865_FAULT_OVUV)
            {
                Serial.println("Under/Over voltage"); 
            }
            tempSensor.clearFault();
        }
        Serial.println();
    }


    //LCD test
    // for (int i = 0; i < 4; i++)
    // {
    //     for (int j = 0; j < 20; j++)
    //     {
    //         lcd.setCursor(j, i);
    //         lcd.print("A");
    //         delay(100);
    //         lcd.setCursor(j, i);
    //         delay(100);
    //     }
    // }

    // lcd.clear();
    // Serial.println("repeat");



    
}


