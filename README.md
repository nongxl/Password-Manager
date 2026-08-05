# Password Manager for ESP32 (M5Cardputer)

[English](README.md) | [中文](README_zh.md)

This repository is a fork and an extended version of the amazing original project [geo-tp/Password-Manager](https://github.com/geo-tp/Password-Manager). We would like to express our deepest gratitude to the original author for creating such an incredible foundation for the ESP32 platform!

**Additionally, this project deeply integrates the Chinese input method (IME) from the [micro-journal-wubi-v4-esp32](https://github.com/scateu/micro-journal-wubi-v4-esp32) project developed by [scateu](https://github.com/scateu). We pay our utmost respect and gratitude to him for providing such an efficient local IME implementation on the ESP32 platform!**

**This project addresses a major pain point of existing hardware password managers: the lack of batch import support.** Entering hundreds of passwords manually on a tiny keyboard is painful. This project solves that by allowing seamless bulk CSV imports directly from the SD card.

Furthermore, we've introduced several key optimizations:
- **Dynamic Search**: Instantly filter through hundreds of passwords.
- **Local Chinese Input Method (IME)**: Integrated Pinyin input method to type Chinese characters directly on the Cardputer.
- **Full Chinese Support (中文支持)**: Perfect rendering of UTF-8 Chinese characters and full UI translation localization.
- **Field Optimizations**: Streamlined fields and reduced memory footprints to support massive vaults (up to 500+ entries) without crashing.
- **UI Refinements & USB Keyboard Tool**: A new centered mini-keyboard icon menu serving as both an IME/keys diagnostic tool and an independent USB-HID keyboard with anti-clipping layouts.
- **Exit Controls**: All input prompts (including password editing) now unconditionally support physical Esc key press to discard changes and exit back immediately.

![](/image.jpg)

## Features

- **Batch CSV Import**: Import logins directly from SD card CSV file (`Title,Username,Email,Password,Website,Note`).
- **AES-128 Encryption**: All stored passwords are encrypted for security.
- **Storage on SD Card**: Encrypted password storage on an SD card for persistent data.
- **Chinese UI & Font Support**: Supports full Chinese UI translation and UTF-8 Chinese rendering.
- **Dynamic Multi-Field Search**: Press any character key in the entry list to open a search overlay filtering Title, Username, Email, Website, and Notes dynamically. 
- **USB Keyboard Emulation**: Plug into a PC to type passwords out automatically.
- **Update Settings on the Fly**: Modifying settings (Keyboard, Brightness, Theme Color, Language, Screen off, Vault lock) instantly applies.


## Setup & Compilation

You can compile this firmware easily using PlatformIO.

```bash
platformio run --target upload --upload-port <YOUR_COM_PORT>
```

**NOTE:** You can update a vault name by modifying the filename in the `/vaults/` folder; the file extension must remain `.vault`. **The master password used to create a vault cannot be modified.**
