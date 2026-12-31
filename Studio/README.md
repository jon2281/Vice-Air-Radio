# Vice Air Studio · R5.5 Preview

**Just here to listen?** Leave DJ Nina checked in Setup. Enable **DJ Nina (British)** in Playback → DJ Nina & AI Desk. The recordings work with Studio closed.

Keep the extracted **Studio** and **payload** folders side by side in a place where you can save files. Run **ViceAirStudio.exe** once. That registers this copy for **Open AI Desk** in Vice Air. Keep your program files in place. If you move Studio, open it again from the new location.

## Listen and compare

Select a cue and choose **Listen**. Choose **Compare versions** to hear the Original, Encore and Bonus takes for that cue. There are 32 cues with three takes each. **Play all 12 rewinds** auditions the rewind reactions. Press **Esc** to stop. Reports and spoken song names use their own voices.

Try **Import WAV** for your own performance. Use 48 kHz mono 16-bit PCM, longer than 0.10 seconds and shorter than 12 seconds. Pick **Choose** and then **Save set** to export a dated copy of the selected takes. Keep your original ZIP. Exporting leaves the game unchanged.

## Set up the optional writer

1. Choose **Nina’s desk → Set up AI writer**. Studio checks Ollama on this computer at `127.0.0.1:11434`. If it is already installed but stopped, start Ollama and check again.
2. Use a detected writer. The smaller [Qwen 4B](https://ollama.com/library/qwen3.5:4b) is the first choice. The larger [Qwen 27B](https://ollama.com/library/qwen3.8:27b) needs substantially more memory and storage. Studio recognizes these specific local tags. Leave your other models in place.
3. If you need Ollama, you can approve the Windows installation or use the [official Windows installer](https://ollama.com/download/windows). After it starts, check again. Download a model only if you need it. The setup screen shows progress. The installer and model downloads require internet access.
4. Choose **Use this writer**. With the game closed, choose a theme, press **Write drafts** and pick a line to edit. **Ideas** uses built-in material and works without Ollama. A batch can fall back to prepared material when new lines repeat or fail the writing checks.

![Writer setup showing two installed local models](../docs/writer-ready.png)

For **Draft after play**, leave Studio open through the end of the game. It uses a theme from recent radio cues. Read the results in the Inbox. The game can display up to three recent lines under **Playback → Latest drafts**. Use Left and Right to browse. New text stays off air. You choose what to record or import. The optional private next-drive recording experiment is outside this preview.

## Hardware recommendations

**Playing Nina’s recordings needs no AI hardware.** The game plays audio files. Leave Studio closed if you just want the radio.

| What you want | What to use | Hardware |
| --- | --- | --- |
| Listen in the car | Keep **DJ Nina** checked in Setup | No extra GPU requirement |
| Preview your own script | **Windows WAV** or an imported voice recording | An installed Windows voice or your WAV file |
| Get ideas for new jokes | Ollama with [Qwen 4B](https://ollama.com/library/qwen3.5:4b) | CPU with enough RAM, or a compatible GPU for faster writing |
| Generate a new spoken take | Optional Qwen3-TTS VoiceDesign helper | Our current helper requires an NVIDIA GPU with CUDA |

**Does Ollama need NVIDIA?** It can run on the [CPU, GPU or both](https://docs.ollama.com/faq). On Windows it supports NVIDIA, selected AMD Radeon cards and additional compatible GPUs through Vulkan. Performance depends on memory and drivers. Check [Ollama’s GPU list](https://docs.ollama.com/gpu) for your card. CPU writing can take longer.

Writing a joke produces text. The optional voice tool creates a new performance. Nina’s recorded voice is already in the pack.

## Optional voice experiments

Use **Windows WAV** to hear wording with a Windows voice. Experienced users with a local Qwen3-TTS VoiceDesign environment can set `VICEAIR_TTS_PYTHON` to the absolute path of its Python executable and `VICEAIR_TTS_MODEL` to the absolute path of the downloaded VoiceDesign folder. The helper in `Source/OptionalVoice.py` uses local files, CUDA, PyTorch, qwen-tts, SciPy and NumPy. Restart Studio after changing those variables. VoiceDesign makes a fresh interpretation. The matching performances in this pack are already recorded.

## Keep your work

Back up `choices.json`, imports, sets and drafts before replacing Studio. Keep these personal files out of public ZIPs. For development, work on a copy. Run `.\Source\Build.ps1` from this Studio directory in PowerShell with .NET Framework 4.8 installed. The build runs offline tests before it writes a new executable. Rebuilt binaries require the [radio verification steps](../BUILD-VICE-AIR.md).

[First drive](../README.md) · [Recording credits](../CREDITS.md) · [Back to the radio](https://github.com/jon2281/GTA-6-Custom-Radio-Station)
