# A pattern's length is kept in its texts

A **pattern** has a **length** of 1, 2, 4, 8 or 16 bars, which the realtime code decides when recording starts into an **empty** pattern. The realtime code cannot write anything that is saved: what it records reaches the saved state only when a click **keeps** it, by copying the realtime strings that show each pattern into the kept strings (see `display.lua`). So the length travels the same way. Both texts of a pattern, its notes and its controllers, get a format version "2", whose second character is the length in bars. A text of version "1" is four bars long, as every pattern was before.

The length then is kept, undone and loaded with a patch in the same step as what the pattern holds, and can never disagree with it. Each text carries it, because the controllers' text needs it to know how many steps each controller has: 32 for each bar, 128 for each bar of the sustain pedal. Should the two ever disagree, the notes' text wins.

Version "2" of the notes' text also uses the two bits that version "1" leaves unused, giving starts and lengths 23 bits each, enough for 16 bars of 16/2.

## Considered options

- **Eight saved number properties**, written by the keep gesture beside the strings. Easier to read, but eight more properties, and an undo or a patch could bring back a length without the pattern it belongs to.
- **Keeping every pattern 16 bars long internally** and storing only how much of it plays. No format change for notes, but the controllers' text of every pattern would be four times as long as a four-bar pattern needs.

## Consequences

- A song saved with a newer Rec'n'Run opens in an older one with every pattern of version "2" empty, since the older one reads no unknown version. Rec'n'Run is not released yet, so this is accepted.
- The controllers' text of a 16-bar pattern can be up to about 15,000 characters: 8 realtime strings of 2,048 characters for each pattern instead of 2.
