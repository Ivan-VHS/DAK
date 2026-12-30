# DAK ANTHEM — ARRIVAL Suite + DVIZ v1

## Product scope

This integration adds two independent first-party experiences to the DAK ANTHEM mobile shell. The visual identity is black / white / Volt lime (#D7FF00), using a high-contrast athletic utility language without copying third-party logos.

- **Arrival Suite** is a local-first hospitality operations workspace inspired by the broad problem space of guest check-in products.
- **DVIZ** is a lightweight city participation culture: ideas, meetups, AR-oriented play, flashmobs, performances and community invitations.
- **LocalGuide** connects the two without making guest participation in city activities part of a stay obligation.

The request for 48,485 individual full applications is implemented as a reusable product family rather than 48,485 duplicate shells. The suite exposes thirteen distinct operational workbenches as separate launcher entries over one coherent local data model. Each entry opens directly into its focused workflow while sharing the same local records.

## Arrival Suite — thirteen workbenches

| Workbench | Responsibility | Current PWA capability |
|---|---|---|
| StayDesk | Properties, areas and unit counts | Create and list properties |
| BookingFlow | Reservations and dates | Create and list manual reservations |
| GuestPass | Guest arrival registration | Save minimum guest data and rule acknowledgement |
| IDReview | Host review | Human review status; no ID document collection |
| HouseRules | Property instructions | Edit local rules and see acknowledgements |
| FeeDesk | Fee estimate | Configurable guest/night estimate |
| KeyDesk | Key handoff | Track manual key handoff; no secrets or PINs |
| GuestInbox | Guest communication | Local private notes and draft context |
| LocalGuide | Guest guide | City discovery and DVIZ entry point |
| CheckOut | Departure | Close a stay and create turnover work |
| Turnover | Housekeeping | Add and complete room-ready tasks |
| ChannelBridge | Provider registry | Explicit disconnected states for PMS, payment, ID, locks and reporting |
| Insights | Local operations | Counts derived from local records; JSON export |

## DVIZ — eighteen activity categories

The five anchor categories are **AR PLAY**, **FLASH**, **PERFORM**, **STREET ART** and **MEET**. Thirteen extensions complete the set: **QUEST**, **DANCE**, **SPORTS**, **RACE**, **COLLECT**, **BUILD**, **MEDIA**, **COMMUNITY**, **FEST**, **WALK**, **MUSIC**, **PHOTO** and **VOLUNTEER**.

An initiative records the author's invitation, public meeting point, optional time, activity category and preferred participation mode. DVIZ ECHO presents a structured reading of that invitation and gives the author the final confirmation. Support and join controls in the current PWA create local-device records only.

## Data and capability boundaries

Current PWA storage is per browser profile via local storage. This is a usable single-device workspace, not a synchronized multi-tenant service. No other user can see local records until a trusted server transport is implemented.

The PWA does not:
- capture passport or ID images, document numbers, face templates or biometric data;
- assert identity authenticity, liveness or legal compliance;
- process payments, deposits or statutory taxes;
- send guest registration reports to authorities;
- issue smart-lock commands or store door PINs;
- sync PMS bookings, OTA channels, or guest messages;
- claim live AR camera rendering, background GPS or push alerts;
- claim legally qualified electronic signatures.

These functions require provider selection, jurisdiction-specific review where applicable, explicit consent, secret management, authenticated native adapters, server-side audit records and contract tests. The Android companion currently contains discovery/status surfaces for Arrival and DVIZ; the interactive local-first flows are in the ANTHEM PWA. Native feature parity is a separate release gate.

## Verification

Run npm test and npm run catalog:verify. The focused regression suite is tests/anthem-arrival-dviz.test.mjs. For Android, use the existing Gradle test/build gates; this change does not claim a newly produced or signed APK.
