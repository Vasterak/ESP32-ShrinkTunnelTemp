# Česky
## O projektu
Ve firmě máme smršťovací tunel Minipack-torre z konce 90. let a má pouze analogové nastavení teploty, kde ručička teploty na potenciometru termostatu je blbě čitelná a není možnost jak zjistit aktuální teplotu.

Tento projekt přidává druhý teplotní senzor dovnitř tunelu, který ukazuje na displeji aktuální teplotu v tunelu a také umožňuje nastavit teplotní limit, Jelikož na stávajícím termostatu jde nastavit teplota až klidně přes 200°C což je kvůli používané smršťovací fólii až nebezpečně vysoko.
Také přidává další ochranu, že pracuje v sérii se stávajícím termostatem, protože už se jednou stalo, že nefungoval úplně správně.

Tento mini projekt, je stále ve fázi WIP (rozpracováno)

![Obrázek stroje](assets/images/machine_with_mod_img1.webp)
## Manuál
TODO
## Hardware
Mikrokontroler: [ESP32 DEVKITV1](https://oshwlab.com/juantony794/esp32)
Převodník: [LaskaKit MAX31865](https://github.com/LaskaKit/MAX31865_PT100x)
Termistor teploměr: [PT1000](https://www.laskakit.cz/potravinarsky-teplotni-senzor-pt1000-rovny--1-2m/)
Displej: [LCD Module 2004A s I2C](https://www.laskakit.cz/20x4-lcd-displej-2004-modry-i2c-prevodnik/)
Enkodér: [Keyes KY-040](https://www.alldatasheet.com/datasheet-pdf/pdf/1648739/JOY-IT/KY-040.html)
Izolované relé: [SRD-05VDC-SL-C](https://www.laskakit.cz/1-kanal-5v-rele-modul-s-optickym-oddelenim--high-low-level--250vac-10a/)
Zdroj: [230V na 5V 2A](https://www.laskakit.cz/ac-dc-izolovany-zdroj-dk112-5v-2a)
## Schémata
### Původní schéma
Vytvořenou mnou pomocí "reverse engineering". Vytvořit schéma nebylo složité, naštšstí je stroj staršího typu a neobsahuje mnoho součástek [Schéma zapojení](assets/schematics/schematic_machine_original.pdf)
### Nové schéma po vylepšení
[Schéma po vylepšení](assets/schematics/schematic_machine_modified.pdf)


## Software
### Můj kód
[Zdrojový kód](src/main.cpp)
### Použité knihovny
RTD MAX31865 [Adafruit_MAX31865](https://github.com/adafruit/Adafruit_MAX31865)
I2C Displej [LiquidCrystal_I2C.h](https://github.com/arduino-libraries/LiquidCrystal)
Tlačitko rotační enkodér [ezButton.h](https://github.com/ArduinoGetStarted/button)
EEPROM [EEPROM.h](https://docs.arduino.cc/learn/built-in-libraries/eeprom/)

## Plány do budoucna
Přidat dálkový odečet teploty, tak aby bylo možné zaznamenávat historii teploty.

## Vypozorované problémy
Nečekal jsem, že frekvenční měnič dopravníku bude způsobovat až tak silné rušení. Na vodičích ze zdroje až cestou do ESP32 se indukuje docela silné rušení. Neočekával jsem, že to bude až takový problém když ESP32 deska a většina cesty vodičů se nachází na vnější straně stroje, tedy je schovaná za 1-2mm plechu.
![Obrázek EMI rušení](assets/images/Osciloscope_EMI_from_VFD_img1.webp)
Vpp dosahuje až 50V vůči zemi. Myslet na to, že ESP32 a i napájení 230V ve stroji je galvanicky oddělené od země.

# English
## About the project
Our company has a Minipack-Torre shrink tunnel from the late 1990s. It only has an analog temperature setting. The needle on the thermostat potentiometer is hard to read, and there is no way to find out the current temperature.

This project adds a second temperature sensor inside the tunnel. A display shows the current temperature in the tunnel, and you can also set a temperature limit. The existing thermostat can be set to well over 200°C, which is dangerously high for the shrink film we use.
It also adds an extra layer of protection: it works in series with the existing thermostat, because that thermostat has already malfunctioned once.
![Image of the machine](assets/images/machine_with_mod_img1.webp)
## Manual
TODO
## Hardware
Microcontroller: [ESP32 DEVKITV1](https://oshwlab.com/juantony794/esp32)
Converter: [LaskaKit MAX31865](https://github.com/LaskaKit/MAX31865_PT100x)
Thermistor thermometer: [PT1000](https://www.laskakit.cz/potravinarsky-teplotni-senzor-pt1000-rovny--1-2m/)
Display: [LCD Module 2004A with I2C](https://www.laskakit.cz/en/20x4-lcd-displej-2004-modry-i2c-prevodnik/)
Encoder: [Keyes KY-040](https://www.alldatasheet.com/datasheet-pdf/pdf/1648739/JOY-IT/KY-040.html)
Isolated relay: [SRD-05VDC-SL-C](https://www.laskakit.cz/en/1-kanal-5v-rele-modul-s-optickym-oddelenim--high-low-level--250vac-10a/)
Power supply: [230V to 5V 2A](https://www.laskakit.cz/ac-dc-izolovany-zdroj-dk112-5v-2a)
## Schematics
### Original schematic
Created by me through reverse engineering. Drawing the schematic wasn't difficult: luckily the machine is an older model and doesn't contain many components. [Wiring diagram](assets/schematics/schematic_machine_original.pdf)
### New schematic after the modification
[Schematic after the modification](assets/schematics/schematic_machine_modified.pdf)

## Software
### My code
[Source code](src/main.cpp)
### Used libraries
RTD MAX31865 [Adafruit_MAX31865](https://github.com/adafruit/Adafruit_MAX31865)
I2C display [LiquidCrystal_I2C.h](https://github.com/arduino-libraries/LiquidCrystal)
Rotary encoder button [ezButton.h](https://github.com/ArduinoGetStarted/button)
EEPROM [EEPROM.h](https://docs.arduino.cc/learn/built-in-libraries/eeprom/)

## Future plans
Add remote temperature readout so the temperature history can be logged and viewed remotly.

## Observed issues
I didn't expect the conveyor's variable frequency drive (VFD) to cause such strong interference. Quite strong noise is induced on the wires from the power supply all the way to the ESP32. I didn't expect it to be such a problem, since the ESP32 board and most of the wiring are on the outside of the machine, behind 1–2 mm of sheet metal.
![Image of EMI interference](assets/images/Osciloscope_EMI_from_VFD_img1.webp)
Vpp reaches up to 50 V relative to ground. Keep in mind that the ESP32 and the 230V supply in the machine are galvanically isolated from ground.
