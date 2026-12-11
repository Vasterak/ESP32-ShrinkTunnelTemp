#include "definitions.h"
#include <LiquidCrystal_I2C.h>
#include <ezButton.h>
#include <Adafruit_MAX31865.h>
#include <EEPROM.h>

unsigned long millisTimerRender = 0;
unsigned long millisTimerTempRead = 0;

ezButton BtnEncoder(ENC_SW_PIN, INTERNAL_PULLUP);
volatile int8_t btnSubSteps = 0; //volatile as this variables is used inside an interrupt, so compiler has to know about it.
volatile uint8_t btnPrevState = 0;
volatile int btnCounter = 0;
volatile bool buttonDirection = false;   // false = right, true = left

LiquidCrystal_I2C Lcd(LCD_I2C_ADDR, LCD_COLUMNS, LCD_ROWS); 

Adafruit_MAX31865 TempSensor = Adafruit_MAX31865(TEMP_CS, TEMP_MOSI, TEMP_MISO, TEMP_SCK);
bool tempLastErrorState = false;
bool tempOverTempLimit = false;
bool tempOverTempLimitPrev = false;
int tempLimit = TEMP_LIMIT_DEFAULT;
float tempCurrent = 0.0;
uint8_t tempFaultCode = 0;

enum ScreenList {scrNone = -2, scrError = -1, scrMain = 0, scrChangeYN = 1, scrSetTemp = 2, scrOverTemp = 3};
ScreenList currentScreen, previousScreen;
bool screenJustChanged = false;

//Used for screen parts that waits for user input to blink.
bool scrIsBlink = false;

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

void lcd_print_sensor_fail()
{
    Lcd.clear();
    Lcd.print("CHYBA!        CHYBA!");
    Lcd.setCursor(0,1);
    Lcd.print("Senzor nekomunikuje!");
    Lcd.setCursor(0,2);
    Lcd.print("! Nelze merit !");
    Lcd.setCursor(0,3);
    Lcd.print("Zkus VYP/ZAP stroj.");
}

void lcd_print_error(uint8_t fault, float currentTemp)
{
    Lcd.clear();
    Lcd.print("CHYBA!        CHYBA!");
    Lcd.setCursor(0,1);
    Lcd.print("Teplotni senzor");
    Lcd.setCursor(0,2);
    Lcd.print("Kod chyby: 0x");
    Lcd.print(fault, HEX);
    Lcd.setCursor(0,3);
    Lcd.print("Temp sensor: ");
    Lcd.print(currentTemp,1);
    Lcd.setCursor(19,3);
    Lcd.print("C");
}

//This is treated as separated screen as this is shown on all screens regardless the content!
void lcd_print_current_temp(float currentTemp)
{
    Lcd.setCursor(0,0);
    Lcd.print(currentTemp >= 100 ? "Teplota TED: " : "Teplota TED:  ");
    Lcd.print(currentTemp, 1);
    Lcd.setCursor(19,0);
    Lcd.print("C");
}

void lcd_print_main(float maxTemp)
{
    Lcd.setCursor(0,1);
    Lcd.print(maxTemp >= 100 ? "Teplota MAX: " : "Teplota MAX:  ");
    Lcd.print(maxTemp, 1);
    Lcd.setCursor(19,1);
    Lcd.print("C");

    // Lcd.setCursor(0,3);
    // Lcd.print("IP:");
    // Lcd.print("255.255.255.255");
}

void lcd_print_changeYN()
{
    // Lcd.setCursor(0,1);
    // Lcd.print("Chcec zmenit limit");
    Lcd.setCursor(0,2);
    Lcd.print("Zmenit MAX teplotu?");
    Lcd.setCursor(2,3);
    Lcd.print("ANO");
    Lcd.setCursor(16,3);
    Lcd.print("NE");
}

void lcd_print_tempChange(int16_t newTempValue)
{
    Lcd.setCursor(0,2);
    Lcd.print("Max teplota: ");

    if (scrIsBlink)
    {
        Lcd.print(newTempValue);
        (newTempValue < 100) ? Lcd.print(" C   ") : Lcd.print(" C  ");
        scrIsBlink = false;
    }
    else
    {
        Lcd.setCursor(12, 2);
        Lcd.print("        ");
        scrIsBlink = true;
    }
}

void lcd_print_overTemp()
{
    if (scrIsBlink)
    {
        Lcd.setCursor(0, 1);
        Lcd.print("Teplota pres LIMIT!");
        Lcd.setCursor(0, 2);
        Lcd.print("Limit je: ");
        Lcd.print(tempLimit);
        Lcd.print(" C");
        Lcd.setCursor(0, 3);
        Lcd.print("Cekam na ochlazeni!");
        scrIsBlink = false;
    }
    else
    {
        for (size_t i = 1; i < 4; i++)
        {
            Lcd.setCursor(0, i);
            Lcd.print("                    ");
        }
        
        scrIsBlink = true;
    }
}

