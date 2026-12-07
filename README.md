
# Blynk C++ Library

[![GitHub version](https://img.shields.io/github/release/Blynk-Technologies/blynk-library.svg)](https://github.com/Blynk-Technologies/blynk-library/releases/latest)
[![GitHub download](https://img.shields.io/github/downloads/Blynk-Technologies/blynk-library/total.svg)](https://github.com/Blynk-Technologies/blynk-library/releases/latest)
[![GitHub issues](https://img.shields.io/github/issues/Blynk-Technologies/blynk-library.svg)](https://github.com/Blynk-Technologies/blynk-library/issues)
[![License](https://img.shields.io/badge/license-MIT-blue.svg)](https://github.com/Blynk-Technologies/blynk-library/blob/master/LICENSE)

If you like **Blynk** - give it a star, or fork it and contribute!
- [![GitHub stars](https://img.shields.io/github/stars/Blynk-Technologies/blynk-library.svg?label=Star)](https://github.com/Blynk-Technologies/blynk-library/stargazers)
- [![GitHub forks](https://img.shields.io/github/forks/Blynk-Technologies/blynk-library.svg?label=Fork)](https://github.com/Blynk-Technologies/blynk-library/network)
__________

[![SWUbanner](https://raw.githubusercontent.com/vshymanskyy/StandWithUkraine/main/banner-direct.svg)](https://vshymanskyy.github.io/StandWithUkraine)

#### Blynk is a unique IoT platform for connecting any hardware to the cloud, designing apps to control them, and managing your deployed products at scale.

- With Blynk Library you can connect **over 400 hardware models** (including ESP8266, ESP32, NodeMCU, all Arduinos, Raspberry Pi, Particle, Texas Instruments, etc.) to the Blynk Cloud.

- With Blynk apps for **iOS** and **Android** apps you can easily drag-n-drop graphic interfaces for any DIY or commercial project. It's a pure WYSIWYG experience: no coding on iOS or Android required. 

- Hardware can connect to Blynk Cloud over the Internet using hardware connectivity available on your board (like ESP32), or with the use of various shields (Ethernet, WiFi, GSM, LTE, etc). Blynk Cloud is available for every user of Blynk **for free**.

![Blynk Banner](https://github.com/blynkkk/blynkkk.github.io/raw/master/images/GithubBanner.jpg)

## Downloads

**Blynk [Arduino Library](https://github.com/Blynk-Technologies/blynk-library/releases/latest)**

**Blynk Mobile App: 
[<img src="https://cdn.simpleicons.org/googleplay/363636/d1d1d1" width="18" height="18" /> Google Play](https://play.google.com/store/apps/details?id=cloud.blynk) | 
[<img src="https://cdn.simpleicons.org/apple/363636/d1d1d1" width="18" height="18" /> App Store](https://apps.apple.com/us/app/blynk-iot/id1559317868)**

## Quickstart: Arduino + Ethernet shield

* Download the Blynk app ([App Store](https://apps.apple.com/us/app/blynk-iot/id1559317868), [Google Play](https://play.google.com/store/apps/details?id=cloud.blynk))
* Get the Auth Token from the app
* Import this library to Arduino IDE. Guide [here](http://arduino.cc/en/guide/libraries)
* In Arduino IDE, select `File -> Examples -> Blynk -> Boards_Ethernet -> Arduino_Ethernet`
* Update Auth Token in the sketch and upload it to Arduino
* Connect your Arduino with Ethernet shield to the internet

When you are connected - check the included examples on how to use different types of connections (transports) and explore Blynk features. You can combine any example for your hardware + transport + features.

### Security note

Most transports (`BlynkSimple*.h` without the `_SSL` suffix) connect over **plain TCP** (port `80` by default).
This means the Auth Token and all data are sent **unencrypted**. Use an `_SSL` transport (i.e. `BlynkSimpleEsp32_SSL.h`, `BlynkSimpleEsp8266_SSL.h`)
or Blynk.Edgent whenever your hardware supports it.

## Documentation and other helpful links

[The list of supported hardware](https://docs.blynk.io/en/blynk.edgent-firmware-api/supported-boards) - supported boards, Ethernet, WiFi, Cellular...  
[Full Blynk Documentation](https://docs.blynk.io) - a complete guide on Blynk features  
[Community (Forum)](http://community.blynk.cc) - join a 500,000 Blynk community to ask questions and share ideas  
[Code Examples Browser](http://examples.blynk.cc) - browse examples to explore Blynk possibilities  
[Official Website](https://blynk.io)

**Social Media:**

[Facebook](https://www.fb.com/blynkapp) | 
[Twitter](https://twitter.com/blynk_app) | 
[Youtube](https://www.youtube.com/blynk) | 
[Instagram](https://www.instagram.com/blynk.iot/) | 
[LinkedIn](https://www.linkedin.com/company/b-l-y-n-k/)

## Contributing
We accept contributions from our community: stability bugfixes, new hardware support, or any other improvements.

### License
This project is released under The MIT License (MIT)
