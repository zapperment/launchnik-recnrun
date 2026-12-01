# Sustain holds notes as they sound, not as they are recorded

A player can only send notes to its instrument, so besides driving its own **controller output**, the sustain pedal holds notes: whatever the sustain output emits, from the **live inputs** or played back from the **selected pattern**, holds every sounding note, live or recorded, until it goes off. **REC** stores the lengths of the keys as they were played, and the pedal next to them, as with any other **controller**. This is how pitch bend and mod wheel behave when their outputs are connected to an instrument: they affect what is played live and what is played back alike, and they can be recorded again without touching the notes.

The price is precision: notes are stored exactly, the pedal in steps. So that the pedal sounds right, sustain differs from the other controllers:

- It is stored in demisemiquaver steps divided by four (128th notes, about 16 ms at 120 BPM).
- A step is off if the pedal was up at any moment in it, where other switches are on if they were on at any moment, so that a quick lift between two chords is not lost.
- It is stored in every step in which it is down and in the step of its release, not only in the steps in which it was moved. A step that holds nothing follows the live pedal instead of leaving the output where it was. A recorded pedal thus ends where its recording ended, does not stay down in another pattern, and is right after a jump.
- A live pedal that is down when the pattern starts again keeps its output; the pattern gets it back when it next starts with the pedal up.

## Considered options

- **Recording the lengthened notes.** The pedalling keeps its exact timing, but it cannot be recorded again or taken away from the notes, and a live pedal would not hold recorded notes.
- **Only an output.** As for the other controllers, but only instruments with a suitable CV input would respond.

## Consequences

- Notes held only by the pedal ring on over the end of the pattern. A pedal recorded as down for a whole pass holds notes in every loop, and nothing clears it yet ([#7](https://github.com/zapperment/launchnik-recnrun/issues/7)).
- A note struck again while the pedal holds it ends and starts anew, also when the pattern strikes it: only a key that is held wins over the pattern.
- Stopping, jumping or another pattern ends the pattern's notes whatever the pedal does; notes played live follow the live pedal.
- The live pedal holds notes also while the device is off, not running or not recording.
