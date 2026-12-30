from pathlib import Path
import pytest
from builder_upt.errors import SafetyError
from builder_upt.models import BuildPlan, BuildStep
from builder_upt.executor import run_plan

def test_execution_requires_explicit_confirmation(tmp_path):
    plan=BuildPlan("builder-upt.build-plan.v1", "demo", "test", "verified", (BuildStep("version", (), "python", ("python", "--version")),))
    source=tmp_path/"src"; source.mkdir()
    with pytest.raises(SafetyError): run_plan(plan, source, output=tmp_path/"cache", confirm=False)

def test_execution_writes_receipt_to_external_cache(tmp_path):
    plan=BuildPlan("builder-upt.build-plan.v1", "demo", "test", "verified", (BuildStep("version", (), "python", ("python", "--version")),))
    source=tmp_path/"src"; source.mkdir()
    output=tmp_path/"cache"
    receipt=run_plan(plan, source, output=output, confirm=True)
    assert receipt["status"] == "succeeded"
    assert (output/"builder-upt-receipt.json").is_file()

def test_expected_artifact_is_verified_by_sha256(tmp_path):
    plan=BuildPlan("builder-upt.build-plan.v1", "demo", "test", "verified", (
        BuildStep("make", (), "python", ("python", "-c", "from pathlib import Path; import sys; Path(sys.argv[1]).write_bytes(b'abc')", str(tmp_path/"cache"/"sample.bin")), ("sample.bin",)),
    ))
    source=tmp_path/"src"; source.mkdir()
    output=tmp_path/"cache"
    receipt=run_plan(plan, source, output=output, confirm=True)
    assert receipt["artifacts"][0]["status"] == "verified"
    assert receipt["artifacts"][0]["digest"] == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"

def test_missing_expected_artifact_fails(tmp_path):
    plan=BuildPlan("builder-upt.build-plan.v1", "demo", "test", "verified", (
        BuildStep("noop", (), "python", ("python", "-c", "print('done')"), ("missing.bin",)),
    ))
    source=tmp_path/"src"; source.mkdir()
    with pytest.raises(Exception, match="Expected artifact is missing"):
        run_plan(plan, source, output=tmp_path/"cache", confirm=True)
