# Third party notices

NOTORYX M9 firmware includes the following open source software. Versions are
pinned in `platformio.ini`.

| Component | Version | Licence | Copyright |
| --- | --- | --- | --- |
| [MeshCore](https://github.com/meshcore-dev/MeshCore) | `companion-v1.19.0` (`a2921870`) | MIT | Copyright (c) 2025 Scott Powell / rippleradios.com |
| ed25519 (bundled with MeshCore, copied to `lib/ed25519`) | as in MeshCore | zlib | Copyright (c) 2015 Orson Peters |
| [RadioLib](https://github.com/jgromes/RadioLib) | 7.8.1 | MIT | Copyright (c) 2018 Jan Gromeš |
| [Arduino Cryptography Library](https://github.com/rweather/arduinolibs) (Crypto) | 0.4.0 | MIT | Copyright (C) 2015,2018 Southern Storm Software, Pty Ltd. |
| [RTClib](https://github.com/adafruit/RTClib) | 2.1.4 | MIT | Copyright (c) 2019 Adafruit Industries |
| [Adafruit BusIO](https://github.com/adafruit/Adafruit_BusIO) | 1.17.4 | MIT | Copyright (c) 2017 Adafruit Industries |
| [Melopero RV3028](https://github.com/melopero/Melopero_RV-3028_Arduino_Library) | 1.2.0 | MIT | Copyright (c) 2020 Melopero |
| [CayenneLPP](https://github.com/ElectronicCats/CayenneLPP) | 1.6.1 | MIT | Copyright © 2017 The Things Network |
| [ArduinoJson](https://github.com/bblanchon/ArduinoJson) | 7.4.3 | MIT | Copyright © 2014-2026, Benoit BLANCHON |
| [base64](https://github.com/Densaugeo/base64_arduino) | 1.4.0 | MIT | Copyright (c) 2016 Densaugeo |

The Arduino core for ESP32 and ESP-IDF, which every ESP32 Arduino firmware is
built on, carry their own licences (mostly Apache 2.0 and LGPL 2.1).

Meshtastic firmware (GPL 3.0) was used only as a source of hardware facts
about the ThinkNode M9. None of its code is included.

## MIT licence

Applies to each MIT component above, with that component's copyright line.

```
Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
```

## zlib licence (ed25519)

```
Copyright (c) 2015 Orson Peters <orsonpeters@gmail.com>

This software is provided 'as-is', without any express or implied warranty. In no event will the
authors be held liable for any damages arising from the use of this software.

Permission is granted to anyone to use this software for any purpose, including commercial
applications, and to alter it and redistribute it freely, subject to the following restrictions:

1. The origin of this software must not be misrepresented; you must not claim that you wrote the
   original software. If you use this software in a product, an acknowledgment in the product
   documentation would be appreciated but is not required.

2. Altered source versions must be plainly marked as such, and must not be misrepresented as
   being the original software.

3. This notice may not be removed or altered from any source distribution.
```
