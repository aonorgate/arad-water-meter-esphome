# Arad Dialog3G-EU water meter counter for ESPHome

Read your own Arad Dialog3G-EU water meter in Home Assistant, using an ESP32-C3 and a cheap CC1101 radio board. Nothing is attached to the meter.

The EU version of this meter appears to encrypt its message, including the reading. This project **does not decrypt it**. But the message changes once for every 100 litres, and it carries a plain counter that goes up by one each time. Type in your dial reading once, and counting those steps keeps a running total.

## What you get

- A total in m³, in steps of 0.1 m³ (100 litres), suitable for the Home Assistant Energy dashboard.
- Missed messages don't matter. The next one catches up.
- Damaged messages and other meters are ignored.

It won't show live flow or single litres.

## How the count works

The meter's **x0.01 dial** makes one full turn for every 100 litres. The radio message changes once per turn, and stays exactly the same in between, however many times it is repeated. So each change means one revolution of that dial, or 0.1 m³.

There are two ways to count the turns:

| | 1. Read the counter (used here) | 2. Count the changes |
|---|---|---|
| How | One byte of the message isn't encrypted. It goes up by one per turn: 97, 98, 99... | Compare each message with the last one. If anything differs, add one turn |
| Needs | That byte to be a counter on your meter too | Nothing from inside the message |
| If the ESP is off for a while | Catches up, because the next number shows how many turns were missed | Any number of missed turns counts as one |
| If something else changes the message | Not affected | Counts a turn that didn't happen |

For example, if the counter was 97 and the next message received says 100, three turns have passed and 0.3 m³ is added. Counting changes would have added only 0.1.

On the test meter both ways gave the same answer while the ESP was listening: every change to the message came with exactly one step of the counter. This project uses the counter because it survives gaps.

**Method 2 is the fallback** if your meter's message changes every 100 litres but the counter byte doesn't behave. To use it, keep the previous 31 bytes, compare all but the last one (it can be cut short), and add one turn when a new message arrives twice in a row. It isn't built into this code.

Either way, the total only needs one dial reading to start from.

## Will it work with my meter?

It has been tested on **one** meter, in England. The dial says **Dialog3G-EU**. The counter matched the dial through its first six steps, and has kept counting one step at a time since.

Unknown so far:

- whether every Dialog3G-EU meter sends this counter, or uses 100-litre steps
- whether the meter ID used here is unique (see [docs/protocol.md](docs/protocol.md))

If you try it, please open an issue and say whether it worked. Leave out your meter's serial number and ID.

Meters without "-EU" often send a shorter, readable message. For those, see [rtl_433](https://github.com/merbanan/rtl_433) and [Dialog3g-Decoder](https://github.com/assafms/Dialog3g-Decoder).

## Parts

- ESP32-C3 SuperMini, or another ESP32 with the pins changed
- CC1101 board made for **868 MHz** (a 433 MHz board is a different version)
- 868 MHz antenna
- USB power supply

## Wiring

| CC1101 | ESP32-C3 |
|---|---|
| VCC | 3V3 (**never 5V**) |
| GND | GND |
| MOSI | GPIO7 |
| SCK | GPIO6 |
| MISO | GPIO5 |
| CSN | GPIO10 |
| GDO0 | GPIO0 |
| GDO2 | not used |

Pin order differs between boards, so go by the labels. Keep the wires short.

## Setup

You need ESPHome 2026.12 or newer.

1. Copy `secrets.example.yaml` to `secrets.yaml` and fill it in.
2. Flash the ESP over USB:

   ```
   esphome run arad-water-meter.yaml
   ```

3. Add the device to Home Assistant and put the antenna within a few centimetres of the meter.
4. Wait a minute or two. **Last Meter Heard** shows something like `12AB34, -24 dBm, counter 97`. Yours should be much the strongest. If several show up, move the antenna away and see which one weakens.
5. Put the six-character ID in `meter_id` and flash again. **Status** changes to "Receiving", and **Counter** appears after two matching messages.
6. For the running total, follow the steps at the top of [`home-assistant/water_meter.yaml`](home-assistant/water_meter.yaml).
7. Check it against the dial over a few hundred litres before you rely on it.

### Comparing with the dial

On the test meter the counter moves about 10 to 25 litres **before** the dial reaches the next 0.1 m³. So near the end of each 100 litres, Home Assistant can be 0.1 ahead. That's normal. When you type in a reading during those last 25 litres, add 0.1.

## If it doesn't work

| Status | Try |
|---|---|
| Radio board not found | Check the wiring and 3.3 V, then power it off and on |
| No signal, or nothing in Last Meter Heard | Move the antenna closer. Then try `frequency` in small steps, such as 868.30, 868.35, 868.45 and 868.50 MHz |
| Total stops and `problem` is true | The counter jumped by more than 100 steps. Type in the dial reading again |

The counter runs from 0 to 255 and then starts again. If the ESP is off while more than 10 m³ is used, type in the dial reading afterwards.

## Tests

```
tests/run.sh
```

This takes the decoder out of the YAML and checks all 256 counter values, damaged messages and a million blocks of random noise.

What has been tested, and how:

- **On a real meter:** `arad-water-meter.yaml` with no `meter_id` (**Last Meter Heard** showed the meter's ID and counter), then with it set (the counter was published after two matching messages). Both runs were short, and the counter did not change during them.
- **On the same meter, over a longer time:** an earlier version with the same radio settings, decoder and two-in-a-row check, and the Home Assistant total. This is where the counter was matched to the dial.
- **By simulation only:** `min_signal` turning away a weak meter.

## Privacy and the law

Only use this on your own meter. Your counter shows when water is used in your home, so think before sharing logs. Rules on receiving radio signals vary by country, so check yours. This project is not connected with Arad.

## Credits

The header and coding were worked out by the authors of the rtl_433 Arad decoder and of Dialog3g-Decoder. No code from either is included.

## Licence

[MIT](LICENSE)
