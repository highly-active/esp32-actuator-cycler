# esp32-actuator-cycler

ESP32-sketch voor de praalwagen van **C.V. De Gabbepappers**. Hij stuurt vier 12 V lineaire actuatoren (VEVOR OK648) elk via een eigen paar relais aan en laat elke actuator eindeloos op en neer gaan. Het ingebouwde OLED-scherm toont de stand van alle vier, en met je telefoon kun je elke actuator los aan- of uitzetten.

- **150-1**, **150-2** en **150-3:** 150 mm
- **300-1:** 300 mm

Elke actuator begint met OMLAAG, daarna steeds pauze, OMHOOG, pauze, OMLAAG.

## Functies

- Vier onafhankelijke actuatoren, elk met een eigen bewegingstijd en pauze
- Start vanzelf zonder telefoon of werkende wifi, tenzij de fysieke pauzeknop is ingedrukt
- De vier actuatoren starten gespreid. De ESP32 bewaart de ingestelde startvertragingen en slagduren bij stroomuitval
- **Bediening met de telefoon via wifi**: per actuator aan/uit, startvertraging en slagduur, "Alles aan" en een softwarestop
- **Web OTA** (Over-The-Air): nieuwe firmware installeren via dezelfde webpagina, met een tijdelijke code op het OLED-scherm
- OLED-scherm (SSD1306, 128x64):
  - gele band: aantal cycli per actuator (`12/12/3/3`) en het aantal verbonden telefoons (`WiFi 1`)
  - blauwe deel: per actuator een regel met OMHOOG / OMLAAG / PAUZE / UIT, een pijltje, de resterende seconden en een dunne voortgangsbalk
- Alle relais zijn eerst uit. Na een korte schakelpauze van 200 ms en de ingestelde vertraging start elke actuator

## Fysieke pauzeknop (optioneel)

Gebruik een **normaal open** drukknop (NO, maakcontact) zonder eigen spanning. Sluit hem spanningsloos aan:

```text
ESP32 GPIO 23  -------- NO   [ drukknop ]   COM -------- ESP32 GND
```

- Niets anders aansluiten op dit contact: **geen 5 V of 12 V**. De interne pull-up van de ESP32 houdt de ingang hoog als de knop los is of ontbreekt.
- **Ingedrukt:** GPIO 23 wordt laag. Alle acht relais gaan uit zonder de slag af te maken. Ook bij inschakelen met de knop ingedrukt blijft alles stil. Het scherm toont `KNOP: PAUZE`. De website kan de knop niet overbruggen.
- **Losgelaten:** na 50 ms stabiel los starten alleen de ingeschakelde actuatoren automatisch opnieuw met hun eigen vertraging, eerst OMLAAG. Een softwarestop via de telefoon blijft gelden tot je weer aanzet of de ESP32 opnieuw opstart.
- Houd de twee draden bij elkaar, liefst getwist en weg van de motorkabels. Bij een lange kabel kan een extra weerstand van 4,7 kΩ tussen GPIO 23 en **3,3 V** bij de ESP32 helpen tegen storingen.

**Dit is geen veiligheidsnoodstop.** Een kabelbreuk werkt als loslaten: de wagen kan vanzelf gaan bewegen. Gebruik voor personenveiligheid een onafhankelijke, vergrendelende noodstop die de aandrijving veilig uitschakelt en niet automatisch herstart na ontgrendelen.

Test eerst met de motorvoeding los: aanzetten met de knop ingedrukt (alle relais uit), loslaten (gespreide start), indrukken tijdens een slag (alle relais uit) en `NOODSTOP` op de telefoon tijdens het indrukken (na loslaten blijft alles uit).

## Startvertraging en slagduur per actuator

Open op de telefoon **Startvertraging en slagduur per actuator**. Vul hele seconden in. Dit zijn de standaardwaarden:

| Actuator | Startvertraging (0-120 s) | Slagduur per richting (1-120 s) |
|----------|---------------------------|--------------------------------|
| 150-1 | 0 s | 13 s |
| 150-2 | 9 s | 13 s |
| 150-3 | 19 s | 13 s |
| 300-1 | 3 s | 62 s |

- **Startvertraging:** eenmalig vanaf hetzelfde startmoment, niet vanaf de vorige actuator. De drie korte actuatoren starten op 0, 9 en 19 s, ongeveer een derde cyclus uit elkaar. De lange actuator start op 3 s.
- **Slagduur:** hoe lang het relais per richting aanstaat. Bij 13 s duurt een cyclus 28 s: 13 s omlaag, 1 s pauze, 13 s omhoog en 1 s pauze. De motorsnelheid verandert niet. Meet de slag onder belasting: bij een te korte tijd haalt de actuator mogelijk zijn eindstop niet. De ESP32 meet de positie niet.

