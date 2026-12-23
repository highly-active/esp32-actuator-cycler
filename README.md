# esp32-actuator-cycler

ESP32-sketch voor de praalwagen van **C.V. De Gabbepappers**. Hij stuurt vier 12 V lineaire actuatoren (VEVOR OK648) elk via een eigen paar relais aan en laat elke actuator eindeloos op en neer gaan. Het ingebouwde OLED-scherm toont de stand van alle vier, en met je telefoon kun je elke actuator los aan- of uitzetten.

- **150-1** en **150-2:** 150 mm
- **300-1** en **300-2:** 300 mm

Elke actuator heeft een eigen cyclus: OMHOOG, pauze, OMLAAG, pauze, opnieuw.

## Functies

- Vier onafhankelijke actuatoren, elk met een eigen bewegingstijd en pauze
- Elke beweging loopt tot de eindstop, zodat actuatoren met dezelfde instellingen gelijk blijven lopen
- De 300 mm-actuatoren starten 1 s na de 150 mm-actuatoren, zodat niet alle vier tegelijk hun startstroom trekken
- **Bediening met de telefoon via wifi** (zie hieronder): per actuator aan/uit, "Alles aan" en een noodstop
- OLED-scherm (SSD1306, 128x64):
  - gele band: aantal cycli per actuator (`12/12/3/3`) en het aantal verbonden telefoons (`WiFi 1`)
  - blauwe deel: per actuator een regel met OMHOOG / OMLAAG / PAUZE / UIT, een pijltje, de resterende seconden en een dunne voortgangsbalk
- Alle relais staan uit bij het opstarten

## Bediening met de telefoon

De ESP32 maakt zijn eigen wifi-netwerk. Er is geen internet of router nodig, dus het werkt ook gewoon op straat.

1. Zet de wagen aan.
2. Verbind je telefoon met het wifi-netwerk **Gabbepappers-Wagen** (wachtwoord: `gabbepap`).
3. Open in de browser **http://192.168.4.1**.

Op de pagina zie je per actuator de stand, een voortgangsbalk en het aantal cycli, en kun je:

| Knop | Wat er gebeurt |
|------|----------------|
| Actuator aan/uit | Uitzetten maakt de huidige beweging eerst af en stopt dan. Weer aanzetten gaat verder met de volgende beweging. |
| Alles aan | Zet alle actuatoren aan. |
| NOODSTOP | Zet alle relais meteen uit, midden in een beweging. Na het weer aanzetten gaat elke actuator eerst OMLAAG, zodat ze weer gelijk lopen. |

Goed om te weten:

- Je telefoon kan melden dat het netwerk "geen internet" heeft. Kies dan om toch verbonden te blijven.
- Het bereik is ongeveer 10-30 m, minder door mensen en metaal heen.
- Valt de telefoon weg, dan gaat de wagen gewoon door met wat hij aan het doen was.
- Bij het aanzetten van de wagen starten alle actuatoren vanzelf (`START_AAN = true`). Zet dit op `false` als ze moeten wachten tot je ze met de telefoon aanzet.
- **Verander het wachtwoord** in `WIFI_WACHTWOORD` voor de optocht. Deze repository is openbaar, dus iedereen kan het standaardwachtwoord lezen.

## Hardware

| Onderdeel | Opmerkingen |
|-----------|-------------|
| ESP32 met ingebouwd 0,96" OLED (Ideaspark) | SDA = GPIO 21, SCL = GPIO 22, adres 0x3C |
| 2x VEVOR OK648 150 mm | 150-1 en 150-2, 12 V DC |
| 2x VEVOR OK648 300 mm | 300-1 en 300-2, 12 V DC |
| 8x 5 V relaismodule, 1 kanaal (30 A) | per actuator een OMHOOG- en een OMLAAG-relais |
| LM2596 of MP1584 step-down converter | 12 V naar 5 V voor de ESP32 en de relaisspoelen |
| 12 V voeding | moet alle vier de actuatoren aankunnen, met zekering of beveiliging |

