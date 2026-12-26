# Duck Typography 1.0

Duck Typography is a system-wide, Cyrillic-capable display and UI pack for Duck and Mora. It turns the two supplied reference boards into 30 separately named, installable TrueType (TTF) faces.

## Families

| # | Family | Direction |
|---:|---|---|
| 01 | Duck Ubuntu Neo-Humanist | Classic humanist sans |
| 02 | Duck Volna Fluid | Flowing, wave-treated humanist |
| 03 | Duck Kirov Tech | Technical modular sans |
| 04 | Duck Strela Condensed | Tall condensed sans |
| 05 | Duck Svarog Chiseled | Faceted, grid-treated sans |
| 06 | Duck Duna Rounded | Soft expanded humanist |
| 07 | Duck Nordic Slab | Editorial serif |
| 08 | Duck Aura Thin | Hairline display sans |
| 09 | Duck Veles Mono | Monospaced humanist |
| 10 | Duck Ritm Display | Heavy display sans |
| 11 | Duck Pixel Humanist | Grid-stepped display sans |
| 12 | Duck Taiga Woods | Organic serif |
| 13 | Duck Cyber Nexus | Geometric stencil sans |
| 14 | Duck Raduga Script | Slanted handwritten-inspired sans |
| 15 | Duck Steel Heavy | Extra-heavy display sans |
| 16 | Duck Ubuntu Evo | Default system humanist sans |
| 17 | Duck Volna Soft Slab | Flow-treated serif |
| 18 | Duck Taiga Ultra-Black | Ultra-heavy display sans |
| 19 | Duck Siberia Light Compressed | Tall compressed light sans |
| 20 | Duck Kinetic Script | Energetic slanted sans |
| 21 | Duck Polis Geo-Stencil | Modular stencil sans |
| 22 | Duck Chrono Monospace | Fixed-width technical sans |
| 23 | Duck Veles Round-Deco | Expanded decorative sans |
| 24 | Duck Krystal Inline | Inline-cut display sans |
| 25 | Duck Drevo Branched | Organic serif |
| 26 | Duck Metro Brutal | Heavy architectural sans |
| 27 | Duck Aura Ultra-Light | Ultra-light display sans |
| 28 | Duck Raduga Cartoon | Expanded playful display sans |
| 29 | Duck Sputnik Reverse-Contrast | Reverse-contrast-inspired serif |
| 30 | Duck Cyber Spliced | Angular, fragmented display sans |

## Design provenance and limitations

These are genuine, separately named and installable TTF faces, but they are **OFL-derived stylistic families**, not 30 independently hand-drawn typefaces. The generator starts from Lato and Noto Serif outlines and applies repeatable width, height, shear, contour-grid, wave, stencil or inline treatments. The script-inspired faces are slanted humanist designs, not fully connected calligraphy; serif treatments are based on Noto Serif rather than a bespoke slab-serif construction. The reference boards set the art direction; this implementation is a reproducible first production pack.

Source files come from the fonts-lato and fonts-noto-core distribution packages. Original copyright notices are retained in generated font metadata and in OFL-Lato.txt / OFL-Noto.txt. Derivative families use new primary names and remain under the SIL Open Font License 1.1. The font software is not sold as a standalone product.

## Coverage and output

Every family is checked for basic Latin, Latin Extended, Russian Cyrillic (including Ёё), Ukrainian-specific Ґґ Іі Її Єє, punctuation and currency symbols. Each output is also checked for a unique family name and a non-empty TrueType outline.

Generated files are written to /usr/share/fonts/truetype/duck/ in the Duck image. The JSON catalogue is installed beside the fonts as catalog.v1.json.

## Local build

On Debian-family build hosts:

    sudo apt-get install fonts-lato fonts-noto-core fontconfig python3-fonttools python3-shapely
    python3 tools/typography/build_duck_type.py --output build/duck-fonts
    fc-scan build/duck-fonts/ubuntu-evo.ttf

To test in a disposable directory:

    install -d /tmp/duck-font-root
    python3 tools/typography/build_duck_type.py --output /tmp/duck-font-root
    fc-cache -f /tmp/duck-font-root

The Duck live-build hook generates the fonts and refreshes the fontconfig cache inside the image root. The generator does not install fonts on the build host.

## Mora selection

Mora Settings exposes all 30 family choices. The selected ID is stored in the local browser/session profile as duck.mora.typography.v1. The selector uses the OS-installed local family with Noto Sans / DejaVu Sans as fallbacks. On a regular host browser without the Duck font package, the fallback face is expected; a browser preview is not evidence of installed system fonts.

DAK/ui/typography.rpr defines the policy for approved IDs, inventory-based selection, default fallback and readable text scaling. It does not perform filesystem discovery or privileged installation.