void updateStateMachine(uint8_t fault)
{
    //Needs to run always first to check if temperature sensor is communicating properly
    if (fault)
    {
        currentScreen = scrError;
        TempSensor.clearFault(); //try to clear it.
        tempLastErrorState = true;
    }
    else if (!fault && tempLastErrorState)
    {
        tempLastErrorState = false;
        currentScreen = scrMain;
    }

    if (!fault && tempOverTempLimit)
    {
        tempOverTempLimitPrev = true;
        currentScreen = scrOverTemp;
    }
    else if (!tempOverTempLimit && tempOverTempLimitPrev)
    {
        tempOverTempLimitPrev = false;
        currentScreen = scrMain;
    }
    

    //scrError does not need a state in the switch as it cannot be evoked by the user not can the error screen be left when it is in error state.
    switch (currentScreen)
    {
        case scrMain:
            if (BtnEncoder.isPressed() && !screenJustChanged)
            {
                screenJustChanged = true;
                currentScreen = scrChangeYN;
            }
            break;

        case scrChangeYN:
            if (BtnEncoder.isPressed() && !screenJustChanged)
            {
                screenJustChanged = true;
                currentScreen = buttonDirection ? scrSetTemp : scrMain;
            }
            break;

        case scrSetTemp:
            if (BtnEncoder.isPressed() && !screenJustChanged)
            {
                screenJustChanged = true;
                currentScreen = scrMain;

                //Setting new MAX temp
                if (btnCounter)
                {
                    tempLimit = btnCounter;

                    //read the temperature value stored in EEPROM and only write to EEPROM if it actually changed to avoid write wear.
                    int lastTemp;
                    EEPROM.get(EEPROM_ADDRESS_START, lastTemp);
                    if (lastTemp != tempLimit)
                    {
                        Serial.println("Nova hodnota teploty zapsana.");
                        EEPROM.put(EEPROM_ADDRESS_START, tempLimit);
                        EEPROM.commit();
                    }
                    else
                    {
                        Serial.println("Teplotni limit nebyl zmenen.");
                    }
                }
            }
            break;

        default:
            break;
    }

    //Help with debaunce. So I can change the screen only after I released the button and pushed again later.
    if (BtnEncoder.isReleased())
        screenJustChanged = false;
}

//Full redraw, called once when the screen changes.
void renderFull(float temp, uint8_t fault)
{
    Lcd.clear();
    switch (currentScreen)
    {
        case scrError:
            lcd_print_error(fault, temp);
            break;

        case scrMain: 
            lcd_print_current_temp(temp);
            lcd_print_main(tempLimit);
            break;

        case scrChangeYN:
            lcd_print_current_temp(temp);
            lcd_print_changeYN();
            break;

        case scrSetTemp:
            btnCounter = tempLimit; //Counter set to last previous MAX temp, so user does not need to go from 0.
            lcd_print_current_temp(temp);
            lcd_print_tempChange(btnCounter);
            break;

        case scrOverTemp:
            lcd_print_current_temp(temp);
            lcd_print_overTemp();
            break;

        default:
            break;
    }
}

//Partial redraw of the changing values only, called every TIME_SENSOR_READ.
void renderUpdate(float temp, uint8_t faultCode)
{
    switch (currentScreen)
    {
        case scrError:
            if (previousScreen != currentScreen)
                lcd_print_error(faultCode, temp);
            break;

        case scrMain:
            lcd_print_current_temp(temp);
            break;

        case scrChangeYN:
            lcd_print_current_temp(temp);

            if (buttonDirection)
            {
                // ANO
                if (scrIsBlink) // Very space efficient code :)
                {
                    Lcd.setCursor(0, 3);
                    Lcd.print("  ");
                    Lcd.setCursor(5, 3);
                    Lcd.print("  ");
                    scrIsBlink = false;
                }
                else
                {
                    Lcd.setCursor(0, 3);
                    Lcd.print("--");
                    Lcd.setCursor(5, 3);
                    Lcd.print("--");
                    scrIsBlink = true;
                }

                // NE
                Lcd.setCursor(14,3);
                Lcd.print("  ");
                Lcd.setCursor(18,3);
                Lcd.print("  ");
            }
            else
            {
                // NE
                if (scrIsBlink)
                {
                    Lcd.setCursor(14, 3);
                    Lcd.print("  ");
                    Lcd.setCursor(18, 3);
                    Lcd.print("  ");
                    scrIsBlink = false;
                }
                else
                {
                    Lcd.setCursor(14, 3);
                    Lcd.print("--");
                    Lcd.setCursor(18, 3);
                    Lcd.print("--");
                    scrIsBlink = true;
                }

                // ANO
                Lcd.setCursor(0,3);
                Lcd.print("  ");
                Lcd.setCursor(5,3);
                Lcd.print("  ");
            }
            break;

        case scrSetTemp:

            lcd_print_current_temp(temp);

            if (btnCounter < TEMP_LIMIT_MIN)
                btnCounter = TEMP_LIMIT_MIN;

            else if (btnCounter > TEMP_LIMIT_MAX)
                btnCounter = TEMP_LIMIT_MAX;

            //There is a possibility that the value does not match exacly when printing as it is volatile so it can pass the condition but while printing it it can be already a different value.
            lcd_print_tempChange(btnCounter);
            break;

        case scrOverTemp:
            lcd_print_current_temp(temp);
            lcd_print_overTemp();
            break;

        default:
            break;
    }
}

