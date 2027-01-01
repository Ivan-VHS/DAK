# HYR replay host file provider — Duck v1

## Boundary

HYR encodes and decodes replay bytes in caller-owned memory. The Duck user-space host provider owns path selection, file permissions, bounded reads, durable writes and error mapping. No replay file operation belongs in the HYR simulation tick, a kernel driver, or an ambient-privilege service.

## Read path

1. Resolve a user-selected replay URI to an authorized file handle.
2. Query file size before allocation; reject files larger than HYR_REPLAY_MAX_BYTES.
3. Read exactly the declared bytes into caller-owned storage; treat short reads as failure.
4. Pass the byte span to hyr_replay_decode.
5. Report invalid version, invalid metadata, corrupt CRC and capacity errors distinctly.
6. Keep the original bytes immutable during decode and release the host buffer after the consumer finishes.

## Save path

1. Validate metadata and caller-provided frame/checkpoint arrays with the HYR encoder.
2. Encode to a bounded memory buffer; do not hold a file lock during simulation.
3. Write to a new temporary file in the destination directory.
4. Flush the file, close it, then atomically replace the selected destination where the filesystem supports it.
5. Preserve the old file if any earlier operation fails; report the actual durability level.
6. Never elevate privileges, overwrite another user's file without consent, or infer destination names from embedded replay data.

## Capability and error contract

The provider must be explicitly granted read or write access to the selected path. A missing capability, denied access, short read, short write, disk-full event, flush failure, rename failure and unsupported atomic-replace operation must remain distinguishable. A provider receipt should include the exact source commit, OS/architecture, file byte count and replay digest.

## Determinism boundary

Filesystem timestamps, file names and write timing are not simulation inputs. They must not affect ticks, state hashes, input sequence numbers or replay contents. Duck does not reinterpret game commands and does not provide an authenticated network identity merely because a replay file passes CRC32.

## Status

This is a host-provider contract, not a completed filesystem adapter or kernel implementation.