## Relaispinnen

| Relais | Actuator | Functie | ESP32-pin | COM gaat naar |
|--------|----------|---------|-----------|---------------|
| Relais 1 | 150-1 (150 mm) | OMHOOG | **GPIO 32** | **rode** draad van 150-1 |
| Relais 2 | 150-1 (150 mm) | OMLAAG | **GPIO 33** | **zwarte** draad van 150-1 |
| Relais 3 | 150-2 (150 mm) | OMHOOG | **GPIO 27** | **rode** draad van 150-2 |
| Relais 4 | 150-2 (150 mm) | OMLAAG | **GPIO 13** | **zwarte** draad van 150-2 |
| Relais 5 | 300-1 (300 mm) | OMHOOG | **GPIO 25** | **rode** draad van 300-1 |
| Relais 6 | 300-1 (300 mm) | OMLAAG | **GPIO 26** | **zwarte** draad van 300-1 |
| Relais 7 | 300-2 (300 mm) | OMHOOG | **GPIO 18** | **rode** draad van 300-2 |
| Relais 8 | 300-2 (300 mm) | OMLAAG | **GPIO 19** | **zwarte** draad van 300-2 |

Alle acht de relais: **NO** naar 12 V +, **NC** naar 12 V -, triggerjumper op **L**.

GPIO 32/33 en 25/26 zijn dezelfde pinnen als in de versie met twee groepen. GPIO 0, 2, 5, 12 en 15 (opstartpinnen), 6-11 (flash), 14 (geeft pulsen bij het opstarten), 21/22 (OLED) en 34-39 (alleen ingang) worden bewust niet gebruikt.

## Aansluiten

**Stuurkant (5 V uit de step-down converter)**

- 12 V + en - naar de ingang van de converter (IN+ en IN-)
- Converter OUT+ naar ESP32 `VIN` en `DC+` van alle acht de relais
- Converter OUT- naar ESP32 `GND` en `DC-` van alle acht de relais
- `IN` van elk relais naar zijn ESP32-pin uit de tabel hierboven

De converter scheidt ingang en uitgang niet, dus de massa van 12 V en 5 V is al met elkaar verbonden.

### 12 V-kant (actuatoren)

De actuatoren krijgen 12 V rechtstreeks van de voeding via de relaiscontacten, nooit via de converter. Elk relaismodule heeft drie contacten: **COM**, **NO** (normaal open) en **NC** (normaal gesloten). Per actuator keren twee relais de polariteit om, op dezelfde manier aangesloten:

| Relais | COM | NO | NC |
|--------|-----|----|----|
| OMHOOG-relais (1, 3, 5 of 7) | **rode** draad van de actuator | 12 V + | 12 V - |
| OMLAAG-relais (2, 4, 6 of 8) | **zwarte** draad van de actuator | 12 V + | 12 V - |

Zo werkt het (per actuator):

- Beide relais uit: beide draden op 12 V -, de actuator staat stil.
- OMHOOG-relais aan: rood = 12 V +, zwart = 12 V -, de actuator schuift uit.
- OMLAAG-relais aan: zwart = 12 V +, rood = 12 V -, de actuator schuift in.
- De sketch zet nooit beide relais van een actuator tegelijk aan. Met deze bedrading zou dat 12 V + op beide draden zetten (geen spanning over de actuator, die staat dan gewoon stil), en de pauze tussen bewegingen houdt beide relais toch al uit.

Stappen:

1. Zet alles uit voordat je gaat bedraden.
2. Rood van elke actuator naar COM van zijn eigen OMHOOG-relais, zwart naar COM van zijn eigen OMLAAG-relais (zie de pintabel). Haal de actuatoren niet door elkaar.
3. Maak een 12 V +-draad met zekering en sluit die aan op NO van alle acht de relais.
4. Maak een 12 V --draad en sluit die aan op NC van alle acht de relais.
5. Gebruik dikke draad (minstens 1,5 mm², massief mag) voor alles aan de 12 V-kant. Op de kleine klemmen van de converter komen alleen de dunne ingangsdraden.
6. Controleer de bedrading met de tabellen voordat je 12 V aanzet. Test eerst met de ESP32 aan en de actuatoren los, sluit daarna de actuatoren aan.

