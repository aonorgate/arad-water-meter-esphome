# What the meter sends

Measured from one Dialog3G-EU meter in December 2026. Treat it as observations, not a specification.

## Radio

| | |
|---|---|
| Frequency | about 868.39 MHz |
| Modulation | 2-FSK |
| Rate | about 106,300 chips per second |
| Coding | Manchester: data 1 is sent as chips 01, data 0 as 10 |
| Timing | one burst about every 12 seconds, roughly 6 ms long |

The rate is lower than the roughly 119,000 used by the published decoders for non-EU meters. A receiver set to that rate at 868.30 MHz heard nothing usable from this meter.

## Message

```
run of ones | 3E 69 0A EC 7A C8 | 31 bytes
```

The six header bytes match the published Dialog3G format. The part after them is longer: 31 bytes instead of 16.

Bytes after the header, counting from 0:

| Bytes | What was seen |
|---|---|
| 0 | changes with every counter step |
| 1-3 | never changed. Used here as the meter ID |
| 4-15 | change completely with every counter step, as encrypted data would |
| 16 | **the counter:** up by one per 100 litres |
| 17-27 | never changed. Meaning unknown |
| 28-30 | change with every counter step. Possibly a checksum. The last byte is sometimes cut short |

The message stays exactly the same until the counter moves, once per 100 litres (one turn of the x0.01 dial). Repeats carry no new information. That is why simply counting changed messages also works, as long as none are missed. The [README](../README.md#how-the-count-works) compares the two ways.

## Not known

- Whether bytes 1-3 are really unique to a meter. They don't match the printed serial number in any simple form. The `min_signal` setting is a second guard against picking up a neighbour.
- What bytes 17-27 mean, and whether they ever change.
- How the checksum works. The decoder relies on Manchester coding, which catches any single damaged chip, and on two messages agreeing.
- That the counter wraps from 255 to 0. It is one byte, so it should, but this hasn't been seen yet.

The encrypted part is left alone on purpose. Please don't open issues asking for keys or ways to decrypt it.

## How the ESP receives it

The CC1101 has a 64-byte buffer and each data byte takes two bytes of chips. Syncing on the last header byte (`C8`, which is `5A 6A` in chips) leaves 62 bytes of chips for the 31 bytes that matter, so a whole message fits.