Tik op **Opslaan en opnieuw starten**. Dit onderbreekt de bewegingen en start de ingeschakelde actuatoren opnieuw volgens de nieuwe tijden. Uitgeschakelde actuatoren blijven uit. Alleen de tijden worden bewaard: na stroomuitval staan alle vier weer aan, tenzij de pauzeknop ze tegenhoudt.

Heb je eerder tijden opgeslagen voor twee korte en twee lange actuatoren? Die blijven per relaispaar bewaard. Controleer na het uploaden vooral de slagduur van **150-3** (relais 5 en 6) en stel de tijden zo nodig in volgens de tabel hierboven.

## Bediening met de telefoon

De ESP32 maakt zijn eigen wifi-netwerk. Er is geen internet of router nodig, dus het werkt ook gewoon op straat.

1. Zet de wagen aan.
2. Verbind je telefoon met het wifi-netwerk **Gabbepappers-Wagen** (wachtwoord: `gabbepap`).
3. Open in de browser **http://192.168.4.1**.

Op de pagina zie je per actuator de stand, een voortgangsbalk en het aantal cycli, en kun je:

| Knop | Wat er gebeurt |
|------|----------------|
| Actuator aan/uit | Uitzetten maakt de huidige beweging eerst af en stopt dan. Weer aanzetten gaat na de eigen startvertraging verder met de volgende beweging. |
| Alles aan | Zet alle actuatoren aan. Al draaiende actuatoren blijven doorlopen. |
| NOODSTOP | Softwarestop: bij ontvangst gaan alle relais uit, ook midden in een beweging. Na opnieuw aanzetten begint elke actuator met zijn eigen vertraging, eerst OMLAAG. |

Goed om te weten:

- Je telefoon kan melden dat het netwerk "geen internet" heeft. Kies dan om toch verbonden te blijven.
- Het bereik is ongeveer 10-30 m, minder door mensen en metaal heen.
- Valt de telefoon weg, dan gaat de wagen gewoon door met wat hij aan het doen was.
- **Verander het wachtwoord** in `WIFI_WACHTWOORD` voor de optocht. Deze repository is openbaar, dus iedereen kan het standaardwachtwoord lezen.

## Hardware

| Onderdeel | Opmerkingen |
|-----------|-------------|
| ESP32 met ingebouwd 0,96" OLED (Ideaspark) | SDA = GPIO 21, SCL = GPIO 22, adres 0x3C |
| Optionele pauzeknop | Normaal open contact tussen GPIO 23 en GND |
| 3x VEVOR OK648 150 mm | 150-1, 150-2 en 150-3, 12 V DC |
| 1x VEVOR OK648 300 mm | 300-1, 12 V DC |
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
| Relais 5 | 150-3 (150 mm) | OMHOOG | **GPIO 25** | **rode** draad van 150-3 |
| Relais 6 | 150-3 (150 mm) | OMLAAG | **GPIO 26** | **zwarte** draad van 150-3 |
| Relais 7 | 300-1 (300 mm) | OMHOOG | **GPIO 18** | **rode** draad van 300-1 |
| Relais 8 | 300-1 (300 mm) | OMLAAG | **GPIO 19** | **zwarte** draad van 300-1 |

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

1. Installeer het ESP32-boardpakket (Espressif, versie 3.3.12) in de Arduino IDE.
2. Installeer de bibliotheken **Adafruit SSD1306** en **Adafruit GFX Library**.
3. Open `actuator_cycle/actuator_cycle.ino` (met `page.h` en `logo.h` in dezelfde map), kies je ESP32-board en poort, en upload.

### Firmware bijwerken via wifi (Web OTA)

**Eerste keer via USB:** kies voor deze ESP32 met 4 MB flash onder **Tools > Partition Scheme** de standaardindeling met twee app-partities (elk 1,25 MiB). Upload deze versie met de USB-kabel. **Huge APP (No OTA)** werkt niet. Een andere partitie-indeling installeren kan alleen via de kabel.

**Elke volgende update:**

