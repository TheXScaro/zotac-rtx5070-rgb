# ZOTAC RTX 5070 SOLID OC – RGB control without FireStorm

Control the SPECTRA lighting of the **ZOTAC GAMING GeForce RTX 5070 SOLID OC**
(PCI `10DE:2F04`, subsystem `19DA:1764`) from **OpenRGB** or from a tiny PowerShell script,
without ZOTAC FireStorm running in the background.

> **A note from the author:** I am not a developer and I am not familiar with GitHub. All the
> documentation and code in this repository were written with the help of AI. My goal is to share
> a way to control this card's lighting without relying on heavy background software, even when
> that software is the official one: since I bought this card, keeping FireStorm running at all
> times was the only option, and I wanted a lighter alternative.
>
> *Nota dell'autore: non sono uno sviluppatore e non ho familiarità con GitHub. Tutta la
> documentazione e il codice di questo repository sono stati scritti con l'aiuto dell'IA. Il mio
> obiettivo è condividere un modo per controllare l'illuminazione di questa scheda senza dipendere
> da software pesanti in background, anche se ufficiali: da quando ho acquistato questa scheda,
> tenere FireStorm sempre attivo era l'unica possibilità, e volevo un'alternativa più leggera.*

## Why this exists

This plugin was born from the need to save as much RAM (and resources in general) as possible
and to keep as few programs running as possible. Commercial RGB software stays in the background
using a lot of resources, while OpenRGB can stay closed and use nothing at all: the devices keep
the last color on their own.

The problem was this particular card, the **ZOTAC GAMING GeForce RTX 5070 SOLID OC**: it did not
accept any commands except the ones sent by ZOTAC FireStorm. So, with the help of AI and other
tools, I intercepted the functions FireStorm uses to drive the RGB and reproduced them, which gave
me full control over the lighting. That way I got rid of both FireStorm and SignalRGB in one go.

<details>
<summary>Italiano</summary>

Questo plugin nasce dall'esigenza di risparmiare più RAM possibile (e risorse in generale) e di
avere meno programmi attivi possibili. I software commerciali per la gestione dell'RGB rimangono
in background consumando un sacco di risorse, OpenRGB invece può rimanere chiuso e non consumare
nulla. Il problema è che questa scheda video in particolare, la **ZOTAC GAMING GeForce RTX 5070
SOLID OC**, non accettava altri comandi all'infuori di quelli di FireStorm. Quindi, con l'aiuto
dell'IA e di altri software, ho intercettato le funzioni che gestiscono l'RGB emulando FireStorm,
ottenendo il controllo sull'RGB. Così ho eliminato FireStorm e SignalRGB in un colpo solo.

</details>

## Status

OpenRGB 1.1 detects the card's I2C bus but does not support this model
([OpenRGB issue #4730](https://gitlab.com/CalcProgrammer1/OpenRGB/-/issues/4730)).
The protocol was captured from FireStorm and is documented in [PROTOCOL.md](PROTOCOL.md).

Native support is in progress upstream: OpenRGB
[merge request !2625](https://gitlab.com/CalcProgrammer1/OpenRGB/-/merge_requests/2625) by
peterberendi covers newer ZOTAC cards, including the RTX 5070 SOLID OC, and uses the same
controller address (`0x4A`, 10 kHz) found here. Until it is part of an OpenRGB release, this
repository is meant as a stopgap; once official support is available, you should use that instead.

> Only tested on the RTX 5070 **SOLID OC** with subsystem `19DA:1764`. Both tools check the
> PCI IDs and write nothing on any other card.

## Option 1 – OpenRGB plugin

1. Download `OpenRGBZotacRTX5070Plugin_OpenRGB-1.1_Windows_64.dll` from
   [Releases](https://github.com/TheXScaro/zotac-rtx5070-rgb/releases).
2. In OpenRGB 1.1: **Settings → Plugins → Install Plugin**, pick the DLL, restart OpenRGB.
   (Or copy it to `%APPDATA%\OpenRGB\plugins\`.)
3. Close FireStorm. A new device **ZOTAC GAMING GeForce RTX 5070 SOLID OC** appears in the
   *Devices* tab with two modes: **Static** (any color) and **Off**.

Pick a color and press **Apply to selection** (or **Apply to all devices**). Brightness and
speed are greyed out on purpose: only static color and off are supported for now (see
[PROTOCOL.md](PROTOCOL.md) – unknowns).

Requirements: OpenRGB **1.1** for Windows (plugin API 5), run as Administrator, NVIDIA driver
installed. OpenRGB's command-line mode does not load plugins; for scripts use Option 2.

Tested on: OpenRGB 1.1 (8e16de2), Windows 11, ZOTAC GAMING GeForce RTX 5070 SOLID OC.

## Option 2 – PowerShell script (no OpenRGB)

[`tools/zotac-rtx5070-rgb.ps1`](tools/zotac-rtx5070-rgb.ps1), run as Administrator:

```powershell
.\zotac-rtx5070-rgb.ps1 -Color FF1E00
.\zotac-rtx5070-rgb.ps1 -Off
```

The card keeps the setting, so the script exits immediately and nothing stays in the background.

## Limitations

* Only **static colors** and **off** are supported. The card's own lighting effects (breathing,
  color cycle, etc.) are not implemented, and there are no plans to add them for now.
* Software effects from the OpenRGB Effects plugin have **not been tested** on this card. They
  send continuous writes to the lighting controller; it is not yet known whether the controller
  handles this well (for example, whether it stores every command in permanent memory).

<details>
<summary>Italiano</summary>

* Sono supportati solo i **colori fissi** e lo **spegnimento**. Gli effetti di luce integrati
  nella scheda (respiro, ciclo colori, ecc.) non sono implementati e per ora non è previsto
  aggiungerli.
* Gli effetti software del plugin Effects di OpenRGB **non sono stati testati** su questa scheda.
  Inviano scritture continue al controller delle luci e non si sa ancora se il controller le
  gestisca senza problemi (ad esempio se salva ogni comando nella memoria permanente).

</details>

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
