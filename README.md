# esp32-actuator-cycler

ESP32-sketch voor de praalwagen van **C.V. De Gabbepappers**. Hij stuurt twee groepen 12 V lineaire actuatoren (VEVOR OK648) via relais aan en laat elke groep eindeloos op en neer gaan. Het ingebouwde OLED-scherm toont de stand van beide groepen, en met je telefoon kun je elke groep aan- of uitzetten.

- **Groep A:** 2x 150 mm, parallel aangesloten
- **Groep B:** 2x 300 mm, parallel aangesloten

Elke groep heeft een eigen cyclus: OMHOOG, pauze, OMLAAG, pauze, opnieuw.

## Functies

- Twee onafhankelijke groepen, elk met een eigen bewegingstijd en pauze
- Beide actuatoren in een groep bewegen samen en komen bij elke beweging weer gelijk tegen de eindstop
- Groep B start 1 s na groep A, zodat niet alle vier de actuatoren tegelijk hun startstroom trekken
- **Bediening met de telefoon via wifi** (zie hieronder): per groep aan/uit, "Alles aan" en een noodstop
- OLED-scherm (SSD1306, 128x64):
  - gele band: aantal cycli per groep (`A:12 B:3`) en het aantal verbonden telefoons (`WiFi 1`)
  - blauwe deel: per groep een regel met OMHOOG / OMLAAG / PAUZE / UIT, een pijltje, de resterende seconden en een voortgangsbalk
- Alle relais staan uit bij het opstarten

## Bediening met de telefoon

De ESP32 maakt zijn eigen wifi-netwerk. Er is geen internet of router nodig, dus het werkt ook gewoon op straat.

1. Zet de wagen aan.
2. Verbind je telefoon met het wifi-netwerk **Gabbepappers-Wagen** (wachtwoord: `gabbepap`).
3. Open in de browser **http://192.168.4.1**.

Op de pagina zie je per groep de stand, een voortgangsbalk en het aantal cycli, en kun je:

| Knop | Wat er gebeurt |
|------|----------------|
| Groep aan/uit | Uitzetten maakt de huidige beweging eerst af en stopt dan. Weer aanzetten gaat verder met de volgende beweging. |
| Alles aan | Zet beide groepen aan. |
| NOODSTOP | Zet alle relais meteen uit, midden in een beweging. Na het weer aanzetten gaat elke groep eerst OMLAAG, zodat de actuatoren weer gelijk lopen. |

Goed om te weten:

- Je telefoon kan melden dat het netwerk "geen internet" heeft. Kies dan om toch verbonden te blijven.
- Het bereik is ongeveer 10-30 m, minder door mensen en metaal heen.
- Valt de telefoon weg, dan gaat de wagen gewoon door met wat hij aan het doen was.
- Bij het aanzetten van de wagen starten beide groepen vanzelf (`START_AAN = true`). Zet dit op `false` als ze moeten wachten tot je ze met de telefoon aanzet.
- **Verander het wachtwoord** in `WIFI_WACHTWOORD` voor de optocht. Deze repository is openbaar, dus iedereen kan het standaardwachtwoord lezen.

## Hardware

| Onderdeel | Opmerkingen |
|-----------|-------------|
| ESP32 met ingebouwd 0,96" OLED (Ideaspark) | SDA = GPIO 21, SCL = GPIO 22, adres 0x3C |
| 2x VEVOR OK648 150 mm | groep A, 12 V DC, parallel |
| 2x VEVOR OK648 300 mm | groep B, 12 V DC, parallel |
| 4x 5 V relaismodule, 1 kanaal (30 A) | per groep een OMHOOG- en een OMLAAG-relais |
| LM2596 of MP1584 step-down converter | 12 V naar 5 V voor de ESP32 en de relaisspoelen |
| 12 V voeding | moet alle vier de actuatoren aankunnen, met zekering of beveiliging |

## Relaispinnen

| Relais | Groep | Functie | ESP32-pin | COM gaat naar |
|--------|-------|---------|-----------|---------------|
| Relais 1 | A (150 mm) | OMHOOG | **GPIO 32** | beide **rode** draden van de 150 mm |
| Relais 2 | A (150 mm) | OMLAAG | **GPIO 33** | beide **zwarte** draden van de 150 mm |
| Relais 3 | B (300 mm) | OMHOOG | **GPIO 25** | beide **rode** draden van de 300 mm |
| Relais 4 | B (300 mm) | OMLAAG | **GPIO 26** | beide **zwarte** draden van de 300 mm |

Alle vier de relais: **NO** naar 12 V +, **NC** naar 12 V -, triggerjumper op **L**.

## Aansluiten

**Stuurkant (5 V uit de step-down converter)**

- 12 V + en - naar de ingang van de converter (IN+ en IN-)
- Converter OUT+ naar ESP32 `VIN` en `DC+` van alle vier de relais
- Converter OUT- naar ESP32 `GND` en `DC-` van alle vier de relais
- `IN` van elk relais naar zijn ESP32-pin uit de tabel hierboven

