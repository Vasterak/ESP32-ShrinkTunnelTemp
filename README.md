# Česky
## O projektu
Ve firmě máme smršťovací tunel Minipack-torre z konce 90. let a má pouze analogové nastavení teploty, kde ručička teploty na potenciometru termostatu je blbě čitelná a není možnost jak zjistit aktuální teplotu.

Tento projekt přidává druhý teplotní senzor dovnitř tunelu, který ukazuje na displeji aktuální teplotu v tunelu a také umožňuje nastavit teplotní limit, Jelikož na stávajícím termostatu jde nastavit teplota až klidně přes 200°C což je kvůli používané smršťovací fólii až nebezpečně vysoko.
Také přidává další ochranu, že pracuje v sérii se stávajícím termostatem, protože už se jednou stalo, že nefungoval úplně správně.
![Obrázek stroje](assets/images/machine_with_mod_img1.webp)
## Manuál
TODO
## Hardware
Mikrokontroler: [ESP32 DEVKITV1](https://oshwlab.com/juantony794/esp32)
Převodník: [LaskaKit MAX31865](https://github.com/LaskaKit/MAX31865_PT100x)
Termistor teploměr: [PT1000](https://www.laskakit.cz/potravinarsky-teplotni-senzor-pt1000-rovny--1-2m/)
Displej: [LCD Module 2004A s I2C]()
Enkodér: [Keyes KY-040 ](https://www.alldatasheet.com/datasheet-pdf/pdf/1648739/JOY-IT/KY-040.html)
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
## About project

## Hardware

## Schematics

## Software
### My code
### Used librabries

## Future plans with this project
