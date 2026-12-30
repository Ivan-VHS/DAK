from __future__ import annotations

import shutil
from dataclasses import dataclass
from pathlib import Path
from typing import Callable

from . import __version__
from .hardware import collect_hardware_report
from .rpr_contract import CONTRACT_PATH, PROJECT_ROOT, load_contract

ROOT = PROJECT_ROOT
REAPER_ROOT = ROOT / "reaper"


@dataclass(frozen=True)
class IntegrationStatus:
    repository: str
    role: str
    state: str
    detail: str
    capability: str


def _status_rows() -> list[IntegrationStatus]:
    hardware = collect_hardware_report()
    try:
        contract_ok = load_contract().get("source_language") == "Reaper"
    except (OSError, ValueError, KeyError):
        contract_ok = False
    rpr_files = sorted(REAPER_ROOT.glob("*.rpr"))
    return [
        IntegrationStatus("Noi", "Playback core and product shell", "ACTIVE", f"Version {__version__}; FFplay/FFmpeg playback core", "Playback, queue, image pipeline, local preferences"),
        IntegrationStatus("Pytyliki", "Host capability and performance inventory", "LOCAL FALLBACK", f"In-process read-only host probe: {hardware.cpu_threads} CPU threads; {len(hardware.ffmpeg_hwaccels)} FFmpeg hardware API(s); standalone Pytyliki adapter is not connected", "Host inventory, bounded diagnostics, capability report; GPU/VRAM/thermal values remain unknown until a verified adapter supplies them"),
        IntegrationStatus("Reaper", "Normative pipeline logic and .rpr authoring", "ACTIVE" if contract_ok and rpr_files else "NEEDS FILES", f"{len(rpr_files)} local .rpr module(s); contract {'valid' if contract_ok else 'invalid'}", "Pipeline ordering, focus/optics/mod contracts, reproducible profiles"),
        IntegrationStatus("OPlague", "Codec/filter evidence and graphics capability negotiation", "LOCAL FALLBACK", f"Host utilities: NVIDIA {'found' if hardware.nvidia_smi else 'not found'}; Vulkan {'found' if hardware.vulkaninfo else 'not found'}; standalone OPlague adapter is not connected", "FFmpeg filter/codec evidence, visual pipeline and scope helpers; no unverified GPU renderer claims"),
        IntegrationStatus("VentuSample", "External audio-production owner", "BOUNDARY ONLY", "Audio production and mastering remain in VentuSample; Noi provides playback stream selection and A/V sync only", "Separate mastering, stems and production workflows; no audio-production module is bundled in Noi"),
        IntegrationStatus("DAK", "Native desktop and host integration", "ACTIVE", f"Host profile: {hardware.os_name} {hardware.architecture}; platform-aware config and packaging", "Desktop launch, platform paths, app lifecycle and native distribution"),
        IntegrationStatus("Kaskad", "Numerical/color transform verification", "ACTIVE", "Decimal Rec.709 luma and bounded quantization checks are available locally", "Deterministic color math, precision checks, LUT QC"),
        IntegrationStatus("DIND", "AI video/VFX planning and temporal QA", "CONTRACT READY", "RPR planning contracts are included; inference requires a separately installed approved provider", "Optics metadata, shot continuity, compositing and AI Video Scale host bridge"),
        IntegrationStatus("SAM", "Fail-closed release qualification", "ACTIVE", "Local release gate produces an evidence receipt; it never merges or publishes", "Quality gates, provenance, integrity and release readiness"),
    ]


def integration_statuses() -> list[IntegrationStatus]:
    return _status_rows()


def integration_report() -> dict[str, object]:
    rows = _status_rows()
    active = sum(row.state == "ACTIVE" for row in rows)
    return {
        "schema": "noi.ecosystem-report.v1",
        "product": "Noi",
        "version": __version__,
        "connected_repositories": len(rows),
        "active_adapters": active,
        "integrations": [row.__dict__ for row in rows],
        "studio_functions": [
            {"name": "CineCore Engine", "owner": "Reaper", "source": "reaper/noi_cinecore_engine.rpr"},
            {"name": "Visual Lab", "owner": "OPlague", "source": "reaper/noi_visual_lab.rpr"},
            {"name": "Motion & Frame Review", "owner": "Reaper", "source": "reaper/noi_motion_review.rpr"},
            {"name": "Studio Control", "owner": "Pytyliki", "source": "reaper/noi_studio_control.rpr"},
        ],
        "hardware": collect_hardware_report().as_dict(),
        "local_commands": {
            "reaper": shutil.which("reaper"),
            "dind": shutil.which("dind"),
            "pytyliki": shutil.which("pytyliki"),
            "oplague": shutil.which("oplague"),
            "ventusample": shutil.which("ventusample"),
        },
        "policy": "Adapters are explicit and local. No repository is cloned, mutated, or silently executed by Noi. A registered integration is not proof that the external application is installed.",
    }
