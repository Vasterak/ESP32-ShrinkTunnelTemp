#include "definitions.h"
#include <LiquidCrystal_I2C.h>
#include <ezButton.h>
#include <Adafruit_MAX31865.h>

unsigned long millisTimerRender = 0;
unsigned long millisTimerTempRead = 0;
constexpr unsigned long LCD_REFRESH_MS = 500;

ezButton BtnEncoder(ENC_SW_PIN, INTERNAL_PULLUP);
volatile int8_t btnSubSteps = 0; //volatile as this variables is used inside an interrupt, so compiler has to know about it.
volatile uint8_t btnPrevState = 0;
volatile int  btnCounter = 0;
int btnPressCounter = 0;
volatile bool buttonDirection = false;   // false = right, true = left

LiquidCrystal_I2C Lcd(LCD_I2C_ADDR, LCD_COLUMNS, LCD_ROWS); 

Adafruit_MAX31865 TempSensor = Adafruit_MAX31865(TEMP_CS, TEMP_MOSI, TEMP_MISO, TEMP_SCK);
bool tempLastErrorState = false;
int tempLimitTemperature = 180;
float temp = 0.0;
uint8_t tempFault = 0;

enum ScreenList {scrNone = -2, scrError = -1, scrMain = 0, scrChangeYN = 1, scrSetTemp = 2};
bool screenJustChanged = false;

ScreenList currentScreen, previousScreen;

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
    Lcd.clear();
    Lcd.print("CHYBA!        CHYBA!");
    Lcd.setCursor(0,1);
    Lcd.print("Teplotni senzor");
    Lcd.setCursor(0,2);
    Lcd.print("Kod chyby: 0x");
    Lcd.print(faultID, HEX);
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

// void lcd_print_only_temp_update(float currentTemp)
// {   
//     //avoiding the lcd.clear() as I dont need to update the whole screen.
//     Lcd.setCursor(13,0);
//     Lcd.print(currentTemp >= 100 ? "" : " ");  //to clear hanging characters as when temp drops from 100C to 99C the first '1' would bee still visible.
//     Lcd.print(currentTemp, 1);
// }

void lcd_print_main(float currentTemp, float maxTemp)
{
    Lcd.setCursor(0,1);
    Lcd.print("Teplota MAX: ");
    Lcd.print(maxTemp, 1);
    Lcd.setCursor(19,1);
    Lcd.print("C");

    // Lcd.setCursor(0,3);
    // Lcd.print("IP:");
    // Lcd.print("255.255.255.255");
}

void lcd_print_changeYN()
{
    Lcd.setCursor(0,1);
    Lcd.print("Chcec zmenit limit");
    Lcd.setCursor(0,2);
    Lcd.print("maximalni teploty?");
    Lcd.setCursor(5,3);
    Lcd.print("ANO");
    Lcd.setCursor(15,3);
    Lcd.print("NE");
}

void lcd_print_tempChange(int16_t newTempValue)
{
    Lcd.setCursor(0,2);
    Lcd.print("Max teplota: ");
    Lcd.print(newTempValue);

    if (newTempValue < 100)
    {
        Lcd.print(" C   ");
    }
    else
    {
        Lcd.print(" C  ");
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

                //TODO:
                //Set allowed MIN and MAX
                //save the value to EEPROM
                //Save new temp
                tempLimitTemperature = btnCounter;
            }
            break;

        default:
            break;
    }

    //Help with debaunce. So I can change the screen only after I released the button and pushed again later.
    if (BtnEncoder.isReleased())
    {
        screenJustChanged = false;
    }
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
            lcd_print_main(temp, tempLimitTemperature);
            break;

        case scrChangeYN:
            lcd_print_current_temp(temp);
            lcd_print_changeYN();
            break;

        case scrSetTemp:
            lcd_print_current_temp(temp);
            lcd_print_tempChange(btnCounter);
            break;

        default:
            break;
    }
}

//Partial redraw of the changing values only, called every LCD_REFRESH_MS.
void renderUpdate(float temp, uint8_t fault)
{
    switch (currentScreen)
    {
        case scrError:
            lcd_print_error(fault, temp);
            break;

        case scrMain:
            lcd_print_current_temp(temp);
            break;

        case scrChangeYN:
            lcd_print_current_temp(temp);
            Lcd.setCursor(0,3);
            Lcd.print(buttonDirection ? "_" : " ");
            Lcd.setCursor(19,3);
            Lcd.print(buttonDirection ? " " : "_");
            break;

        case scrSetTemp:
            lcd_print_current_temp(temp);
            lcd_print_tempChange(btnCounter);
            break;

        default:
            break;
    }
}

void render(float temp, uint8_t fault)
{
    //when screen has changed render changes immidiently do not wait for that 500ms period
    if (currentScreen != previousScreen)
    {
        renderFull(temp, fault);
        previousScreen = currentScreen;
        millisTimerRender = millis();
    }
    else if (currentScreen == scrChangeYN)
    {
        if (millis() - millisTimerRender >= 200)
        {
            renderUpdate(temp, fault);
            millisTimerRender = millis();
        }
    }
    else
    {
        if (millis() - millisTimerRender >= 500)
        {
            renderUpdate(temp, fault);
            millisTimerRender = millis();
        }
    }

}

void setup()
{
    Serial.begin(SERIAL_BAUD_RATE);

    BtnEncoder.setDebounceTime(ENC_DEBOUNCE_MS);
    pinMode(ENC_CLK_PIN, INPUT_PULLUP);
    pinMode(ENC_DT_PIN,  INPUT_PULLUP);
    btnPrevState = (digitalRead(ENC_CLK_PIN) << 1) | digitalRead(ENC_DT_PIN);
    attachInterrupt(digitalPinToInterrupt(ENC_CLK_PIN), handleEncoderChange, CHANGE);
    attachInterrupt(digitalPinToInterrupt(ENC_DT_PIN),  handleEncoderChange, CHANGE);

    Lcd.init();
    Lcd.backlight();

    TempSensor.begin(MAX31865_2WIRE);

    currentScreen = scrMain;
    previousScreen = scrNone;
}

void loop()
{
    BtnEncoder.loop();

    //Read sensor data
    if (millis() - millisTimerTempRead >= 500)
    {
        temp = TempSensor.temperature(TEMP_RNOMINAL, TEMP_RREF);
        tempFault = TempSensor.readFault();
        millisTimerTempRead = millis();
    }

    updateStateMachine(tempFault);
    render(temp, tempFault);
}
