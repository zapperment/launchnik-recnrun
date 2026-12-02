# The pattern input keeps its own selection; the last change wins

The selected pattern is Reason's own `/transport/pattern_index`, which the pattern buttons (from Lua click gestures) and the Remote item "Pattern Select" write. The **pattern input** is read by the realtime code, and realtime code may only write properties it owns, so it cannot write Reason's selection. The device therefore holds the pattern the input chose as a second selection, remembers which of the two changed last, and plays that one, as Reason's Drum Sequencer does with its pattern CV.

Reason's selection counts as changed when its index changes, when its pattern start position changes (which only a pattern lane would do; the device has no sequencer track, so it has none), and on every click of a pattern button: the click also writes an unsaved counter, since a click on the pattern Reason already holds would otherwise go unnoticed. A control surface choosing the pattern Reason already holds cannot be noticed and does not win.

## Considered options

- The input alone in charge while a cable is connected: simpler, but a click would silently be ignored, which is not how Reason's own sequencers behave.
- Writing Reason's selection from the realtime code: not allowed by the SDK.

## Consequences

- The pattern buttons light the winning selection, computed by the realtime code, not Reason's index.
- The input's choice is not saved, and need not be: a song opens with the input in charge if a cable is in it, reading what Launchnik emits, so that the device follows Launchnik rather than the Reason selection saved with the song. Without a cable, Reason's selection is in charge.
- Undoing a pattern-button click changes the counter back, which counts as another change of Reason's selection.
