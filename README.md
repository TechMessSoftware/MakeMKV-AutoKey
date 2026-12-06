<h1 align="center">
  <img src="assets/makemkv-autokey-banner.png" alt="MakeMKV AutoKey" width="560">
</h1>

<p align="center"><strong>Keep your MakeMKV beta key up to date.</strong></p>

<p align="center">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-2ea44f" alt="MIT License"></a>
  <img src="https://img.shields.io/badge/platforms-Windows%20%7C%20Linux%20%7C%20macOS-1769aa" alt="Windows, Linux, and macOS supported">
</p>

<p align="center">
  <a href="https://github.com/TechMessSoftware/MakeMKV-AutoKey/actions/workflows/build-windows.yml"><img src="https://github.com/TechMessSoftware/MakeMKV-AutoKey/actions/workflows/build-windows.yml/badge.svg?branch=main" alt="Windows build status"></a>
  <a href="https://github.com/TechMessSoftware/MakeMKV-AutoKey/actions/workflows/build-linux.yml"><img src="https://github.com/TechMessSoftware/MakeMKV-AutoKey/actions/workflows/build-linux.yml/badge.svg?branch=main" alt="Linux build status"></a>
  <a href="https://github.com/TechMessSoftware/MakeMKV-AutoKey/actions/workflows/build-macos.yml"><img src="https://github.com/TechMessSoftware/MakeMKV-AutoKey/actions/workflows/build-macos.yml/badge.svg?branch=main" alt="macOS build status"></a>
</p>

MakeMKV AutoKey checks the [MakeMKV beta key forum](https://forum.makemkv.com/forum/viewtopic.php?f=5&t=1053), compares the published key with the one installed, and lets you apply a new key when it becomes available.

## Features

| | |
|---|---|
| 🔎 **Key status** | Check on launch or manually, and see whether the installed key is current. |
| 📅 **Expiry details** | See the published key's expiry date and when the latest key was retrieved. |
| 🛡️ **Safe updates** | Back up existing settings and verify them after applying a key. |
| 📥 **MakeMKV setup** | Detect MakeMKV and open its official download or Linux setup guide if needed. |
| 🔔 **App updates** | Check for releases on launch and dismiss an update notice when one is available. |
| 💚 **Open source** | Free to use and licensed under the [MIT License](LICENSE). |

## Screenshots

<table align="center">
  <tr>
    <td align="center"><img src="assets/screenshots/screenshot1.png" alt="Home screen" width="260" height="273"><br><sub>Home</sub></td>
    <td align="center"><img src="assets/screenshots/screenshot2.png" alt="Settings and app update screen" width="260" height="273"><br><sub>Settings</sub></td>
    <td align="center"><img src="assets/screenshots/screenshot3.png" alt="About screen" width="260" height="273"><br><sub>About</sub></td>
  </tr>
</table>

## Platforms

MakeMKV AutoKey supports Windows, Linux, and macOS. MakeMKV stores its key in the Windows registry; on Linux and macOS, AutoKey updates MakeMKV's `settings.conf`. If MakeMKV uses a custom settings folder, select it in the app. Existing settings are backed up before changes are made.

Automated builds produce a standalone Windows x86_64 executable, a Linux x86_64 AppImage, and macOS disk images for Apple silicon (arm64) and Intel (x86_64).

## Build from source

You'll need a C++17 compiler, CMake 3.21 or later, and Qt 6.5 or later with the Network and Widgets modules.

```bash
cmake -S . -B build
cmake --build build
```

## Credits

Credit for MakeMKV belongs to its creator and maintainers. MakeMKV AutoKey is an independent project and is not affiliated with or endorsed by MakeMKV. Visit the [MakeMKV website](https://www.makemkv.com/) and consider purchasing a license to support its development. This project does not claim ownership of MakeMKV.

## Original project

[TechMessFixed/MakeMKV_AutoKey_GUI](https://github.com/TechMessFixed/MakeMKV_AutoKey_GUI/tree/master)
