# Duck localization and the 350-language registry

## What is available now

Duck uses BCP-47 locale tags and UTF-8 catalogs. The registry at `languages.v1.json` exposes **350 selectable locale tags** in Mora's Control workspace. Names are rendered with the browser's `Intl.DisplayNames`, and the list is sorted using the active locale's collation rules.

Mora resolves translations in this order:

1. Exact locale tag.
2. Parent script/region tags.
3. English source messages.

The locale runtime also normalizes legacy settings such as `ru-RU`, `uk-UA`, and `zh-CN` to the current catalog identifiers. Locale direction is selected from catalog metadata or the RTL language registry. Number, date, time, currency, collation and plural formatting use the platform `Intl` implementation.

The language registry and the catalog set are deliberately separate. **Registration does not mean that a translation exists.** At this revision, the repository contains five core message catalogs: English, Russian, Ukrainian, Simplified Chinese and Arabic. These cover the shared common strings and the small Mora home-shell message set; they do not translate every application screen, settings surface, installer, recovery view, diagnostic, native service, kernel message or documentation page.

When a catalog-backed message has no locale-specific entry, Mora displays the English source message. Text outside the catalogs may still remain in its existing source language until that application or native surface receives its own translation work. The settings panel reports this limitation.

## Adding a language pack

1. Add the canonical BCP-47 tag to `languages.v1.json` only when its identity and direction metadata are verified.
2. Add reviewed common strings to `catalogs.v1.json` and Mora shell strings to `mora.v1.json`.
3. Register the locale in `manifest.v1.json` with the correct status. Use `partial` or `needs-review` until every source key is translated and checked.
4. Translate application-owned catalogs separately; do not assume the Mora shell catalog covers them.
5. Review terminology, plural/gender rules, number/date formats, text expansion, keyboard navigation, accessibility labels, line breaking, font fallback, bidirectional layout and truncation in the target script.
6. Run `node tools/check_i18n.mjs` and `node --test tests/i18n-350.test.mjs`.

## Quality rules

- Keep message IDs, protocol keys, diagnostic codes, file formats and serialized numeric values locale-neutral.
- Never translate user-created content implicitly.
- Do not call a language complete until all required source keys and product surfaces have human-reviewed translations.
- Keep kernel and early-boot diagnostic identifiers stable; localize presentation at the user-space boundary.
- Do not fetch text for automatic cloud translation. Language packs are versioned and installed explicitly.

## Scope still outstanding

A genuinely complete 350-language Duck release requires translations and review across each shipped user-facing surface, native service and installer/recovery workflow, plus script-specific fonts, input methods, shaping, bidi and accessibility validation. The 350-tag selector and fallback runtime are the foundation for that work, not a substitute for it.


## Offline language pack format

Mora can import a user-supplied JSON pack from Control → Workspace. The file must follow `language-pack.v1.schema.json` and declare `reviewStatus: "human-reviewed"`. Import is explicit and local-only; the user must also check the review confirmation in the UI. The statement is a user attestation, not a cryptographic signature or independent quality certification.

The importer currently accepts two catalog surfaces:

- `messages.common`: stable shared action, state, accessibility and settings IDs from `catalogs.v1.json`.
- `messages.mora`: stable home-shell and Mora presentation IDs from `mora.v1.json`.

Packs are capped at 240 KiB, reject unknown IDs, empty strings and replacement characters, and are stored in the local document store. A pack declared `complete` must provide every message ID in both of these catalog surfaces. That status does **not** mean the full operating system is translated: native application panels, installers, recovery, drivers, system services, kernel-facing UI and documentation remain independent surfaces. Imported packs do not change native Qt catalogs or other system surfaces.

Example partial pack shape:

```json
{
  "schema": "duck.language-pack/v1",
  "locale": "fr",
  "name": "Français",
  "direction": "ltr",
  "reviewStatus": "human-reviewed",
  "coverage": "partial",
  "messages": {
    "common": { "common.action.cancel": "Annuler" },
    "mora": { "desktop": "Bureau" }
  }
}
```

The importer performs structural and message-ID checks, not translation-quality evaluation. Review terminology, plural forms, script shaping, line breaking, keyboard and screen-reader behavior, and bidi layout before declaring any surface complete.


## Native Mora coverage in this revision

The native Qt catalog currently contains **118 stable message IDs** for each of the five bundled locales. Its current surfaces cover desktop navigation, the home page, the app catalogue and categories, workspace language selection, and key panels for notes, file inspection, audio, ecosystem workbenches and generic catalogue cards. The C11 locale service is shared by the shell and native app windows; open windows re-apply translated labels and RTL/LTR layout when the selected locale changes.

This remains a **partial OS localization**. The native catalog does not yet cover every system application, every diagnostic/error path, all security and recovery screens, installer and first-boot UI, device/service dialogs, all user-facing notifications, or the entire browser/Mora app set. The 118-key count is catalog-key coverage, not a claim that every user-visible string in native Mora is translated. All five catalog bundles retain `status: "partial"` until those additional surfaces are inventoried and reviewed.
