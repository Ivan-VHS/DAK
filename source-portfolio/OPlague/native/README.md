# OPlague native archive guard (C11 + Swift 6)

This is an optional, host-side preflight library for archive-entry metadata. The C11 function rejects absolute paths, drive-qualified paths, traversal components, control bytes, backslashes, Windows alternate-data-stream separators and configured entry/aggregate size overruns. The Swift facade maps those stable status codes to typed errors.

```sh
swift test --package-path native
```

The module does not extract archives, load DLLs, install drivers, or certify package compatibility. Keep the existing Python package analyzers as the product workflow; this small ABI is available to future native/macOS clients and fuzz harnesses.