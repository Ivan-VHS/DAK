"""Download upstream model files after explicit research/evaluation licence review."""
from __future__ import annotations

import argparse
import os
from pathlib import Path

FASHN_CODE_REF = "194a30deb69ebf9acc445a13a8695a0d85aa16ea"


def main() -> int:
    parser = argparse.ArgumentParser(description="Download Moi's optional local FASHN VTON weights")
    parser.add_argument("--weights-dir", default=str(Path.home() / ".cache" / "dak" / "moi" / "weights"))
    parser.add_argument("--allow-research-evaluation", action="store_true", help="Confirm the parser's research/evaluation-only licence boundary.")
    args = parser.parse_args()
    if not args.allow_research_evaluation:
        parser.error("Review ai/README.md and the NVIDIA SegFormer licence, then pass --allow-research-evaluation only if your use is permitted.")

    weights_dir = Path(args.weights_dir).expanduser().resolve()
    weights_dir.mkdir(parents=True, exist_ok=True)
    dwpose_dir = weights_dir / "dwpose"
    dwpose_dir.mkdir(parents=True, exist_ok=True)
    os.environ.setdefault("HF_HOME", str(Path.home() / ".cache" / "dak" / "moi" / "huggingface"))

    try:
        from huggingface_hub import hf_hub_download
    except ImportError as exc:
        raise SystemExit("Install the optional AI requirements first; see ai/README.md.") from exc

    print("Downloading FASHN VTON v1.5 weights to the local user cache...")
    hf_hub_download("fashn-ai/fashn-vton-1.5", "model.safetensors", local_dir=str(weights_dir))
    for filename in ("yolox_l.onnx", "dw-ll_ucoco_384.onnx"):
        hf_hub_download("fashn-ai/DWPose", filename, local_dir=str(dwpose_dir))

    print("Warming the local human-parser cache. This component has separate NVIDIA SegFormer terms.")
    try:
        from fashn_human_parser import FashnHumanParser
        FashnHumanParser(device="cpu")
    except ImportError as exc:
        raise SystemExit("fashn-human-parser is missing; install ai/requirements-fashn-research.txt.") from exc

    print(f"Model files cached under: {weights_dir}")
    print(f"Inference source pinned to FASHN VTON code commit: {FASHN_CODE_REF}")
    print("The local server will run with HF_HUB_OFFLINE=1 and will not download weights during image processing.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