void render(float temp, uint8_t faultCode)
{
    //when screen has changed render changes immidiently do not wait for that 500ms period
    if (currentScreen != previousScreen)
    {
        renderFull(temp, faultCode);
        previousScreen = currentScreen;
        millisTimerRender = millis();
    }
    else
    {
        if (millis() - millisTimerRender >= TIME_SCR_UPDATE)
        {
            renderUpdate(temp, faultCode);
            millisTimerRender = millis();
        }
    }
}

void setup()
{
    Serial.begin(SERIAL_BAUD_RATE);

    //Set the relay control pin at the beginning, to make sure it stays LOW so the relay won't activate.
    pinMode(RELAY_OUT_PIN, OUTPUT);
    digitalWrite(RELAY_OUT_PIN, LOW);

    //Init 4 bytes in EEPROM
    EEPROM.begin(EEPROM_ADDRESS_SIZE);
    EEPROM.get(EEPROM_ADDRESS_START, tempLimit); 

    if (tempLimit < TEMP_LIMIT_MIN || tempLimit > TEMP_LIMIT_MAX)
    {
        tempLimit = TEMP_LIMIT_DEFAULT;
    }

    BtnEncoder.setDebounceTime(ENC_DEBOUNCE_MS);
    pinMode(ENC_CLK_PIN, INPUT_PULLUP);
    pinMode(ENC_DT_PIN,  INPUT_PULLUP);
    btnPrevState = (digitalRead(ENC_CLK_PIN) << 1) | digitalRead(ENC_DT_PIN);
    attachInterrupt(digitalPinToInterrupt(ENC_CLK_PIN), handleEncoderChange, CHANGE);
    attachInterrupt(digitalPinToInterrupt(ENC_DT_PIN),  handleEncoderChange, CHANGE);

    Lcd.init();
    Lcd.backlight();

    //TempSensor.begin(MAX31865_2WIRE);
    if (!TempSensor.begin(MAX31865_2WIRE))
    {
        Serial.println("MAX31865 not found - check wiring and 3.3 V supply");
        lcd_print_sensor_fail();

        while (true)
        {
            delay(10);
        }
    }

    TempSensor.enable50Hz(true);

    //Enable relay when the temp sensor after a proper communication with temp sensor.
    digitalWrite(RELAY_OUT_PIN, HIGH);

    currentScreen = scrMain;
    previousScreen = scrNone;
}

void loop()
{
    BtnEncoder.loop();

    //Read sensor data
    if (millis() - millisTimerTempRead >= TIME_SENSOR_READ)
    {
        tempCurrent = TempSensor.temperature(TEMP_RNOMINAL, TEMP_RREF);
        tempFaultCode = TempSensor.readFault(MAX31865_FAULT_NONE);

        if (tempCurrent > (tempLimit + TEMP_LIMIT_TOLERANCE))
        {
            digitalWrite(RELAY_OUT_PIN, LOW); //relay activated by HIGH. Applicable for used relay in this project. Checkout README -> Hardware.
            tempOverTempLimit = true;
            Serial.println("Moc vysoka teplota!");
        }

        // set "tempOverTempLimit" to FALSE only after it drops below tempLimit with TEMP_LIMIT_TOLERANCE also.
        else if (tempCurrent < (tempLimit - (TEMP_LIMIT_TOLERANCE / 2)) && tempOverTempLimit)
        {
            digitalWrite(RELAY_OUT_PIN, HIGH);
            tempOverTempLimit = false;
            Serial.println("Teplota je uz ok.");
        }

        // if (tempFaultCode)
        // {
        //     Serial.print("Fault 0x"); Serial.println(tempFaultCode, HEX);
        //     if (tempFaultCode & MAX31865_FAULT_HIGHTHRESH) Serial.println("RTD High Threshold");
        //     if (tempFaultCode & MAX31865_FAULT_LOWTHRESH)  Serial.println("RTD Low Threshold");
        //     if (tempFaultCode & MAX31865_FAULT_REFINLOW)   Serial.println("REFIN- > 0.85 x Bias");
        //     if (tempFaultCode & MAX31865_FAULT_REFINHIGH)  Serial.println("REFIN- < 0.85 x Bias - FORCE- open");
        //     if (tempFaultCode & MAX31865_FAULT_RTDINLOW)   Serial.println("RTDIN- < 0.85 x Bias - FORCE- open");
        //     if (tempFaultCode & MAX31865_FAULT_OVUV)       Serial.println("Under/Over voltage");
        // }

        millisTimerTempRead = millis();
    }

    updateStateMachine(tempFaultCode);
    render(tempCurrent, tempFaultCode);
}
