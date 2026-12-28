"""Optional offline English voice draft. Requires an existing VoiceDesign installation."""

import base64
import math
import os
from pathlib import Path
import sys
import wave

os.environ["HF_HUB_OFFLINE"] = "1"
os.environ["TRANSFORMERS_OFFLINE"] = "1"
os.environ["HF_HUB_DISABLE_TELEMETRY"] = "1"


def render(output, text):
    import numpy as np
    from scipy.signal import resample_poly
    import torch
    from qwen_tts import Qwen3TTSModel

    path = Path(os.environ["VICEAIR_TTS_MODEL"])
    if not path.is_dir() or not path.is_absolute() or not torch.cuda.is_available():
        raise ValueError("Check the local VoiceDesign directory and CUDA.")
    model = Qwen3TTSModel.from_pretrained(
        str(path), device_map="cuda:0", dtype=torch.bfloat16,
        attn_implementation="sdpa", local_files_only=True, use_safetensors=True,
    )
    with torch.inference_mode():
        samples, rate = model.generate_voice_design(
            text=text, language="English", max_new_tokens=190,
            instruct="A warm adult British radio presenter with a playful dry wit. "
                     "Speak clearly at a conversational pace, with a gentle pause before the punchline.",
        )
    x = np.asarray(samples[0], dtype=np.float32).reshape(-1)
    if not rate or not len(x) or not np.isfinite(x).all():
        raise ValueError("Invalid audio.")
    div = math.gcd(rate, 48000)
    x = resample_poly(x, 48000 // div, rate // div)
    if not (4800 < len(x) <= 556800) or np.max(np.abs(x)) < 0.001:
        raise ValueError("Try a shorter line.")
    ramp = np.linspace(0, 1, 144)
    x[:144] *= ramp
    x[-144:] *= ramp[::-1]
    x *= min(0.88 / np.max(np.abs(x)), 0.08 / np.sqrt(np.mean(x * x)))
    pcm = np.rint(np.pad(x, (3360, 10560)) * 32767).astype("<i2")
    with output.open("xb") as raw, wave.open(raw, "wb") as out:
        out.setparams((1, 2, 48000, 0, "NONE", "NONE"))
        out.writeframes(pcm.tobytes())


if __name__ == "__main__":
    line = base64.b64decode(sys.stdin.buffer.readline(2048).strip(), validate=True).decode()
    dest = Path(sys.argv[1]).resolve()
    if not (4 <= len(line.split()) <= 24 and len(line) <= 185):
        raise ValueError("Use 4 to 24 words.")
    if dest.parent != (Path.cwd() / "drafts").resolve() or dest.suffix != ".wav":
        raise ValueError("Choose a new WAV in drafts.")
    render(dest, line)
