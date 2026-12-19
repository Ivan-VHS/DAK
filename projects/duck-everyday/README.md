# Duck Everyday

Ten small, practical, local-first applications in one installable browser workspace. Each module has its own records and workflow while sharing storage, attachment limits, backup/restore, search, status reporting and a consistent interface.

## Run it

Use a local HTTP server (service workers and installability are restricted from `file://`):

```sh
cd projects/duck-everyday
python -m http.server 4173 --bind 127.0.0.1
```

Open <http://127.0.0.1:4173/>. On a supported browser, use its install action to add the PWA. HTTPS is required for microphone capture outside localhost.

## Included applications

| App | Working local workflow | Important boundary |
|---|---|---|
| SplitRent / RoomLedger | Record household costs, split cents exactly, calculate balances and simplify settlement | No money transfer is initiated |
| ReceiptPulse | Save receipt details/photos and track return/warranty deadlines | OCR is not connected; fields are confirmed manually |
| CommuteAudio | Attach local audio, build a queue to fit the commute and play clips | No online audio catalogue is bundled |
| ShiftSwap | Create shift offers, request, approve/reject and track them | Single local workspace; no manager accounts or notifications |
| RentCheck AR | Inspect rooms/zones, attach photos, mark conditions and print a report | Manual zone annotations, not spatial AR |
| MealSlot | Track pantry contents, choose recipes and derive a shopping list | Starter recipe catalogue; no store checkout |
| SubGuard | Track recurring subscriptions and forecast up to 90 days | Manual entries; no bank API or payment execution |
| FieldNotes Offline | Save object-tagged notes and local recordings | Transcription is manual; no bundled speech model |
| PetVitals | Maintain pet profiles, care/weight timeline and a visit summary | Record keeping only, not medical advice or diagnosis |
| EventSplit | Budget an event, log participant expenses and calculate settlement transfers | No actual transfer or payment is performed |

New workspaces show clearly marked sample records so the first screen is useful. Sample content can be reset from the top bar. Data is stored in IndexedDB; if the browser does not provide it, the UI announces that the fallback is temporary memory. Backups are user-initiated JSON files and are validated before import. Photos/audio are capped at 8 MiB each and 24 MiB per backup.

## DAK / Mora integration

Duck Everyday is registered in DAK's Mora browser-workbench catalogue. The browser desktop opens it in an embedded Mora window; the native Qt desktop exposes a separate **Browser PWA · User Space** catalogue entry and opens the fixed `projects/duck-everyday/index.html` file in the host browser after an explicit user action. Both paths remain browser-PWA execution, not a native Duck package or kernel service. The native launcher validates that the resolved HTML file remains inside the DAK repository tree and never invokes a shell or arbitrary command.

## Verification

```sh
node --test tests/core.test.mjs
cmake -S native -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
node --check app.js
node --check core.mjs
node --check storage.mjs
```

The portable JavaScript domain layer and native C11 money primitives are independently tested. Browser permission behavior, IndexedDB durability, screen-reader behavior and install flows still need an end-to-end browser matrix on supported target browsers.

## Data and privacy

- No external font CDN, analytics beacon, advertising SDK or API request is required.
- All workspace CRUD is local to the browser profile.
- JSON export is explicit and contains attachments as bounded base64 data. Treat backup files as sensitive household, financial, workplace or pet records.
- Import validates schema, record IDs and attachment limits before replacing stored data.
- `service-worker.js` caches only this local application shell and static assets.

See `manifest.json` for machine-readable capability and maturity boundaries. This is a browser PWA hosted in Duck's user-space projects tree; it is not a native package, kernel service or proof of native OS integration.