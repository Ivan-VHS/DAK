# Potreby installer policy migration receipt v1

**Status:** PARTIAL — release selection, checksum policy, archive-entry safety and activation planning are represented in Reaper.
**Target:** `reaper/tools/install_release_policy.rpr`
**Compatibility sources retained:** `tools/install_potreby.py`, `tools/install_transaction.py`

## Ported

- Linux x86_64 platform admission (including the `amd64` alias).
- Published-release filtering: drafts rejected, previews accepted only by explicit request or exact tag, exact-tag selection, and latest published eligible release.
- GitHub release archive asset naming policy for `Potreby-<version>-Linux-x86_64.tar.gz`.
- SHA256SUMS entry selection, GNU binary-mode `*` filename marker and 64-hex digest validation.
- Archive path safety and rejection of symlinks, hardlinks, devices, FIFOs and unsupported entry types.
- Atomic activation preconditions, launcher preservation policy, action plan, rollback intent and explicit no-launch/no-mutation result.

## Host responsibilities retained

HTTP requests, timeouts, GitHub API decoding, asset downloads, SHA-256 calculation, tar/gzip decompression, archive byte streaming, real path resolution, device/inode checks, directory creation, temporary symlink creation, atomic rename, rollback and final CLI output remain host operations. The Reaper module only validates supplied evidence and returns a plan; it does not perform the install.

## Known gaps

- Release ordering compares canonical ISO publication timestamps lexically; the provider must normalize timestamps before passing them.
- Python `Path`, `tarfile`, `os.replace` and same-device semantics need a qualified cross-platform adapter; this package currently targets Linux x86_64 only.
- The Reaper fixture has been authored but not executed; checksum/archive differential fixtures have not yet been run against Python.
- The Python entry points and host operations remain the executable installer.

Do not retire the Python installer or transaction helper until Reaper HTTP/JSON, hashing, archive inspection and filesystem transaction adapters are qualified; full release fixtures pass; atomic rollback is proven under injected failures; and clean-host installation is verified without invoking Python.
