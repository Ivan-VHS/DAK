# Beelzebub AV for DAK

Beelzebub AV is a standalone Java 17+ user-space file scanner with a native Swing interface designed in the DAK Mora visual language (black, white and duck yellow). It is a DAK host-side user-space application and is not a port of the similarly named Go honeypot/deception runtime.

## Build and run

```sh
./build.sh
java -jar build/beelzebub-av.jar
java -jar build/beelzebub-av.jar --scan "$HOME/Downloads"
java -jar build/beelzebub-av.jar --import-signatures ./trusted-feed.txt
java -jar build/beelzebub-av.jar --quarantine ./suspicious-file.bin
java -jar build/beelzebub-av.jar --quarantine-list
java -jar build/beelzebub-av.jar --restore <quarantine-uuid>
java -jar build/beelzebub-av.jar --help
./test.sh
```

DAK host CLI integration (the `duckos` command is a legacy compatibility name):

~~~sh
dak bav status
dak bav gui
dak bav scan "$HOME/Downloads"
~~~

- **Windows x64:** CI builds a portable app-image containing `BeelzebubAV.exe` (GUI) and `BAVCLI.exe` (console) with a bundled Java 21 runtime. It executes the packaged CLI's `--version`, `--help` and `--self-test` before publishing `BeelzebubAV-Windows-x64.zip`. This is a ZIP app-image, not an MSI installer.
- **Linux x64:** CI builds a `jpackage` app-image with a bundled Java 21 runtime, wraps the same launcher as `bin/BAVCLI`, runs the packaged `--version`, `--help` and `--self-test` checks, then publishes `BeelzebubAV-Linux-x64.tar.gz`.
- Both packages are portable user-space applications. Neither is a DAK OS installer or a bootable DAK image; the DAK-native package manager and full network-device datapath are not available yet. The Linux host firewall requires host `nftables` and explicit authorization.

## Quiet-defense decision layer

- Recursive on-demand scan of a user-selected directory.
- Streaming SHA-256 hashing and matching against built-in/local indicators.
- Exact byte-pattern signatures through a bounded Aho–Corasick matcher; matching continues across the 64 KiB input-buffer boundary.
- Detection of the standard EICAR test string, including when it crosses an input-buffer boundary.
- Conservative multi-token heuristics for suspicious commands in selected script extensions. Heuristic findings are labelled SUSPICIOUS, not confirmed malware.
- File reads use `NOFOLLOW_LINKS`; the scanner enforces its byte cap while streaming and rejects a scan if post-read size, modification time or available file identity changed. Such a file is reported as a scan failure, never silently as clean.
- Optional monitoring of explicitly selected folders through Java WatchService.
- Explicit user-approved quarantine with chunked AES-256-GCM authenticated encryption (64 KiB records with per-record tags), a random per-install key in the private BAV data directory, SHA-256 verification at restore, tamper rejection, collision-safe restoration, and no automatic deletion.
- Import of a local indicator list in SHA256|HIGH|label, SHA256|CRITICAL|label, hex:HEX_BYTES|HIGH|label or hex:HEX_BYTES|CRITICAL|label format. Exact byte patterns must be 2–128 bytes and contain no wildcard tokens.

The built-in signature list is intentionally empty: this source repository does not redistribute a maintained malware corpus. Import indicator lists only from a trusted source. Local text-feed imports are not signed or authenticated by the application. Byte-pattern rules are exact byte strings; wildcard/regex rules are not accepted. The signed `.bav` bundle verifier, publisher trust store, anti-rollback activation and automatic updater remain separate unfinished capabilities; the JSON schema alone does not verify a signature.

## Native 13-module center\n\nThe module catalog deliberately separates current functionality from roadmap items:\n\n| Module | State | Current boundary |\n|---|---|---|\n| On-demand scan | Available | Local user-space scan with bounded coverage and local indicators |\n| Real-time shield | Limited | WatchService for explicitly selected directories; no kernel file filter |\n| Behavioral analysis | Advisory-only | C11 risk/authorization contract; no automatic enforcement |\n| Quarantine / restore | Available | Explicit operator action, integrity checks and collision-safe restore |\n| Web / anti-phishing | Not implemented | No active DNS/HTTP or browser filtering adapter |\n| Mail / attachments | Not implemented | No mail-client or transport integration |\n| USB control | Not implemented | No system device-control adapter |\n| Signature updates | Limited | Manual local indicator import; trusted automatic bundle activation is pending |\n| Anti-rootkit / integrity | Not implemented | No kernel or boot-chain sensor |\n| Quiet / game mode | Not implemented | No system workload scheduler integration |\n| Sandbox | Not implemented | No verified process/container isolation |\n| Anti-ransomware | Not implemented | No system-wide behavioral sensor or rollback enforcement |\n| Startup control | Not implemented | No autostart/service/task monitor |\n\nThe UI never labels advisory or roadmap-only modules as active protection.\n\n## Integrated components

Data is stored under %LOCALAPPDATA%/DAK/BAV on Windows, or $XDG_DATA_HOME/dak/bav (default ~/.local/share/dak/bav) on Linux/macOS. The AES key is protected by directory/file permissions where the platform supports them; this is encryption at rest, not protection against an attacker already running as the same user or a compromised host.

This is a functional user-space scanner, not a kernel antivirus. WatchService observes selected directories and can miss transient events or writes outside those trees. The initial release does not provide a kernel minifilter, process-execution blocking, memory/network/boot scanning, automatic disinfection, automatic signature updates, publisher trust verdicts, or a malware-prevention guarantee. Findings are evidence for review; quarantine is an authenticated encrypted reversible move, not disinfection.

## Verification

Run ./test.sh with JDK 17 or newer. The self-test covers EICAR matching, local SHA-256 import, exact byte-pattern matching across a 64 KiB read boundary, script heuristics, PE header/entropy fixtures, symlink rejection, chunked AES-GCM quarantine, multi-chunk restore, collision refusal, ciphertext/tag tampering and restore-path tampering.
