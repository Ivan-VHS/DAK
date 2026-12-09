# Beelzebub AV for DuckOS

Beelzebub AV is a standalone Java 17+ user-space file scanner with a native Swing interface designed in the DuckOS Mora visual language (black, white and duck yellow). It is a new DuckOS application and is not a port of the similarly named Go honeypot/deception runtime.

## Build and run

~~~sh
./build.sh
java -jar build/beelzebub-av.jar
java -jar build/beelzebub-av.jar --scan "$HOME/Downloads"
./test.sh
~~~

DuckOS integration:

~~~sh
duckos beelzebub status
duckos beelzebub gui
duckos beelzebub scan "$HOME/Downloads"
~~~

The native workbench builds the JAR on first launch. It invokes javac and jar with a fixed argument vector, shell=False, and bounded timeouts. No third-party Java runtime libraries are required.

## Detection and response scope

- Recursive on-demand scan of a user-selected directory with file-count, depth, per-file, total-byte and wall-clock budgets.
- Streaming SHA-256 hashing and matching against the bundled/local indicator catalogue.
- Detection of the standard EICAR test string, including when it crosses an input-buffer boundary.
- Bounded ZIP inspection without extracting entries to disk; each entry is streamed through the same hash/EICAR/script checks.
- ZIP entry count, expanded-byte, per-entry and expansion-ratio limits. Nested archives are reported as incomplete rather than silently treated as clean.
- Conservative multi-token heuristics for suspicious commands in selected script extensions. Heuristic findings are labelled SUSPICIOUS, not confirmed malware.
- Optional monitoring of explicitly selected folders through Java WatchService.
- Explicit user-approved quarantine, SHA-256 verification at restore, collision-safe restoration, and no automatic deletion.
- Import of a local indicator list in SHA256|HIGH|label or SHA256|CRITICAL|label format.

The built-in SHA-256 list is intentionally empty: this source repository does not redistribute a maintained malware corpus. Import indicator lists only from a trusted source. Local indicator imports are not signed or authenticated by the application and are not publisher-verified threat intelligence.

## Data and boundaries

Data is stored under %LOCALAPPDATA%/DuckOS/BeelzebubAV on Windows, or $XDG_DATA_HOME/duckos/beelzebub-av (default ~/.local/share/duckos/beelzebub-av) on Linux/macOS.

This is a functional user-space scanner, not a kernel antivirus. WatchService observes selected directories and can miss transient events or writes outside those trees. The current release does not provide a kernel minifilter, process-execution blocking, memory/network/boot scanning, recursive nested-archive inspection, automatic disinfection, automatic signature updates, verified publisher trust verdicts, or a malware-prevention guarantee. A scan report includes explicit coverage fields; timeout, skipped files, read failures and exhausted budgets must be treated as incomplete, never as clean. Findings are evidence for review; quarantine is a reversible move, not disinfection.

## Verification

Run ./test.sh with JDK 17 or newer. The self-test covers EICAR matching across a read-buffer boundary and inside a ZIP member, local SHA-256 import, script heuristics, nested-archive incomplete coverage, symlink rejection, quarantine/restore integrity, and refusal to overwrite an existing destination.