De converter scheidt ingang en uitgang niet, dus de massa van 12 V en 5 V is al met elkaar verbonden.

### 12 V-kant (actuatoren)

De actuatoren krijgen 12 V rechtstreeks van de voeding via de relaiscontacten, nooit via de converter. Elk relaismodule heeft drie contacten: **COM**, **NO** (normaal open) en **NC** (normaal gesloten). Per groep keren twee relais de polariteit om, op dezelfde manier aangesloten:

| Relais | COM | NO | NC |
|--------|-----|----|----|
| OMHOOG-relais (1 of 3) | **rode** draden van de groep | 12 V + | 12 V - |
| OMLAAG-relais (2 of 4) | **zwarte** draden van de groep | 12 V + | 12 V - |

Zo werkt het (per groep):

- Beide relais uit: beide draden op 12 V -, de actuatoren staan stil.
- OMHOOG-relais aan: rood = 12 V +, zwart = 12 V -, de actuatoren schuiven uit.
- OMLAAG-relais aan: zwart = 12 V +, rood = 12 V -, de actuatoren schuiven in.
- De sketch zet nooit beide relais van een groep tegelijk aan. Met deze bedrading zou dat 12 V + op beide draden zetten (geen spanning over de actuator, die staat dan gewoon stil), en de pauze tussen bewegingen houdt beide relais toch al uit.

Stappen:

1. Zet alles uit voordat je gaat bedraden.
2. Verbind per groep de twee rode draden tot één aansluiting en de twee zwarte draden tot een andere (de actuatoren staan parallel). Gebruik een kroonsteen/klemstrook of een goede krimp- of soldeerverbinding. Haal de draden van 150 mm en 300 mm niet door elkaar.
3. Rood naar COM van het OMHOOG-relais van de groep, zwart naar COM van het OMLAAG-relais.
4. Maak een 12 V +-draad met zekering en sluit die aan op NO van alle vier de relais.
5. Maak een 12 V --draad en sluit die aan op NC van alle vier de relais.
6. Gebruik dikke draad (minstens 1,5 mm², massief mag) voor alles aan de 12 V-kant. Op de kleine klemmen van de converter komen alleen de dunne ingangsdraden.
7. Controleer de bedrading met de tabellen voordat je 12 V aanzet. Test eerst met de ESP32 aan en de actuatoren los, sluit daarna de actuatoren aan.

Beweegt een groep de verkeerde kant op, wissel dan de rode en zwarte draden op de twee COM-klemmen van die groep om.

### Triggerjumper van de relais

De relaismodules hebben een H/L-jumper. Op **H** schakelde het 3,3 V-signaal van de ESP32 het relais niet betrouwbaar. Zet hem op **L** bij alle vier de modules. De sketch trekt de pin LAAG om een relais aan te zetten en laat hem los (input) om het uit te zetten, zodat 3,3 V nooit een 5 V-module uit hoeft te houden.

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
| `START_AAN` | `true` = groepen starten vanzelf bij het aanzetten, `false` = wachten op de telefoon |

Elke groep is één regel in de tabel `groups[]`:

```cpp
// naam    omhoog omlaag beweging pauze startvertraging
{ "150mm", 32,    33,    13000,   1000, 0    },
{ "300mm", 25,    26,    62000,   1000, 1000 },
```

| Veld | Betekenis |
|------|-----------|
| omhoog, omlaag | pinnen naar de relais |
| beweging | tijd per beweging in ms: volledige slag plus ongeveer 2 s, zodat beide actuatoren hun eindstop halen |
| pauze | pauze na elke beweging in ms (minstens 200) |
| startvertraging | wachttijd voor de eerste beweging in ms |

Bewegingstijden volgens de datasheet:

| Actuator | Snelheid | Volledige slag | `beweging` |
|----------|----------|----------------|------------|
| 150 mm | 14 mm/s | ~11 s | 13000 |
| 300 mm (1000 N) | 14 mm/s | ~22 s | 24000 |
| 300 mm (1500 N) | 5 mm/s | 60 s | 62000 |

De 300 mm-groep staat op 62000 zodat het met beide versies werkt. Meet een echte volledige slag en verlaag hem als je de snelle versie hebt.

De OK648 is gemaakt voor een inschakelduur van 25 %. Met een korte pauze draaien de actuatoren het grootste deel van de tijd, dus voel tijdens lange ritten aan hun temperatuur en maak de pauze langer als ze te heet worden om vast te houden.

## Veiligheid

- Zeker de 12 V-lijn af
- Controleer de stroom van alle vier de actuatoren samen tegen wat je voeding aankan
- Test met de actuatoren los voordat je ze voor het eerst echt laat draaien
- De NOODSTOP op de telefoon is handig, maar zorg ook voor een schakelaar in de 12 V-lijn die je met de hand kunt bereiken
