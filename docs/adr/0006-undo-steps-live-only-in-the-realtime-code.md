# UNDO's steps live only in the realtime code

**UNDO** takes back the newest **step** not yet kept: a **take**, or what a duplicate, clear or quantise message changed ([launchnik-recnrun#28](https://github.com/zapperment/launchnik-recnrun/issues/28)). `CSteps` remembers up to 16 of them, each as what its pattern held just before it: the notes' text and the controllers' text. Undoing loads the pattern back from them, as a duplicate message loads a copy. The steps are never saved; every **keep**, and every undo or patch in Reason, forgets them all.

A take is begun when recording into a pattern starts, but becomes a step only once the pattern differs from what it held then, so a take that records nothing is no step. It stays the pattern's step until another step or take comes, so that notes let go of after recording ended still belong to it.

A click on UNDO reaches the realtime code through a document property, as RUN and REC do, so it is a step of Reason's undo history. The property counts clicks round and round in three steps; undoing a click in Reason counts back, which the realtime code ignores, and redoing it counts on, which undoes once more.

## Considered options

- **Reason's own undo.** What a user expects of the word, but only a keep is a step of Reason's undo history, and the realtime code, which records, cannot write anything saved, so it can make no step of its own. Takes recorded through Launchnik are not kept at all until a click on the panel.
- **Discarding everything not yet kept (KILL).** What the button was first meant to do. Simple, as the kept strings already hold the state to go back to, but it takes back far more than the last take: every take since the last keep, and every duplicate, clear and quantise.
- **Steps for takes only.** Closer to "the last recording", but a clear or duplicate in between would leave a take with nothing sensible to undo, and a mistaken clear could not be rescued.
- **A toggle for UNDO's clicks, as RUN and REC have.** Undoing a click in Reason would toggle it back, which the realtime code would take for another click, undoing a second step.

## Consequences

- Up to 17 copies of a pattern's texts, about 25 KB each, are held in memory per device.
- An undo cannot be undone; undoing a click on UNDO in Reason does nothing.
- A click on REC that ends a take keeps it, so UNDO cannot take back a take recorded with the panel once REC is off; it is meant for takes recorded through Launchnik, and for undoing while REC is still on.
- A keep that copies parts which lag behind the realtime code leaves their last notes unkept, and they cannot be undone either.
