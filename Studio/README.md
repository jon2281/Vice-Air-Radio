# Vice Air Studio · Optional tools for R5.4

**Using R5.5 Preview?** Open the [updated guide for all 96 recordings and optional Ollama setup](https://github.com/jon2281/GTA-6-Custom-Radio-Station/blob/preview/vice-air-r5.5/Studio/README.md). The instructions below cover R5.4.

**Just want the radio?** You can leave Studio closed. The radio plays finished recordings from disk. It uses no language model or speech generator while you drive.

![Vice Air Studio with the guest takes loaded](../docs/studio.png)

## Listen or edit

Extract the full release ZIP to a writable local folder on Windows x64. Keep **Studio** beside **payload** and open **ViceAirStudio.exe**. The player reads the 28 Nina takes directly from the extracted package. Studio never starts the game or changes its installed files.

1. Choose a break and select **Listen**. The first four are the new After dark lines. **Read aloud** uses the default Windows voice to check wording.
2. To compare your own recording, select **Import WAV**. Use mono 48 kHz, 16-bit PCM, longer than 0.10 seconds and up to 11.99 seconds. Select **Choose** to keep a take.
3. **Save set** exports the selected recordings under a dated folder in **sets**. The three subfolders preserve radio breaks, event triggers and saved-song reactions. Exporting leaves the active radio unchanged. Keep your original package intact for updates.

Use **1–9** to listen, **Ctrl + 1–9** to choose, **Alt + Left/Right** to switch breaks and **Esc** to stop. Picks are stored in **choices.json**. Keep that file and the **imports**, **drafts** and **sets** folders if you move your work.

## Nina’s desk

![Nina’s desk with local AI off](../docs/desk.png)

- **Keep script** saves your own line locally. Start with 8–20 words. **Windows WAV** renders it with an installed Windows voice. Choose **Open drafts** to find the file, then import it for comparison.
- **Make a playlist** asks you to select the installed radio’s `vice-air-favorites.tsv` under `plugins\gta6-custom-radio`. This creates a private text list of up to eight saved songs. Your player account and in-game mixes stay unchanged.
- **Track facts** sends the typed artist and title to MusicBrainz only when you choose **Look up**. Review the linked recording. A release date can refer to a reissue.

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

<details>
<summary>What we measured on an RTX 5090</summary>

For context, two development runs on an RTX 5090 with the game closed made 5.8–7.8 seconds of speech in about 20–22 seconds. Board memory use rose about 4.8 GiB. Those measurements used Qwen3-TTS **Base** for the recorded pack. The optional public helper uses **VoiceDesign**, so its requirements and timing can differ. The 5090 is our high-end test machine. A minimum specification is still open.

</details>

## Optional local AI

**Enable local AI** is off by default. Turn it on in Nina’s desk if you already have the tools below. You can use either feature independently. Studio never downloads a model. Turn the switch off to use Windows speech again.

**Writing in R5.4.** Start [Ollama for Windows](https://ollama.com/download/windows) and run `ollama list` in PowerShell. If you already see `qwen3.5:4b`, use it as is. Otherwise, run `ollama pull qwen3.5:4b` once. Allow about 4 GB for the model in addition to [Ollama’s installation space](https://docs.ollama.com/windows). Pick one of seven themes, then select **Write drafts**. Studio sends the theme and writing instructions to `127.0.0.1:11434` and requests that the model unload after the job. Review the suggestions before saving. Drafts, playback history and your saved songs stay out of the prompt.

**Voice generation for experienced users.** The optional Python helper generates a new English presenter take from a written direction. Expect a different performance and voice from the recorded Nina pack. It uses no reference recording. Start with a short script and close demanding games before rendering. A model can use several GB of disk space, system memory and GPU memory. We tested with an RTX 5090. Minimum GPU requirements remain unverified.

1. Use an existing local environment with CUDA-enabled PyTorch, qwen-tts, NumPy and SciPy plus a complete local copy of Qwen3-TTS-12Hz-1.7B-VoiceDesign. Our test environment used Python 3.12, PyTorch 2.9.1 with CUDA 12.8 and qwen-tts 0.1.1. Other versions may also work.
2. In Windows user environment variables, set `VICEAIR_TTS_PYTHON` to the absolute path of your trusted environment’s **python.exe** and `VICEAIR_TTS_MODEL` to its local **VoiceDesign** model directory. Use local, unlinked paths. Restart Studio.
3. Enable local AI. **Render with Qwen** appears in place of **Windows WAV** if both variables are set. Select it to start one local Python process. The helper loads local weights, writes a 48 kHz WAV, then exits. **Listen** previews the result. Import it manually to include it in a set.

## Build and tests

Use a copy of the extracted package on Windows x64 with .NET Framework 4.8, WPF and System.Speech available. From PowerShell inside **Studio**, run the build script.

~~~powershell
.\Source\Build.ps1 -TestFolder "$PWD\checks"
~~~

This builds the desktop executable, runs the offline tests and puts the test program and example renders in **checks**. The optional commands below run further checks. Use a disposable copy for the first command because it creates an exported set and a sample draft. The last command requires a running local Ollama service.

~~~powershell
.\checks\StudioTests.exe --fixture "$PWD"
.\checks\StudioTests.exe --speech
.\checks\StudioTests.exe --drafts
~~~

The Studio source follows the repository’s GPL-3.0-or-later license. External software, optional models and speech recordings retain their respective terms.
