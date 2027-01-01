# HTML to Reaper semantic migration

Each inventoried HTML route has a `.rpr` semantic scene under `web-surfaces/`. The scene preserves page identity, headings, semantic regions, control labels, focus order and action/capability descriptors. A manifest maps each original HTML route to its source module and Git blob provenance.

**Compatibility boundary:** the original HTML is retained until a verified renderer/exporter reproduces visual, interaction and accessibility behavior. The current Reaper browser backend is still partial; these scene sources are a structured migration stage, not a claim that JS behavior has already been translated.
Inventory: 5 HTML paths, 5 unique HTML source blobs.
