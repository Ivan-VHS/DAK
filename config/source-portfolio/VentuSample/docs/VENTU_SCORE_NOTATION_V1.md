# Ventu Score Notation v1 — bar-grid composition language

**Owner:** VentuSample  
**Extension:** `.vsn`  
**Domain:** deterministic offline beat arrangement  
**Status:** design proposal; VAS remains the implemented DSP-chain language. No VSN parser or renderer is claimed.

## 1. Semantic identity

VAS describes *how an audio buffer is processed*. VSN describes *when musical events occur*. VSN is a score, not a general-purpose program and not a replacement for VAS.

Its primary object is a bar-addressed arrangement. The source grid maps each bar to a fixed musical coordinate space, while source chops and offline DSP routes are named assets attached to those coordinates.

## 2. Example

~~~vsn
VSN "midnight-press"
METER 4/4
TEMPO 93
SWING 58%
GRID SIXTEENTH
SEED 93017

SOURCE A "samples/piano.wav" PCM16
CHOP A#1 FROM 0.000s FOR 0.750s PITCH -5st

SECTION INTRO
BAR 001
KICK   |X...|....|X...|..X.|
SNARE  |....|X...|....|X...|
HAT    |x.x.|x.x.|x.x.|xxxx|
SAMPLE |A...|....|A...|....|

SECTION MAIN
BAR 002
KICK   |X...|..X.|X...|...X|
SNARE  |....|X...|....|X...|
HAT    |x.x.|xxxx|x.x.|xxxx|
SAMPLE |A...|A...|....|A...|

ROUTE SAMPLE -> vinyl_bus
BUS vinyl_bus = strange-quark -> pion-punch
PRINT "midnight-press.wav" FORMAT PCM16
~~~

Each four-cell group above contains four sixteenth-note cells; the four groups represent one 4/4 bar. `X` is an accented event, `x` is a normal event, `g` is a ghost event and `.` is rest. The sample letter resolves only to a source/chop declared in the score.

## 3. Grammar sketch

~~~ebnf
score       = header, meter, tempo, swing, grid, seed, { source | chop | section } ;
header      = "VSN", string ;
meter       = "METER", integer, "/", integer ;
tempo       = "TEMPO", number ;
swing       = "SWING", percentage ;
grid        = "GRID", "SIXTEENTH" ;
seed        = "SEED", integer ;
source      = "SOURCE", identifier, string, "PCM16" ;
chop        = "CHOP", identifier, "FROM", duration, "FOR", duration, "PITCH", semitones ;
section     = "SECTION", identifier, bar, { lane } ;
bar         = "BAR", integer ;
lane        = lane_name, "|", cell_group, { "|", cell_group }, "|" ;
cell_group  = four_cells ;
four_cells  = cell, cell, cell, cell ;
cell        = "X" | "x" | "g" | "." ;
~~~

The final grammar must add explicit tempo-map changes, meter changes, source digest rules, bar indexing, lane catalogue, route identity, and validation of durations against source length. A source cannot invent a file format or hardware capability.

## 4. Musical semantics

- The canonical internal timebase is 960 ticks per quarter note. A 4/4 bar contains 3,840 ticks.
- Tempo and meter are piecewise-constant map segments. A change applies from its declared bar boundary only.
- A sixteen-cell lane has a deterministic sixteenth-note placement. Swing is a bounded timing transform applied to eligible off-beat subdivisions; it cannot reorder events.
- Source and chop identities are immutable within a score. Pitch is semitone-based and must remain within the renderer's declared range.
- Event velocity is selected by cell identity and lane profile; future extensions may make velocity explicit without changing the time grid.
- ROUTE resolves a finite chain through the existing DSP catalogue. The render remains offline.
- PRINT emits a file and manifest only after successful validation and complete rendering. It does not imply playback, recording or a live plug-in host.

## 5. Type and effect boundary

VSN has musical time, source, chop, lane, event, bus and print types. It does not have general-purpose objects, function calls, loops, imports, arbitrary expressions or filesystem effects beyond explicitly declared local source and output assets.

Rendering is deterministic for a fixed source set, seed, profile and engine version. No hidden clock, random seed or live device access is allowed.

## 6. Distinctiveness rules

VSN is bar-grid notation. Its grammar is organized around meter, tempo, sections, bars and event lanes, not around the plugin blocks of VAS, evidence records of OPQ, dependency nodes of PFL or state transitions of RIFT.

## 7. Implementation gate

The VSN frontend must compile to the current musical-coordinate model and bounded offline render plan. Before implementation status changes, add parser fixtures, 960-PPQ conversion tests, tempo/meter boundary tests, source-duration checks, route-catalogue checks and render reproducibility tests.
