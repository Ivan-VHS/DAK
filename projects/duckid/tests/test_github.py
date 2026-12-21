from duckid.github import (
    ACCESS_TOKEN_URL,
    DEVICE_CODE_URL,
    DeviceAuthorization,
    begin_device_authorization,
    wait_for_device_token,
)


def test_begin_device_authorization_uses_the_configured_client():
    calls = []

    def post(url, values):
        calls.append((url, values))
        return {
            "device_code": "device-secret",
            "user_code": "ABCD-EFGH",
            "verification_uri": "https://github.com/login/device",
            "expires_in": 900,
            "interval": 5,
        }

    result = begin_device_authorization("client-id", "read:user", post_form=post)

    assert result.user_code == "ABCD-EFGH"
    assert calls == [(DEVICE_CODE_URL, {"client_id": "client-id", "scope": "read:user"})]


def test_device_flow_waits_for_authorization_then_returns_token():
    responses = iter(
        [
            {"error": "authorization_pending"},
            {"error": "slow_down"},
            {"access_token": "test-token", "token_type": "bearer"},
        ]
    )
    calls = []
    sleeps = []

    def post(url, values):
        calls.append((url, values))
        return next(responses)

    authorization = DeviceAuthorization(
        device_code="temporary-device-code",
        user_code="ABCD-EFGH",
        verification_uri="https://github.com/login/device",
        expires_in=120,
        interval=2,
    )
    result = wait_for_device_token(
        "client-id",
        authorization,
        post_form=post,
        sleep=sleeps.append,
        monotonic=lambda: 0.0,
    )

    assert result["access_token"] == "test-token"
    assert [url for url, _ in calls] == [ACCESS_TOKEN_URL] * 3
    assert sleeps == [2, 2, 7]
    assert calls[0][1]["grant_type"] == (
        "urn:ietf:params:oauth:grant-type:device_code"
    )


def test_device_flow_rejects_provider_denial():
    authorization = DeviceAuthorization(
        device_code="temporary-device-code",
        user_code="ABCD-EFGH",
        verification_uri="https://github.com/login/device",
        expires_in=120,
        interval=1,
    )

    def post(_url, _values):
        return {"error": "access_denied"}

    try:
        wait_for_device_token(
            "client-id",
            authorization,
            post_form=post,
            sleep=lambda _seconds: None,
            monotonic=lambda: 0.0,
        )
    except Exception as error:
        assert "denied" in str(error).lower()
    else:
        raise AssertionError("Expected provider denial to be reported.")
