# Kaskad native C11 corpus search

Build: `cmake -S native/research_search -B build/research-search`, `cmake --build build/research-search --config Release`, then `ctest --test-dir build/research-search --output-on-failure`.

Run: `kaskad_search <query> <file> [file ...]`.

Only files explicitly passed by the user are scanned. The tool does not recurse, write documents, infer proof status or access the network. ASCII matching is case-insensitive; non-ASCII UTF-8 is byte-exact. Lines over 4 KiB are skipped and counted. This is a navigation aid, not a theorem prover or proof verifier.
