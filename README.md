# Cutie QR Scanner

A simple, Cutie-styled QR code scanner using **Qt6 Multimedia** for live camera capture and **zxing-cpp** (`libzxing-dev`) for QR decoding.

## Project Layout

- `src/qrscanner.h/.cpp` — C++ singleton (`Cutie.QrScanner 1.0` -> `QrScanner`) that manages `QCamera` / `QMediaCaptureSession`, throttles frames to ~4 FPS, decodes QR codes via `ZXing::ReadBarcode`, supports scanning from image files, copies results to clipboard, and tracks recent scans.
- `src/qml/main.qml` — Live camera viewfinder (`VideoOutput`) with framing overlay, camera flip/pause, image picker, smart result actions (Copy / Open Link), and recent scans history.
- `src/main.cpp` — Minimal Qt/QML entry point.

## Build

```bash
# Install zxing-cpp on Debian/Ubuntu:
# sudo apt install libzxing-dev qt6-multimedia-dev
cmake -B build
cmake --build build
```