1. Kies in de Arduino IDE hetzelfde board en dezelfde partitie-indeling. Gebruik **Sketch > Export Compiled Binary**. Neem uitsluitend `actuator_cycle.ino.bin` uit de buildmap, niet `merged`, `bootloader` of `partitions`. Gebruik alleen zelfgebouwde firmware voor deze wagen. Een Git-push installeert niets op de ESP32.
2. **Koppel de motorvoeding los**, maar houd de ESP32 stabiel gevoed. Na een geslaagde update start hij vanzelf opnieuw en begint de beweging weer, tenzij de fysieke pauzeknop ingedrukt is.
3. Verbind met de wifi van de wagen en open **http://192.168.4.1**. Tik op **NOODSTOP**. Alle acht relais gaan uit. Op het OLED-scherm verschijnt `OTA:` met acht cijfers. De code geldt twee minuten voor één uploadpoging. Opnieuw een actuator aanzetten maakt de code ongeldig. De fysieke pauzeknop alleen geeft geen code.
4. Open onderaan **Firmware bijwerken via wifi**, kies het bestand, vul de code in en tik op **Bijwerken en herstarten**. Blijf verbonden en onderbreek de voeding niet. Tijdens het schrijven kan de webpagina geen andere opdrachten verwerken.
5. Na succes: verbind opnieuw met de wifi en vernieuw de pagina. Controleer de instellingen en de relais met de motorvoeding nog los. Zet alles spanningsloos voordat je de motorvoeding weer aansluit.

Bij een geweigerde of afgebroken upload start de ESP32 niet op commando opnieuw. Druk voor een nieuwe poging weer op **NOODSTOP**. Bij verbindingsverlies kan de bevestiging ontbreken: controleer eerst de ESP32. Houd een USB-kabel beschikbaar voor herstel.

De code staat niet in de repository. De webpagina gebruikt HTTP zonder versleuteling en controleert geen digitale handtekening van de maker. Werk alleen bij op een vertrouwd, afgeschermd wifinetwerk en vervang het openbare standaardwachtwoord.

### Instellingen

Bovenaan de sketch:

| Instelling | Betekenis |
|------------|-----------|
| `WIFI_NAAM`, `WIFI_WACHTWOORD` | naam en wachtwoord (minstens 8 tekens) van het wifi-netwerk |
| `PAUSE_PIN` | GPIO 23, interne pull-up, laag bij indrukken |

Elke actuator is één regel in de tabel `groups[]` (maximaal 4, want meer past niet op het OLED-scherm):

```cpp
// naam    omhoog omlaag beweging pauze startvertraging
{ "150-1", 32,    33,    13000,   1000, 0     },
{ "150-2", 27,    13,    13000,   1000, 9000  },
{ "150-3", 25,    26,    13000,   1000, 19000 },
{ "300-1", 18,    19,    62000,   1000, 3000  },
```

| Veld | Betekenis |
|------|-----------|
| naam | maximaal 6 tekens, anders past de regel niet op het OLED-scherm |
| omhoog, omlaag | pinnen naar de relais |
| beweging | standaardduur per slag in ms; de opgeslagen slagduur uit de webpagina heeft voorrang |
| pauze | pauze na elke beweging in ms (minstens 200) |
| startvertraging | standaardwaarde in ms; de opgeslagen tijden uit de webpagina hebben voorrang |

### Richttijden voor een volledige slag

Op de telefoon vind je deze richttijden onder **Startvertraging en slagduur per actuator > Welke slagduur past bij mijn actuator?**

| Actuator | Snelheid | Verwachte tijd per richting | Instelling op telefoon | `beweging` in sketch (ms) |
|----------|----------|-----------------------------|------------------------|---------------------------|
| 300 mm snel (1000 N) | 14 mm/s | ~22 s | **24 s** | 24000 |
| 300 mm langzaam (1500 N) | 5 mm/s | ~60 s | **62 s** | 62000 |
| 150 mm | 14 mm/s | ~11 s | **13 s** | 13000 |

De standaardinstelling van 62 s voor de 300 mm-actuator is gebaseerd op de langzame uitvoering. Controleer de snelheid op het typeplaatje. Meet onder belasting hoe lang de actuator van eindstop tot eindstop beweegt, zowel omhoog als omlaag. Neem de langste tijd, rond naar boven af en tel er 2 s marge bij op.

Houd bij het afstellen rekening met de toegestane inschakelduur van de OK648 (25 %). Een pauze van 1 s tussen volledige slagen is daarvoor te kort bij continu gebruik. Controleer de specificaties van je uitvoering en pas de pauze in de sketch aan voordat je de wagen langdurig laat draaien.

## Veiligheid

- Zeker de 12 V-lijn af
- Controleer de stroom van alle vier de actuatoren samen tegen wat je voeding aankan
- Test met de actuatoren los voordat je ze voor het eerst echt laat draaien
- De NOODSTOP op de telefoon is handig, maar zorg ook voor een schakelaar in de 12 V-lijn die je met de hand kunt bereiken
