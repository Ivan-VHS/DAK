import json
import zipfile
from builder_upt.packaging import create_portable_zip

def test_portable_package_filters_secrets_and_hashes(tmp_path):
    source=tmp_path/"src"; source.mkdir()
    (source/"app.txt").write_text("hello", encoding="utf-8")
    (source/".env").write_text("TOKEN=secret", encoding="utf-8")
    (source/"private.pem").write_text("PRIVATE KEY", encoding="utf-8")
    (source/"node_modules").mkdir(); (source/"node_modules"/"junk.txt").write_text("x")
    destination=tmp_path/"release"/"app.zip"
    result=create_portable_zip(source, destination, version="1.2.3", platform="linux", arch="x64")
    assert destination.exists() and result["sha256"]
    with zipfile.ZipFile(destination) as archive:
        names=set(archive.namelist())
        assert "app.txt" in names
        assert ".env" not in names and "private.pem" not in names
        assert "node_modules/junk.txt" not in names
        manifest=json.loads(archive.read("BUILDER-UPT-MANIFEST.json"))
        assert manifest["version"] == "1.2.3"
