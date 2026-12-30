# HTML to Reaper semantic migration

Every HTML route has a `.rpr` semantic scene under `web-surfaces/`. Scenes preserve page identity, headings, semantic regions, accessible control labels, focus order and action/capability descriptors. The manifest records the source path, module path, scene identity and Git blob provenance.

**Compatibility boundary:** HTML remains until a verified renderer/exporter reproduces visual, interaction and accessibility behavior. Reaper browser rendering is still partial; this migration records semantic structure without claiming the original page scripts have all been translated.
Inventory: 3 HTML paths, 3 unique source blobs.
