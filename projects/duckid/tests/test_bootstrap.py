from duckid.bootstrap import build_manifest


def test_manifest_is_private_webhook_free_and_scoped_to_repository_work():
    manifest = build_manifest("http://127.0.0.1:43123", "one-time-state")

    assert manifest["public"] is False
    assert manifest["default_events"] == []
    assert "hook_attributes" not in manifest
    assert manifest["redirect_url"] == "http://127.0.0.1:43123/manifest"
    assert manifest["setup_url"].endswith("/setup?state=one-time-state")
    assert manifest["default_permissions"]["metadata"] == "read"
    assert manifest["default_permissions"]["contents"] == "write"
    assert manifest["default_permissions"]["pull_requests"] == "write"
    assert manifest["default_permissions"]["issues"] == "write"
    assert manifest["default_permissions"]["actions"] == "read"
    assert manifest["default_permissions"]["workflows"] == "write"
