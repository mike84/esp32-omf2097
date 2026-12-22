# Source credits and usage terms

This project integrates existing game code with an ESP32-S3 board adapter. Build tools retrieve the pinned upstream sources locally. Preserve their notices and check the terms of each component before distributing a combined build. No rights to third-party artwork, sound, game data or trademarks are granted here.

- [ESP32 arcade platform](https://github.com/mike84/esp32-arcade-platform/tree/2a8aa0717eb95d573542c16a35d4150366a2a5af) provides the wiring profiles, driver generation and partition layout. Its [source lock](https://github.com/mike84/esp32-arcade-platform/blob/2a8aa0717eb95d573542c16a35d4150366a2a5af/sources.json) identifies recrof’s Quake-ESP32S3 display sources and Duke3D-ESP32S3 codec setup. Neither game’s data is needed.
- [AlisterT/openjazz at a1626f4edd](https://github.com/AlisterT/openjazz/tree/a1626f4edd4a7af72c54103021790c56d8ecfced) — libxmp tracker decoder in ext/xmp.
- [OpenOMF](https://github.com/omf2097/openomf/tree/f77792a96d8b7db119b6d867a9a2f4b6034d0163) supplied format references, pilot stats and scaling guidance. See the included [OpenOMF notice](OpenOMF-LICENSE). This port uses its own fight loop.
- Daniel Hepper’s public-domain 8×8 glyphs via Retro-Go.
