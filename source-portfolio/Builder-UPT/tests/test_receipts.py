from builder_upt.receipts import verify_artifact_receipt

def test_receipt_identity_target_digest_and_status():
    expected={"artifact_id":"app.exe", "target_id":"windows-x64", "digest":"abc"}
    assert verify_artifact_receipt(expected, {**expected, "status":"verified"})[0] == "ok"
    assert verify_artifact_receipt(expected, {**expected, "digest":"other", "status":"verified"})[0] == "mismatch"
    assert verify_artifact_receipt(expected, {**expected, "status":"pending"})[0] == "pending"
