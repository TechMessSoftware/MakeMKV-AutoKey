<h1 align="center">
  <img src="assets/makemkv-autokey-banner.png" alt="MakeMKV AutoKey — beta key updater" width="620">
</h1>

## 🔑 About

MakeMKV-AutoKey helps keep your MakeMKV beta key up to date. The beta key changes monthly, and a new key may take a few days to be posted. The app checks the [MakeMKV beta key forum](https://forum.makemkv.com/forum/viewtopic.php?f=5&t=1053), shows the key's published expiry date, and lets you apply a new key to MakeMKV.

## ✨ Features

- 🔎 Compare the published key with the one currently installed and show its expiry date.
- 🛡️ Apply keys with confirmation or opt-in automatic updates, with backup and read-back verification.
- ⏱️ Check on launch or manually, and store the last key pulled to detect changes.
- 🔔 Show a system-tray notification when a new key is available, where supported.
- 🌍 Planned to run on Windows, Linux, and macOS.
- 💚 100% open source under the [MIT License](LICENSE).
- 📥 Detect MakeMKV and link to the official installer or Linux setup guide if it is missing.

## 💻 Platforms (planned)

![Windows](https://img.shields.io/badge/Windows-0078D4?logo=windows&logoColor=white) ![Linux](https://img.shields.io/badge/Linux-FCC624?logo=linux&logoColor=black) ![macOS](https://img.shields.io/badge/macOS-000000?logo=apple&logoColor=white)

This is a ground-up redesign of the original Windows-only project. On Windows, the key is stored in the MakeMKV registry settings. On macOS and Linux, it is written to MakeMKV's `settings.conf`; use **Choose folder** if MakeMKV uses a custom settings directory. Existing settings are backed up before they are changed.

When enabled, the app checks once on launch. It stores the last published key and check time locally; you can also check manually at any time.

## 🧑‍💻 Run locally

Requires a C++17 compiler, CMake 3.21 or later, and Qt 6.5 or later with the Widgets module.

```bash
cmake -S . -B build
cmake --build build
```

## 🔗 Original project

[TechMessFixed/MakeMKV_AutoKey_GUI](https://github.com/TechMessFixed/MakeMKV_AutoKey_GUI/tree/master)
