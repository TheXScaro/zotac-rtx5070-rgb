# ZOTAC RTX 5070 SOLID OC – SPECTRA lighting protocol

Card: **ZOTAC GAMING GeForce RTX 5070 SOLID OC**
PCI `10DE:2F04`, subsystem `19DA:1764` (`PCI\VEN_10DE&DEV_2F04&SUBSYS_176419DA`).

## How this was found

The protocol was observed, not guessed. ZOTAC FireStorm 5.0.0.017 (the vendor tool) was
running and its calls to the NVIDIA driver's I2C functions were logged while the user
picked a color and pressed *Off*. Both writes returned `0` (success) and the lighting
changed accordingly. The same packets were then sent by an independent tool, and the card
reacted the same way.

## Transport

| Field | Value |
|---|---|
| API | `NvAPI_I2CWrite` (QueryInterface ID `0xE812EB07`, the non-`Ex` variant) |
| Struct | `NV_I2C_INFO_V3` |
| `display_mask` | `1` |
| `is_ddc_port` | `1` |
| `port_id` / `is_port_id_set` | `1` / `1` |
| Device address | **`0x4A`** (7-bit) – `0x94` in the struct (8-bit) |
| Register | **`0x5A`** (1-byte register address) |
| Length | **32 bytes** |
| `i2c_speed` | `0xFFFF` |
| `i2c_speed_khz` | `2` (`NVAPI_I2C_SPEED_10KHZ`) |

Notes:

* The address and speed match OpenRGB
  [merge request !2625](https://gitlab.com/CalcProgrammer1/OpenRGB/-/merge_requests/2625)
  ("Controller slave address 0x4A, speed 10 kHz"), which lists this card – an independent
  confirmation.
* The address is **not** `0x4B` (used by OpenRGB's `ZotacBlackwellGPUController` for the
  RTX 5080 AMP Extreme / 5090 SOLID OC) and **not** `0x49`.
* With `display_mask = 0` and `is_ddc_port = 0` (what OpenRGB's NvAPI bus uses) the card did
  not respond in our tests. Reads at `0x4A` were not characterised; FireStorm only needs writes.

## Packet (32 bytes written to register `0x5A`)

| Byte | Meaning | Static color | Off |
|---|---|---|---|
| 0 | zone / fixed | `00` | `00` |
| 1 | **lighting on (`01`) / off (`00`)** | `01` | `00` |
| 2 | mode (`00` = static, inferred) | `00` | `00` |
| 3 | **red** | `RR` | `00` |
| 4 | **green** | `GG` | `FF` |
| 5 | **blue** | `BB` | `FF` |
| 6 | unknown, FireStorm sends `2D` | `2D` | `2D` |
| 7 | unknown, FireStorm sends `0A` | `0A` | `0A` |
| 8 | unknown, FireStorm sends `01` | `01` | `01` |
| 9–31 | `00` | `00` | `00` |

Captured examples:

```
cyan   00 01 00 00 FF FF 2D 0A 01 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
off    00 00 00 00 FF FF 2D 0A 01 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00
```

Verified by sending `00 01 00 FF 1E 00 2D 0A 01 00…` (color `#FF1E00`): status `0`, the card lit
up in that color. The setting persists after the tool exits, so nothing needs to keep running.

## Unknowns

* Meaning of bytes 6–8 (probably brightness / speed / direction for animated modes).
* Other mode values in byte 2 (breathing, cycle, …) were not captured.
* Whether other cards with the same controller use the same address/register.

Contributions with more FireStorm captures are welcome.
