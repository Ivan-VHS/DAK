# Pytyliki Iron Syntax audio-origin contract v2

**Canonical syntax owner:** Pytyliki  
**AST schema:** pytyliki.iron-syntax-ast.v2  
**Version:** 2.0.0  
**Consumer:** Reaper offline audio provenance contract

The Reaper audio contract accepts Iron only as source-origin metadata after upstream syntax validation. The DSP engine does not parse Iron source, interpret its markers, or execute the AST.

The accepted envelope must use schema pytyliki.iron-syntax-ast.v2, version 2.0.0, canonical owner Pytyliki and execution_performed=false. It must contain between 1 and 4096 records. Only offline_worker is accepted. Audio-callback execution and external upload are rejected.

The AST remains provenance metadata. Records never become plugin operations, realtime commands, audio callback actions or hardware authority. The schema migration changes input phrases to ordinary lowercase ASCII words while preserving the twenty record IDs and family assignments.

No DSP runtime or realtime path is introduced by this contract. The v1 schema is rejected; see IRON_SYNTAX_DSP_ORIGIN_V1.md for historical details.
