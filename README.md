# CYD Cyberwatch

Dark, offline-first smartwatch-style firmware for the **ESP32-2432S028 (2.8-inch CYD)**.

## Features

- Pure black background with white text and muted grey secondary labels.
- Watch-style home screen and centered square app-launcher layout.
- Nine app tiles with drag-to-reorder interaction.
- App order is saved in ESP32 NVS and survives reboot.
- Wi-Fi and Bluetooth are not started in this initial offline-first firmware.

## Build and releases

GitHub Actions builds the merged `main` branch with PlatformIO. Each successful main-branch build publishes a GitHub Release containing:

- `cyd-cyberwatch-esp32-2432s028.bin`
- `SHA256SUMS.txt`

Open the repository's **Releases** tab to download the merged firmware.

## Hardware target

ESP32-2432S028 / 2.8-inch CYD, ILI9341 display, XPT2046 resistive touch. Board revisions can vary; touch calibration may need adjustment if coordinates are offset or inverted.
