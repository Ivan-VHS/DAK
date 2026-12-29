from pathlib import Path
import pytest
from builder_upt.errors import SafetyError
from builder_upt.safety import validate_command, safe_output_root, clean_environment, validate_relative_artifact

def test_shell_is_blocked_by_default():
    with pytest.raises(SafetyError): validate_command(["bash", "-c", "echo unsafe"])

def test_direct_tool_is_allowed():
    validate_command(["cmake", "--build", "."])

def test_source_tree_cannot_be_used_as_output(tmp_path):
    project=tmp_path/"source"; project.mkdir()
    with pytest.raises(SafetyError): safe_output_root(tmp_path/"cache", project, project/"build")

def test_env_injection_variables_are_removed():
    env=clean_environment({"PATH":"/bin", "LD_PRELOAD":"evil.so", "PYTHONPATH":"/tmp"})
    assert "LD_PRELOAD" not in env and "PYTHONPATH" not in env
    assert env["PYTHONNOUSERSITE"] == "1"

def test_artifact_path_traversal_is_blocked(tmp_path):
    with pytest.raises(SafetyError): validate_relative_artifact(tmp_path, "../../outside")
