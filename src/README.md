# Source and credits

[Install Vice Air Radio](../README.md) · [Build and test Setup](../setup/README.md#build-and-test)

R5.2.1 combines the R5.2 plugin, the phone, Studio and After Hours in one installer. The [Windows release](https://github.com/jon2281/Vice-Air-Radio/releases/tag/r5.2.1) includes the corresponding source in `Source`, including the modified radio source, third-party notices and setup code.

- **Radio** · Follow the [build notes](R5.2-BUILD.txt) to apply the [complete patch](Custom-Radio-v2.0.0-to-Vice-Air-R5.2.patch.txt) to the specified upstream commit. The release also contains the modified files at `Source/Radio`. For this method, copy them over the pinned checkout so the two required upstream inputs remain in place.
- **Studio** · See the [host lines](R4-host-lines.json), [local reports](R4-local-lines.json), [render script](render.py) and [credits](Studio-CREDITS.txt).
- **Web player** · Build [RadioWeb.cs](RadioWeb.cs) from this directory in a Windows Command Prompt with .NET Framework 4.8.

```bat
%WINDIR%\Microsoft.NET\Framework64\v4.0.30319\csc.exe /nologo /optimize+ /debug- /platform:x64 /target:winexe /r:System.Windows.Forms.dll /out:RadioWeb.exe RadioWeb.cs
```

## Credits

Thanks to [kunaiss and the Custom Radio contributors](https://github.com/kunaiss/GTA-6-Custom-Radio-Station), VISE and [MathGus](https://mathgus.github.io/) for [the Linux host concept](https://github.com/kunaiss/GTA-6-Custom-Radio-Station/pull/80). Studio clips use [Kokoro-82M](https://huggingface.co/hexgrad/Kokoro-82M) and [kokoro-onnx](https://github.com/thewh1teagle/kokoro-onnx). Developed with assistance from OpenAI Codex. The game, music, web profiles and personal Discord settings are excluded.

The phone draws on [FruityMusic](https://github.com/hadobedo/FruityMusic) and adapts the [phone-kit](https://github.com/dazacode/phone-kit) approach under MIT, with thanks to vise-trailer and Palmshift.

Vice Air’s modified radio code is [GPL-3.0-or-later](../LICENSE), following the [upstream license](https://github.com/kunaiss/GTA-6-Custom-Radio-Station#license). Keep the credits and corresponding source with redistributed code. Third-party components keep their licenses. Game content and third-party voice recordings are outside this grant.
