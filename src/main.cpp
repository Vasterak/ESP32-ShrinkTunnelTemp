#include "definitions.h"
#include <LiquidCrystal_I2C.h>
#include <ezButton.h>
#include <Adafruit_MAX31865.h>

unsigned long millisTimerLast = 0;

ezButton btn_encoder(ENC_SW_PIN, INTERNAL_PULLUP);
volatile int8_t btnSubSteps = 0; //volatile as this variables is used inside an interrupt, so compiler has to know about it.
volatile uint8_t btnPrevState = 0;
volatile int  btnCounter = 0;
int btnCounterLast = 0;
int btnPressCounter = 0;
volatile bool buttonDirection = false;   // false = right, true = left

LiquidCrystal_I2C lcd(LCD_I2C_ADDR, LCD_COLUMNS, LCD_ROWS); 

Adafruit_MAX31865 tempSensor = Adafruit_MAX31865(TEMP_CS, TEMP_MOSI, TEMP_MISO, TEMP_SCK);
bool tempLastErrorState = false;
uint16_t tempLimitTemperature = 180;

void IRAM_ATTR handleEncoderChange()
{
    uint8_t newState = (digitalRead(ENC_CLK_PIN) << 1) | digitalRead(ENC_DT_PIN);
    if (newState == btnPrevState)
        return;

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

void lcd_print_error(uint8_t faultID, float currentTemp)
{
    lcd.clear();
    lcd.print("CHYBA!        CHYBA!");
    lcd.setCursor(0,1);
    lcd.print("Teplotni senzor");
    lcd.setCursor(0,2);
    lcd.print("Kod chyby: 0x");
    lcd.print(faultID, HEX);
    lcd.setCursor(0,3);
    lcd.print("Temp sensor: ");
    lcd.print(currentTemp,1);
    lcd.setCursor(19,3);
    lcd.print("C");
}

void lcd_print_initial(float currentTemp, float maxTemp)
{
    lcd.setCursor(0,0);

    lcd.print(currentTemp >= 100 ? "Teplota TED: " : "Teplota TED:  ");

    lcd.print(currentTemp, 1);
    lcd.setCursor(19,0);
    lcd.print("C");

    lcd.setCursor(0,1);
    lcd.print("Teplota MAX: ");
    lcd.print(maxTemp, 1);
    lcd.setCursor(19,1);
    lcd.print("C");

    lcd.setCursor(0,3);
    lcd.print("IP:");
    lcd.print("255.255.255.255");
}

//avoiding the lcd.clear() as I dont need to update the whole screen.
void lcd_print_update1(float currentTemp)
{
    lcd.setCursor(13,0);
    lcd.print(currentTemp >= 100 ? "" : " ");  //to clear hanging characters as when temp drops from 100C to 99C the first '1' would bee still visible.
    lcd.print(currentTemp, 1);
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

    // lcd.setCursor(0,0);
    // lcd.print("Temp:");
    // lcd.setCursor(0,1);
    // lcd.print("Pressed:");   
    // lcd.setCursor(0,2);
    // lcd.print("Rotation count:");

    lcd_print_initial(tempSensor.temperature(TEMP_RNOMINAL, TEMP_RREF), tempLimitTemperature);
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
        Serial.print(buttonDirection ? "left " : "right ");
        Serial.print("Button Counter: ");
        Serial.println(btnCounter);
        btnCounterLast = btnCounter;

    }

    if (millis() - millisTimerLast >= 1000)
    {
        millisTimerLast = millis();
        
        float temp = tempSensor.temperature(TEMP_RNOMINAL, TEMP_RREF);

        uint8_t fault = tempSensor.readFault();
        if (fault)
        {
            Serial.print("Fault 0x"); Serial.println(fault, HEX);
            tempSensor.clearFault();
            tempLastErrorState = true;
            lcd_print_error(fault, temp);
        }
        else if (!fault && tempLastErrorState)
        {
            lcd.clear();
            tempLastErrorState = false;
        }
        else
        {
            lcd_print_initial(temp, tempLimitTemperature);
            lcd_print_update1(temp);
        }
    }    
}


