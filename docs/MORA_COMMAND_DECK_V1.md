# Mora Command Deck v1

Mora's native desktop shell exposes a keyboard-first command surface through
Ctrl+K. The deck searches navigation destinations and launchable catalogue
entries without switching the current page first.

## User behavior

- Ctrl+K opens a centered, modal command surface.
- An empty query shows the pinned navigation actions.
- Typing filters by title, identifier, aliases, category and description.
- All query tokens must match; exact and prefix matches rank above substring
  and subsequence matches.
- Up/Down changes the selected result, Enter activates it, and Escape closes
  the deck.
- Navigation actions use Mora's existing page router.
- Application actions are sourced only from entries already marked
  launchable by the validated application catalogue.

## Execution boundary

Search and ranking are deterministic and local. The command deck does not
contact a remote model, execute shell text, infer privileged intent or bypass
the application launch policy. A catalogue entry that is present but not
launchable is not offered as an executable action. App activation delegates to
the existing openApplication path, preserving its native-action and
user-initiated process-launch checks.

The command deck is a desktop-shell convenience, not a kernel service or proof
of a native kernel session.

## Verification

The native command palette search test covers empty-query ordering, exact
application search, multi-token search, typo-tolerant subsequence matching,
localized aliases, missing results and result limits. The existing native
desktop smoke test remains responsible for the shell startup path.
