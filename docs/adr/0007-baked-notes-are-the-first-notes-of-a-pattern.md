# Baked notes are the first notes of a pattern

A **bake** makes the timing of a pattern's notes permanent, so that an overdub can be quantised differently without moving them ([launchnik#72](https://github.com/zapperment/launchnik/issues/72)). It bakes every note recorded so far, except those of a take going on, which are always the last ones, so the baked notes are always the first ones of the pattern. `CPattern` therefore only keeps how many are baked: it rewrites them where the quantisation plays them and plays them there from then on, while the quantisation goes on moving the others.

The count is kept in the notes' text, as the quantisation is ([0005](0005-quantisation-is-applied-on-playback.md)): format version "4" adds two characters after the quantisation, up to 4,095 notes. A text of version "3" or earlier has none baked. The text grows by two characters, which still fit the five parts of 2,048 characters.

## Considered options

- **Writing the quantised timing into the notes and turning the quantisation off.** No new format, but a later quantisation moves the baked notes again, and a 75% shuffle is not even idempotent: quantised once more, a shuffled note lands a step later.
- **A flag per note.** Would allow any notes to be baked, but a note's ten characters have no bit to spare, and nothing bakes anything but the notes recorded so far.

## Consequences

- Presses of the sustain pedal are kept in steps, not as notes, so they cannot be marked baked: they go on following the quantisation.
- Notes merged by a bake, or a later note of the same pitch that the quantisation moves onto a baked one, are one note from then on, as they were heard.
- Patterns kept by this version cannot be read by earlier ones: they open empty there.
