# esp32-actuator-cycler

ESP32 sketch that drives two groups of 12 V linear actuators (VEVOR OK648) through relays, cycling each group up and down endlessly. The built-in OLED shows the state of both groups.

- **Group A:** 2x 150 mm, wired in parallel
- **Group B:** 2x 300 mm, wired in parallel

Each group runs its own loop: UP, break, DOWN, break, repeat.

## Features

- Two independent groups, each with its own move time and break
- Both actuators in a group move together and re-sync at the end stop on every move
- Group B starts 1 s after group A, so the start-up current of all four actuators doesn't hit the supply at once
- OLED status (SSD1306, 128x64):
  - top band (yellow): cycle count per group (`Cycles A:12 B:3`)
  - blue area: one row per group with UP / DOWN / REST, an arrow, the seconds left, and a progress bar
- All relays are off at boot

## Hardware

| Part | Notes |
|------|-------|
| ESP32 with built-in 0.96" OLED (Ideaspark) | SDA = GPIO 21, SCL = GPIO 22, address 0x3C |
| 2x VEVOR OK648 150 mm | group A, 12 V DC, wired in parallel |
| 2x VEVOR OK648 300 mm | group B, 12 V DC, wired in parallel |
| 4x 5 V single-channel relay module (30 A) | one UP and one DOWN relay per group |
| LM2596 or MP1584 buck converter | 12 V to 5 V for the ESP32 and relay coils |
| 12 V supply | must handle all four actuators, with a fuse or breaker |

## Relay pins

| Relay | Group | Function | ESP32 pin | COM goes to |
|-------|-------|----------|-----------|-------------|
| Relay 1 | A (150 mm) | UP | **GPIO 32** | both 150 mm **red** wires |
| Relay 2 | A (150 mm) | DOWN | **GPIO 33** | both 150 mm **black** wires |
| Relay 3 | B (300 mm) | UP | **GPIO 25** | both 300 mm **red** wires |
| Relay 4 | B (300 mm) | DOWN | **GPIO 26** | both 300 mm **black** wires |

All four relays: **NO** to 12 V +, **NC** to 12 V -, trigger jumper on **L**.

## Wiring

**Control side (5 V from the buck converter)**

- 12 V source + and - to the converter input (IN+ and IN-)
- Converter OUT+ to ESP32 `VIN` and all four relays' `DC+`
- Converter OUT- to ESP32 `GND` and all four relays' `DC-`
- Each relay's `IN` to its ESP32 pin from the table above

The buck converter does not isolate input from output, so the 12 V and 5 V grounds are already shared.

### 12 V power side (actuators)

The actuators get 12 V straight from the source through the relay contacts, never through the buck converter. Each relay module has three contact terminals: **COM**, **NO** (normally open) and **NC** (normally closed). Each group uses two relays to reverse the polarity, wired the same way:

| Relay | COM | NO | NC |
|-------|-----|----|----|
| UP relay (1 or 3) | the group's **red** wires | 12 V + | 12 V - |
| DOWN relay (2 or 4) | the group's **black** wires | 12 V + | 12 V - |

How it works (per group):

- Both relays off: both actuator wires sit on 12 V -, so the actuators are stopped.
- UP relay on: red = 12 V +, black = 12 V -, so the actuators extend.
- DOWN relay on: black = 12 V +, red = 12 V -, so the actuators retract.
- The sketch never switches both relays of a group on at once. With this wiring both on would put 12 V + on both wires (no voltage across the actuators, so they would just stop), and the break between moves keeps both relays off anyway.

Steps:

1. Power everything off before wiring.
2. Per group, join the two red wires into one connection and the two black wires into another (the actuators run in parallel). Use a terminal block or a good crimp or solder joint. Don't mix the 150 mm and 300 mm wires.
3. Red to the group's UP relay COM, black to the group's DOWN relay COM.
4. Make a 12 V + wire with a fuse and connect it to NO on all four relays.
5. Make a 12 V - wire and connect it to NC on all four relays.
6. Use thick wire (at least 1.5 mm2, solid core is fine) for everything on the 12 V side. The converter's small terminals only carry the thin input wires.
7. Check the wiring against the tables before switching on the 12 V. First test with the ESP32 relay signals running and the actuators disconnected, then connect the actuators.

If a group moves the wrong way, swap its red and black wires on its two COM terminals.

### Relay trigger jumper

The relay modules have an H/L trigger jumper. With the jumper on **H**, the 3.3 V ESP32 signal did not switch the relay reliably. Set it to **L** on all four modules. The sketch pulls the pin LOW to turn a relay on and releases it (input) to turn it off, so 3.3 V never has to hold a 5 V module off.

## Software

1. Install the ESP32 board package (Espressif) in the Arduino IDE.
2. Install the libraries **Adafruit SSD1306** and **Adafruit GFX Library**.
3. Open `actuator_cycle/actuator_cycle.ino`, select your ESP32 board and port, and upload.

### Settings

Each group is one line in the `groups[]` table near the top of the sketch:

```cpp
//  name    up  down  move   rest  start delay
{ "150mm", 32, 33,   13000, 1000, 0    },
{ "300mm", 25, 26,   62000, 1000, 1000 },
```

| Field | Meaning |
|-------|---------|
| up, down | relay signal pins |
| move | time per move in ms: full stroke plus about 2 s, so both actuators reach their end stop |
| rest | break after each move in ms (keep at least 200) |
| start delay | wait before the first move in ms |

Move times from the datasheet:

| Actuator | Speed | Full stroke | `move` |
|----------|-------|-------------|--------|
| 150 mm | 14 mm/s | ~11 s | 13000 |
| 300 mm (1000 N) | 14 mm/s | ~22 s | 24000 |
| 300 mm (1500 N) | 5 mm/s | 60 s | 62000 |

The 300 mm group is set to 62000 so it works with either version. Time a real full stroke and lower it if yours is the fast one.

The OK648 is rated for a 25 % duty cycle. With a short break the actuators run most of the time, so check their temperature during long runs and raise `rest` if they get too hot to hold.

## Safety

- Fuse the 12 V line
- Check the current draw of all four actuators together against your supply's rating
- Test with the actuators disconnected before the first real run
