# Source and credits

[Install Vice Air Radio](../README.md) · [Build and test Setup](../setup/README.md#build-and-test)

The [R5.4 Windows download](https://github.com/jon2281/Vice-Air-Radio/releases/tag/r5.4) includes the modified plugin source, installer source, offline tests and third-party notices in `Source`. The plugin includes DJ Nina guest routing, reconnect handling, a startup gain check and optional activity data for [Vodka Presence](https://github.com/jon2281/Vodka-Presence).

- **Radio** · Follow the [build notes](R5.4-BUILD.txt) to apply the [complete R5.4 patch](Custom-Radio-v2.0.0-to-Vice-Air-R5.4.patch.txt) to the pinned Custom Radio 2.0.0 commit. Alternatively, copy the contents of `Source/Radio` over that clean checkout. Pick one method.
- **Guest recordings** · [Nina and Leonida inventory](Voice-inventory.csv) and [synthesis credits](Studio-CREDITS.txt). The optional [Vice Air Studio creator](../Studio/README.md) ships with source and tests.
- **Studio hosts** · See the [host lines](R4-host-lines.json), [local reports](R4-local-lines.json), [render script](render.py) and [credits](Studio-CREDITS.txt).
- **Web player** · Build [RadioWeb.cs](RadioWeb.cs) from this directory in a Windows Command Prompt with .NET Framework 4.8.

```bat
%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe /nologo /optimize+ /debug- /platform:x64 /target:winexe /r:System.Windows.Forms.dll /out:RadioWeb.exe RadioWeb.cs
```

## What to test

Build the `vice_checks` target and run CTest as described in the build notes. The offline checks cover the plugin ABI, cutscene handling, character and activity signals, vehicle type and speed, ignition timing, exterior audio and queue recovery. The queue test uses a simulated sound device. For listening results and remaining checks, see [Testing](../docs/ROADMAP.md).

The optional bridge writes to local shared memory only when a companion has created the corresponding channel. The v5 channel remains compatible with older companions. The v6 and v7 channels add activity and motion data. Sharing to Discord is controlled in the separate companion.

## Credits

[Library authors and original license notices](../CREDITS.md) · [Git history based on Custom Radio](https://github.com/jon2281/GTA-6-Custom-Radio-Station/tree/vice-air)

Thanks to [kunaiss and the Custom Radio contributors](https://github.com/kunaiss/GTA-6-Custom-Radio-Station), VISE and [MathGus](https://mathgus.github.io/) for [the Linux host concept](https://github.com/kunaiss/GTA-6-Custom-Radio-Station/pull/80). Studio clips use [Kokoro-82M](https://huggingface.co/hexgrad/Kokoro-82M) and [kokoro-onnx](https://github.com/thewh1teagle/kokoro-onnx). Developed with assistance from OpenAI Codex. The game, music, web profiles and personal Discord settings are excluded.

The phone draws on [FruityMusic](https://github.com/hadobedo/FruityMusic) and adapts the [phone-kit](https://github.com/dazacode/phone-kit) approach under MIT, with thanks to vise-trailer and Palmshift.

Vice Air’s modified radio code is [GPL-3.0-or-later](../LICENSE), following the [upstream license](https://github.com/kunaiss/GTA-6-Custom-Radio-Station#license). Keep the credits and corresponding source with redistributed code. Third-party components keep their licenses. Game content and third-party voice recordings are outside this grant.
