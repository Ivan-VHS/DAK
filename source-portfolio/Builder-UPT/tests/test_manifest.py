import pytest
from builder_upt.errors import ManifestError
from builder_upt.manifest import validate_manifest


def valid():
    return {"schema":"builder-upt.project.v1", "name":"demo", "targets":[
        {"target_id":"linux-x64", "maturity":"partial", "steps":[
            {"step_id":"build", "argv":["cmake", "--build", "."], "dependencies":[]}
        ]}
    ]}

def test_valid_manifest():
    validate_manifest(valid())

def test_duplicate_target_rejected():
    value=valid(); value["targets"].append(value["targets"][0])
    with pytest.raises(ManifestError): validate_manifest(value)

def test_empty_command_rejected():
    value=valid(); value["targets"][0]["steps"][0]["argv"]=[]
    with pytest.raises(ManifestError): validate_manifest(value)
