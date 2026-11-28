# Launchnik Rec'n'Run

Companion Player device for [Launchnik](https://github.com/zapperment/launchnik) rack extension

## Live CV In

Connect a track's live outputs on Launchnik's back panel (gate, note, control) to the **live inputs** on the back of Rec'n'Run. Whatever you play on the keyboard assigned to Launchnik, on a track that is live, then reaches Rec'n'Run as if the keyboard were assigned to it: the notes go on to the instrument at once and REC records them. The gate and note inputs also take ordinary gate and note CV, such as a Matrix's.

Pitch bend, mod wheel, channel aftertouch and Launchnik's eight controls and eight switches arrive on the control input. A player can only send notes to its instrument, so they come out of the **controller outputs** below, one jack each, to be connected to the instrument's CV inputs. REC records them into the selected pattern too, in demisemiquaver steps: a step keeps the average of a controller over its length, and a switch as on if it was on at any moment. Recording a controller again replaces it only in the steps in which you moved it. Played back, controllers glide from step to step; moving one live takes its output over until the pattern starts again from the top. Like the notes, recorded controllers are kept with every click on REC, RUN or a pattern button, and saved with the song and the patch. Nothing removes recorded controllers yet.

The controls and switches are also Remote items, `Control 1` to `Control 8` and `Switch 1` to `Switch 8`, for a keyboard assigned to Rec'n'Run directly.

## Building and testing

```bash
python3 build45.py local45 Testing
```

Recording and playing back controllers, and reading the live inputs, can be tested without Reason:

```bash
./tests/run.sh
```
