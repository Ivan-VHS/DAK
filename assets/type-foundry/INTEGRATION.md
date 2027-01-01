# Repository integration

The generated package is stored in assets/type-foundry. Unpack VHS-Type-Foundry-150.zip during app build/package preparation; keep fonts/, web/, fonts.css and catalog.json together so relative paths resolve.

Load only the families used by the app. Use display faces for logos, launch screens, page titles and short labels; retain a tested UI font for dense content. Test Cyrillic fallback, clipping, accessibility and 100/125/150% DPI. Bundle local files; do not depend on a runtime CDN.

See README.md for CSS, Qt Widgets, Win32 and Tkinter examples.