Beweegt een actuator de verkeerde kant op, wissel dan de rode en zwarte draad op de twee COM-klemmen van die actuator om.

### Triggerjumper van de relais

De relaismodules hebben een H/L-jumper. Op **H** schakelde het 3,3 V-signaal van de ESP32 het relais niet betrouwbaar. Zet hem op **L** bij alle acht de modules. De sketch trekt de pin LAAG om een relais aan te zetten en laat hem los (input) om het uit te zetten, zodat 3,3 V nooit een 5 V-module uit hoeft te houden.

## Software

1. Installeer het ESP32-boardpakket (Espressif) in de Arduino IDE.
2. Installeer de bibliotheken **Adafruit SSD1306** en **Adafruit GFX Library**.
3. Open `actuator_cycle/actuator_cycle.ino` (met `page.h` en `logo.h` in dezelfde map), kies je ESP32-board en poort, en upload.

De sketch met wifi gebruikt ongeveer 75 % van het flashgeheugen. Is dat ooit te weinig, kies dan **Tools > Partition Scheme > Huge APP (3MB No OTA)**.

### Instellingen

Bovenaan de sketch:

| Instelling | Betekenis |
|------------|-----------|
| `WIFI_NAAM`, `WIFI_WACHTWOORD` | naam en wachtwoord (minstens 8 tekens) van het wifi-netwerk |
| `START_AAN` | `true` = actuatoren starten vanzelf bij het aanzetten, `false` = wachten op de telefoon |

Elke actuator is één regel in de tabel `groups[]` (maximaal 4, want meer past niet op het OLED-scherm):

```cpp
// naam    omhoog omlaag beweging pauze startvertraging
{ "150-1", 32,    33,    13000,   1000, 0    },
{ "150-2", 27,    13,    13000,   1000, 0    },
{ "300-1", 25,    26,    62000,   1000, 1000 },
{ "300-2", 18,    19,    62000,   1000, 1000 },
```

| Veld | Betekenis |
|------|-----------|
| naam | maximaal 6 tekens, anders past de regel niet op het OLED-scherm |
| omhoog, omlaag | pinnen naar de relais |
| beweging | tijd per beweging in ms: volledige slag plus ongeveer 2 s, zodat de actuator altijd zijn eindstop haalt |
| pauze | pauze na elke beweging in ms (minstens 200) |
| startvertraging | wachttijd voor de eerste beweging in ms |

Bewegingstijden volgens de datasheet:

| Actuator | Snelheid | Volledige slag | `beweging` |
|----------|----------|----------------|------------|
| 150 mm | 14 mm/s | ~11 s | 13000 |
| 300 mm (1000 N) | 14 mm/s | ~22 s | 24000 |
| 300 mm (1500 N) | 5 mm/s | 60 s | 62000 |

De 300 mm-actuatoren staan op 62000 zodat het met beide versies werkt. Meet een echte volledige slag en verlaag hem als je de snelle versie hebt.

De OK648 is gemaakt voor een inschakelduur van 25 %. Met een korte pauze draaien de actuatoren het grootste deel van de tijd, dus voel tijdens lange ritten aan hun temperatuur en maak de pauze langer als ze te heet worden om vast te houden.

## Veiligheid

- Zeker de 12 V-lijn af
- Controleer de stroom van alle vier de actuatoren samen tegen wat je voeding aankan
- Test met de actuatoren los voordat je ze voor het eerst echt laat draaien
- De NOODSTOP op de telefoon is handig, maar zorg ook voor een schakelaar in de 12 V-lijn die je met de hand kunt bereiken
