# HTML to Reaper semantic migration

Each inventoried HTML route has a `.rpr` semantic scene under `web-surfaces/`. Scenes preserve page identity, headings, semantic regions, control labels, focus order and action/capability descriptors. A manifest maps source routes to Reaper modules and Git blob provenance.

**Compatibility boundary:** original HTML is retained until a verified renderer/exporter reproduces visual, interaction and accessibility behavior. Current Reaper browser backend remains partial; these scene sources are a structured migration stage, not a claim that application JavaScript has already been translated.
Inventory: 4 HTML paths, 4 unique HTML source blobs.
