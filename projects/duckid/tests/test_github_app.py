from duckid import github_app


def test_installation_token_is_cached_as_access_token(monkeypatch):
    monkeypatch.setattr(github_app, "create_app_jwt", lambda app_id, private_key: "signed-jwt")
    seen = {}

    def post_json(url, jwt_token):
        seen["url"] = url
        seen["jwt"] = jwt_token
        return {
            "token": "short-lived-installation-token",
            "expires_at": "2099-01-01T00:00:00Z",
            "permissions": {"contents": "write"},
            "repository_selection": "selected",
        }

    token = github_app.create_installation_token(
        "123", "456", "test-private-key", post_json=post_json
    )

    assert seen["url"].endswith("/app/installations/456/access_tokens")
    assert seen["jwt"] == "signed-jwt"
    assert token["access_token"] == "short-lived-installation-token"
    assert token["permissions"] == {"contents": "write"}
    assert token["repository_selection"] == "selected"
    assert token["expires_at"] > 0


def test_installation_token_rejects_non_numeric_ids():
    try:
        github_app.create_installation_token("app", "456", "key", post_json=lambda *_: {})
    except Exception as error:
        assert "numeric" in str(error).lower()
    else:
        raise AssertionError("Expected invalid App ID to fail.")
