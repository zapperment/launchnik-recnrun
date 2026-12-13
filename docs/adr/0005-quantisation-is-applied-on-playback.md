# Quantisation is applied on playback

A **pattern** keeps its notes, and its presses of the sustain pedal, exactly as they were played. Its **quantisation**, a grid with a shuffle or off, is applied as it is played back and shown: `CPattern` keeps a second list of notes as they are played, and `CControllers` a second row of sustain steps, both worked out again when the quantisation, the notes, the length or Reason's time signature change. A **quantise message** only changes the quantisation, so it can be changed or turned off again at any time, and notes overdubbed later are quantised too ([launchnik-recnrun#30](https://github.com/zapperment/launchnik-recnrun/issues/30)).

The quantisation is kept in the notes' text, as the length is ([0004](0004-a-patterns-length-is-kept-in-its-texts.md)): format version "3" adds two characters after the length, the grid (plus 6 for triplets) and the shuffle. So it is kept, undone and loaded with the notes it belongs to, and needs no property of its own. A text of version "2" or "1" reads as unquantised.

## Considered options

- **Quantising the notes themselves, as before.** Simple, and playback needs no second list, but the timing as played is lost: a quantisation cannot be changed or taken back, short of undoing the keep.
- **Keeping the quantisation in eight saved number properties.** Easier to read, but realtime code cannot write saved properties, so they would have to be kept by the KEEP gesture beside the strings, and an undo could bring back a quantisation without its notes.
- **Quantising each note as it is played, without a second list.** Less memory, but notes of the same pitch that land on the same step could not be merged without looking at all the others on every batch.

## Consequences

- Changing the quantisation rewrites the start of the notes' text, so what was kept is no longer its start: KEEP flashes, and the keep copies the whole text.
- The quantisation of a pattern without notes, which only holds controllers, is not kept; its sustain plays unquantised once the song is opened again.
- A note's start in the text is where it was played; anything reading the text must apply the quantisation itself, as the display does (`CPattern::PlayedNote`, `CControllers::QuantiseSustainSteps`).
- Patterns quantised before this keep their quantised timing, as nothing else of them was kept.
- Rec'n'Run cannot follow Reason's global shuffle: no rack extension can read it.
- The notes of a **take** going on are played, and shown, as they were played until it ends, since hearing them quantised while still recording doubles notes played early; the display learns where the take's notes begin from its length string ([launchnik-recnrun#33](https://github.com/zapperment/launchnik-recnrun/issues/33)). Sustain presses recorded into a quantised pattern are quantised at once.
- Baked notes are exempt from the quantisation ([0007](0007-baked-notes-are-the-first-notes-of-a-pattern.md)).
