# Vice Air Radio credits

[mastersword64](https://github.com/mastersword64/GTA6-FM) created GTA6-FM. [kunaiss and the Custom Radio contributors](https://github.com/kunaiss/GTA-6-Custom-Radio-Station/tree/v2.0.0) built the PC port and the radio code Vice Air builds on. [jon2281](https://github.com/jon2281) prepared the R5.5 changes on December 30, 2026.

Thank you to gcardoso93 for radio metadata and playback fixes, Switchbladd for the native settings and controls, JaredWogan for threaded audio support, and Mbappinho for media session handling. See the [original acknowledgments](https://github.com/kunaiss/GTA-6-Custom-Radio-Station/blob/v2.0.0/README.md#credits) and [contributors](https://github.com/kunaiss/GTA-6-Custom-Radio-Station/graphs/contributors). The phone draws inspiration from [FruityMusic by hadobedo](https://github.com/hadobedo/FruityMusic). Thanks to vise-trailer and Palmshift for the handset approach and [MathGus](https://github.com/kunaiss/GTA-6-Custom-Radio-Station/pull/80) for the Linux host concept.

## Libraries and tools

| Component | Author and use | License |
| --- | --- | --- |
| [VISE](https://github.com/letilav0/VISE) | letilav0, game interface and SDK | [MIT](Source/LICENSE-VISE.txt) |
| [ViceHook](https://github.com/0x000NULL/vicehook) | Ethan Aldrich, SDK and radio interface helpers | [MIT](Source/LICENSE-ViceHook.txt) |
| [phone-kit](https://github.com/dazacode/phone-kit) | dazacode, adapted handset and input handling | [MIT](licenses/phone-kit-MIT.txt) |
| [MinHook](https://github.com/TsudaKageyu/minhook) and HDE | Tsuda Kageyu and Vyacheslav Patkov | [BSD notices](Source/LICENSE-MinHook.txt) |
| [dr_mp3, dr_flac, dr_wav](https://github.com/mackron/dr_libs) and [stb_vorbis](https://github.com/nothings/stb) | David Reid and Sean Barrett, audio decoding. The MP3 code also includes [minimp3](https://github.com/lieff/minimp3). | [Decoder notices](licenses/Audio-decoders.txt) |
| [windows-sys and windows-link](https://github.com/microsoft/windows-rs) | Microsoft, Windows bindings for the radio’s Rust interface | [MIT](Source/LICENSE-Windows-RS.txt) |
| Radio native UI | Custom Radio contributors, menu rendering | [GPL](Source/LICENSE-NativeUI.txt) |

[Source fork](https://github.com/jon2281/GTA-6-Custom-Radio-Station/tree/vice-air) · [Build instructions](BUILD-VICE-AIR.md) · [Radio license](LICENSE)

The modified radio code is GPL-3.0-or-later. Keep the notices and the corresponding source available with distributed builds. The game and third-party media remain subject to their own terms.

## Presenters and optional tools

DJ Nina is an original fictional presenter. Sound and [Qwen3-TTS](https://huggingface.co/Qwen/Qwen3-TTS-12Hz-1.7B-Base) were used to produce her recordings. Other studio voices use [Kokoro-82M](https://huggingface.co/hexgrad/Kokoro-82M) and [kokoro-onnx](https://github.com/thewh1teagle/kokoro-onnx). See the [voice credits](Source/Studio-CREDITS.txt), [recording inventory](Source/Voice-inventory.csv) and [optional Studio source](Studio/README.md). Development used OpenAI Codex.

[Wilnox23](https://github.com/Wilnox23/Tenet-VI) created Tenet-VI, the basis of the optional [Vice Rewind integration](https://github.com/jon2281/Vice-Rewind-Source). The radio works independently. No endorsement by Rockstar Games, Take-Two Interactive or the original authors is implied.

## R5.5.1 update

Changes by jon2281, January 2027. Setup, VISE 1.2.5 menu support, host timing, Vice Air Check and the shared Windows report utility. AI tools assisted with code, documentation and diagrams. The example reports contain made-up data.
