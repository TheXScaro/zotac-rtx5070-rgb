# ZOTAC RTX 5070 SOLID OC – RGB control without FireStorm

Control the SPECTRA lighting of the **ZOTAC GAMING GeForce RTX 5070 SOLID OC**
(PCI `10DE:2F04`, subsystem `19DA:1764`) from **OpenRGB** or from a tiny PowerShell script,
without ZOTAC FireStorm running in the background.

OpenRGB 1.1 detects the card's I2C bus but does not support this model
([OpenRGB issue #4730](https://gitlab.com/CalcProgrammer1/OpenRGB/-/issues/4730)).
The protocol was captured from FireStorm and is documented in [PROTOCOL.md](PROTOCOL.md).

> Only tested on the RTX 5070 **SOLID OC** with subsystem `19DA:1764`. Both tools check the
> PCI IDs and write nothing on any other card.

## Option 1 – OpenRGB plugin

1. Download `OpenRGBZotacRTX5070Plugin_OpenRGB-1.1_Windows_64.dll` from
   [Releases](https://github.com/TheXScaro/zotac-rtx5070-rgb/releases).
2. In OpenRGB 1.1: **Settings → Plugins → Install Plugin**, pick the DLL, restart OpenRGB.
   (Or copy it to `%APPDATA%\OpenRGB\plugins\`.)
3. Close FireStorm. A new device **ZOTAC GAMING GeForce RTX 5070 SOLID OC** appears in the
   *Devices* tab with two modes: **Static** (any color) and **Off**.

It works with profiles and with the OpenRGB command line, e.g.:

```
OpenRGB.exe --noautoconnect -m static -c FF1E00
```

Requirements: OpenRGB **1.1** for Windows (plugin API 5), NVIDIA driver installed.

## Option 2 – PowerShell script (no OpenRGB)

[`tools/zotac-rtx5070-rgb.ps1`](tools/zotac-rtx5070-rgb.ps1), run as Administrator:

```powershell
.\zotac-rtx5070-rgb.ps1 -Color FF1E00
.\zotac-rtx5070-rgb.ps1 -Off
```

The card keeps the setting, so the script exits immediately and nothing stays in the background.

## Building the plugin

GitHub Actions builds it on every push ([workflow](.github/workflows/build.yml)): Qt 6.8.3
(MSVC 2022, same as the official OpenRGB 1.1 build) against the OpenRGB `release_1.1` headers.
Locally:

```
git clone --depth 1 --branch release_1.1 https://gitlab.com/CalcProgrammer1/OpenRGB.git
cmake -S plugin -B build -G "Visual Studio 17 2022" -A x64 -DOPENRGB_SRC_DIR=../OpenRGB -DCMAKE_PREFIX_PATH=<Qt6.8.3/msvc2022_64>
cmake --build build --config Release
```

## Disclaimer

Not affiliated with ZOTAC or NVIDIA. It writes to the graphics card over I2C using the same
packets as the vendor software; use at your own risk.

## License

GPL-2.0-or-later (the plugin builds against OpenRGB headers, which are GPL-2.0-or-later).
