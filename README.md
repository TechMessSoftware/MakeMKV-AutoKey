<h1 align="center">
  <img src="assets/makemkv-autokey-banner.png" alt="MakeMKV AutoKey — Keep your MakeMKV beta key up to date" width="620">
</h1>

MakeMKV AutoKey keeps the MakeMKV beta key up to date. It checks the [MakeMKV beta key forum](https://forum.makemkv.com/forum/viewtopic.php?f=5&t=1053), shows whether the installed key is current, and lets you apply a newly published key.

## Features

- Check for a beta key automatically when the app opens or check manually.
- Show the key's expiry date and whether it matches the key installed in MakeMKV.
- Back up the existing key settings and verify them after applying a new key.
- Detect MakeMKV and provide its official download or Linux setup link if it is not found.
- Check for app updates on launch and show a dismissible update notice when one is available.
- Free and open source under the [MIT License](LICENSE).

## Screenshots

<p align="center">
  <img src="assets/screenshots/screenshot1.png" alt="MakeMKV AutoKey home screen" width="260">
  <img src="assets/screenshots/screenshot2.png" alt="MakeMKV AutoKey settings and update screen" width="260">
  <img src="assets/screenshots/screenshot3.png" alt="MakeMKV AutoKey about screen" width="260">
</p>

## Platforms

![Windows](https://img.shields.io/badge/Windows-0078D4?logo=windows&logoColor=white) ![Linux](https://img.shields.io/badge/Linux-FCC624?logo=linux&logoColor=black) ![macOS](https://img.shields.io/badge/macOS-000000?logo=apple&logoColor=white)

MakeMKV AutoKey is a ground-up redesign of the original Windows-only project, with support for Windows, Linux, and macOS planned. On Windows, MakeMKV stores its key in the registry. On Linux and macOS, the app updates MakeMKV's `settings.conf`. If MakeMKV uses a custom settings folder, choose it in the app. Existing settings are backed up before they are changed.

## Build from source

Requires a C++17 compiler, CMake 3.21 or later, and Qt 6.5 or later with the Network and Widgets modules.

```bash
cmake -S . -B build
cmake --build build
```

## Original project

[TechMessFixed/MakeMKV_AutoKey_GUI](https://github.com/TechMessFixed/MakeMKV_AutoKey_GUI/tree/master)
