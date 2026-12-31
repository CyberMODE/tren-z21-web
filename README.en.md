# Tren · Web controller for model railway layouts with Z21

[Galego](README.md) · **English** · [Español](README.es.md)

<img src="docs/icono.svg" width="120" alt="Tren icon: an A made of railway track, with circuit board traces on either side">

A network-enabled ESP32 board that lets you control a digital model railway layout from the browser on your phone, tablet or computer, with nothing to install. It connects to a Roco/Fleischmann Z21 command station by cable and to your network via WiFi.

This is a project by [A Industriosa](https://aindustriosa.org), a non-profit association and Fab Lab in Vigo.

![Turnouts and routes on the track plan](docs/desvios.jpg)

## What it does

- **Mandos (Controls).** Drive several locomotives at once, with controls for lights, motors and horns, and a STOP button for the whole layout always in view. If your phone switches off or loses its connection, the trains you were controlling stop within about 3 seconds.
- **Desvíos y rutas (Turnouts and routes).** Tap a turnout on the track plan to change it, or set a route to switch all the turnouts along it in one go. Supports three-way turnouts and multiple turnout motors sharing the same address.
- **Detectores de vía (Occupancy detectors).** Shows which sections of track are occupied and, with RailCom, which locomotive is there. Reads detectors via CAN and R-BUS and lets you assign them numbers.
- **Plano de la maqueta (Track plan).** Blocks, rail gaps, power feeds and turnout addresses.
- **Track plan editor.** Draw N scale layouts with Fleischmann piccolo (ballasted), Kato Unitrack and Peco (Setrack and Streamline) pieces. Pieces snap together, gaps close with sectional or flexible track, heights and gradients are supported, and you get a parts list (`/editor`). Run trains on the plan before buying anything: throw the points, see whether a train fits in a loop and drive up to four at once. “View in 3D” shows the plan in relief, with its heights, and lets you follow a train or ride in its cab.
- **Layout suggestions.** Enter the track you own and your baseboard size, and it suggests layouts that fit, on one or two levels. It can also design them by buying what is missing, with a parts list.
- **Programas (Programmes).** Simulates train movements, including signals and a turntable. It cannot run real trains yet.
- **Demo.** Up to 4 trains run automatically, either in turn or at the same time.
- **Decodificadores (Decoders).** Reads CVs and adjusts the volume on sound-equipped locomotives.
- **Pantalla para la tele (TV display).** Shows the running train full screen, with its photo and speed (`/tele`).
- **Three languages.** Galician, Spanish and English, with a light or dark background. Each device remembers its own choice.
- **Registro (Log).** Keeps a log on the microSD card and lets you download a diagnostic file.
- **Actualizaciones (Updates).** The web interface lets you know when a new version is available and installs it over WiFi. If the new version fails to start properly, the board automatically reverts to the previous one.

## What's been tested

| Feature | Status |
|---|---|
| Mandos, volume, WiFi updates | In use with real trains |
| Turnouts, routes, occupancy detectors, demo | Tested in simulation, still to be tested on a layout |
| Train running programmes | Simulation only |

## What you'll need

- **Waveshare ESP32-S3-ETH** board (16 MB of flash memory and PSRAM). Other boards require changes to the Ethernet pin assignments.
- **Z21** command station (white, black or z21 start with the network unlock code).
- Optional: a microSD card of up to 32 GB formatted as FAT32 for train photos, 10808 or 10819 occupancy detectors and turnout decoders.

## Installation

1. Install [PlatformIO](https://platformio.org) and download this repository.
2. Connect the board via USB and flash it:

   ```bash
   pio run -t upload
   ```

3. Open the serial monitor with `pio device monitor`. It displays the name and password of the WiFi network the board creates when it first starts up.
4. Connect to that network, open `http://192.168.4.1` and enter your WiFi details and the IP address of your Z21.
5. From then on, you can access the web interface at `http://tren.local`.

You won't need the cable for future updates: **Ajustes (Settings) → Actualizar el programa (Update software) → Buscar versión nueva (Check for updates)**.

## Passwords and security

- The repository contains no passwords. Each board generates its own network password the first time it starts up.
- In Ajustes, you set two passwords: one for `tren`, which lets you drive trains, and one for `cybermode`, which also lets you change the settings.
- The web interface uses unencrypted HTTP. Only use it on a trusted network and never expose it to the internet.
- The STOP button in the web interface is no substitute for being able to cut the power manually.

## Your trains and layout

- Your trains are listed in `web/trenes.json` and their photos are in `web/fotos`. The repository uses a drawing as a placeholder. Add your own photos on the **Listado (Train list)** page. They're saved to the microSD card.
- The track plan is in `web/circuitos.js`. The example is an N gauge layout measuring 170 × 75 cm.

## Trying it out without a board

```bash
python3 test/servidor_prueba.py
```

Open `http://localhost:8123` to try the same web interface with a simulated board and Z21.

## Licence

Free to use with attribution. The code is licensed under [Apache 2.0](LICENSE), and the documentation and icon under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/deed.es). You can use, modify and share the project, including for commercial purposes, provided you keep the [NOTICE](NOTICE) file and credit **A Industriosa**.

Z21, Roco, Fleischmann and all other names are trademarks of their respective owners. This project is independent of them. It uses the Z21 LAN protocol published by Roco.
