# HTML to Reaper semantic migration

Each HTML route has a `.rpr` semantic scene under `web-surfaces/`. Scene modules retain source provenance, semantic headings, supported controls, focus order, action names and capability declarations. The manifest maps every source path to its corresponding `.rpr` module; repeated budget simulator files share the single `budget.500uah` scene identity.

**Compatibility boundary:** the original HTML is retained until a verified renderer/exporter reproduces visual, interaction and accessibility behavior. Current Reaper browser backend remains partial; these files are semantic migration sources and do not yet replace embedded JavaScript behavior.
Inventory: 34 HTML paths; 31 unique HTML source blobs. The two previously unmapped routes (Potreby preview and DAK download centre) now have semantic Reaper scenes and source-provenance entries.
