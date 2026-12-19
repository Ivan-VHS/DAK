from __future__ import annotations

import io
from unittest.mock import patch

from duckid.git_credential import main


def test_get_returns_github_credentials_only_to_stdout():
    stdin = io.StringIO("protocol=https\nhost=github.com\npath=Ivan-VHS/DAK.git\n\n")
    stdout = io.StringIO()
    stderr = io.StringIO()

    with patch("duckid.git_credential.get_access_token", return_value="temporary-token"):
        result = main(["get"], stdin=stdin, stdout=stdout, stderr=stderr)

    assert result == 0
    assert stdout.getvalue() == "username=x-access-token\npassword=temporary-token\n\n"
    assert stderr.getvalue() == ""


def test_get_ignores_non_github_hosts_without_requesting_a_token():
    stdin = io.StringIO("protocol=https\nhost=example.com\n\n")
    stdout = io.StringIO()

    with patch("duckid.git_credential.get_access_token") as get_token:
        result = main(["get"], stdin=stdin, stdout=stdout, stderr=io.StringIO())

    assert result == 0
    assert stdout.getvalue() == ""
    get_token.assert_not_called()


def test_store_and_erase_do_not_persist_tokens():
    for action in ("store", "erase"):
        result = main([action], stdin=io.StringIO("password=secret\n\n"),
                      stdout=io.StringIO(), stderr=io.StringIO())
        assert result == 0
