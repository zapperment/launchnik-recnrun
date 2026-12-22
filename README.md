# Launchnik Rec'n'Run

Companion Player device for [Launchnik](https://github.com/zapperment/launchnik) rack extension

## Getting started

Launchnik Rec'n'Run is a companion Player for Launchnik. It records what you play into eight patterns, each 1, 2, 4, 8 or 16 bars long, and plays them back in step with the song. A two-bar pattern always starts on bars 1, 3, 5 and so on, wherever you launch it. Rec'n'Run has no sequencer track and no pattern lane. Launchnik controls it entirely: Launchnik chooses which pattern plays, starts and stops recording, and copies, clears and quantises patterns. You can do all of this from the Launchnik panel or from a Launchpad assigned to Launchnik.

To set it up, put Rec'n'Run on top of an instrument and pick a Launchnik track for it. Then make three connections:

- Connect the track's three **live outputs** (gate, note and control) to the **live inputs** on Rec'n'Run's back panel.
- Connect the track's output A to Rec'n'Run's **Pattern Select** input.
- Connect the **controller outputs** you need, such as pitch bend and mod wheel, to the instrument's CV inputs. A Player can only send notes to its instrument; controllers have to go through cables.

Next, put output A's switch in its top position, **Rec'n'Run mode**. Each launch button of the track then plays the pattern of its row: row 1 plays pattern 1, row 2 plays pattern 2, and so on. Finally, make the track **live**. Whatever you play on the keyboard then reaches the instrument through Rec'n'Run.

To record a clip, press RECORD on Launchnik, or Record on a Launchpad Pro, so that it turns red: **record mode** is on. Then launch any clip on the live track, or an empty launch button. Recording starts at the next switch point and stops at the one after that, and the clip plays on. An empty pattern takes the length of Launchnik's switch interval, so one take fills it exactly once. Launchnik only records while that interval is a bar or longer. Launch the clip again to overdub it, and press RECORD again when you are done.

Whatever you record, and every Launchnik change to a pattern, stays unsaved until you click **KEEP**. KEEP flashes while anything is unsaved: click it before you save the song, or those takes are lost. Until then you can take a change back with **UNDO** on Rec'n'Run, or by double-clicking CLEAR on Launchnik. Once you have recorded a few clips, use Launchnik's quantise, duplicate and clear modes to tighten, copy and erase the patterns behind them.

## Patterns in step with the song

Rec'n'Run holds eight patterns, each 1, 2, 4, 8 or 16 bars long. A pattern always plays in step with the song: its first bar falls on bar 1 and again each time its length has gone by, so a two-bar pattern starts on bars 1, 3, 5 and so on, and a four-bar one on bars 1, 5, 9. However it starts, by the transport, a pattern button, the Pattern Select input or Launchnik's recording, it plays from the place in it that the song position matches; started with RUN while the transport is stopped, it plays from its first bar.

An empty pattern gets its length when recording starts into it: the length of Launchnik's switch intervals when Launchnik records, four bars when you switch REC on yourself. A pattern that holds anything keeps its length, so recording into it again overdubs at its own length. Patterns from songs and patches made before patterns had a length are four bars long (see [0004](docs/adr/0004-a-patterns-length-is-kept-in-its-texts.md)).

## Display

The green display on the front panel shows what the selected pattern holds, everything recorded so far, kept or not, and follows recording as it happens. It has a lane for each kind of data the pattern holds, stacked in this order: notes, velocity, channel aftertouch, sustain, pitch bend, mod wheel, expression, foot switch, controls 1 to 8 and switches 1 to 8. Lanes for which the pattern holds nothing are left out, and the others share the display's height, the notes lane being the tallest. Each lane spans the whole pattern from its first beat, whatever its length.

Notes are a piano roll from the lowest note to the highest; velocity is a bar at each note's start. Controllers are filled graphs of their steps (pitch bend up or down from its middle), switches and pedals blocks wherever they are on. As on the controller outputs, a controller keeps its value through steps in which nothing was recorded; only the sustain pedal shows nothing there, as the live pedal is in charge. While Rec'n'Run runs, playing or recording, a playhead, a vertical line, moves smoothly across the display from left to right to show where in the pattern it is. Without a selected pattern the display is empty.

## Live CV In

Connect a track's live outputs on Launchnik's back panel (gate, note, control) to the **live inputs** on the back of Rec'n'Run. Whatever you play on the keyboard assigned to Launchnik, on a track that is live, then reaches Rec'n'Run as if the keyboard were assigned to it: the notes go on to the instrument at once and REC records them. The gate and note inputs also take ordinary gate and note CV, such as a Matrix's.

Pitch bend, mod wheel, channel aftertouch, the sustain pedal, the expression pedal, the foot switch and Launchnik's eight controls and eight switches arrive on the control input. A player can only send notes to its instrument, so they come out of the **controller outputs** below, one jack each, to be connected to the instrument's CV inputs. REC records them into the selected pattern too, in steps of a thirty-second of a bar (demisemiquavers in 4/4): a step keeps the average of a controller over its length, and a switch as on if it was on at any moment. Recording a controller again replaces it only in the steps in which you moved it; where it ends up in the middle of a step, the next step holds that. Played back, controllers glide from step to step; moving one live takes its output over until the pattern starts again from the top. Like the notes, recorded controllers are kept with every click on KEEP, REC, RUN or a pattern button, and saved with the song and the patch. Nothing removes recorded controllers yet.

The **sustain pedal** also holds notes, since most instruments have no CV input for it: while its output is on, live or played back, every note goes on sounding after its key is let go, both what you play and what the pattern plays. REC records notes as long as you held their keys, and the pedal next to them, in 128th notes, so you can record it again without touching the notes. A pedal you hold down at the end of the pattern goes on holding; notes held by the pedal ring on into the next round. The pedal holds notes also while the device is off or stopped (see [0001](docs/adr/0001-sustain-holds-notes-as-they-sound.md)).

The controls and switches are also Remote items, `Control 1` to `Control 8` and `Switch 1` to `Switch 8`, for a keyboard assigned to Rec'n'Run directly.

## Pattern Select CV In

Connect a Launchnik CV output in pattern mode to the **Pattern Select** input in the CV In section of the back panel, and launching a clip on Launchnik selects Rec'n'Run's pattern: stopping the track, or a clip with no pattern, selects none. Any other CV works too, read like a Combinator's pattern selection: 0 for no pattern, then patterns 1 to 8 in eight even steps up to 1.

The pattern buttons, Remote and the input share the selection: whichever changed last wins, as on Reason's Drum Sequencer. A pattern the input selects plays on from the place the song position matches. Unplugging the input leaves its pattern playing until something else selects one. With a cable in the input, a song opens with the pattern Launchnik is set to, not the one selected in Reason (see [0002](docs/adr/0002-the-pattern-input-keeps-its-own-selection.md)).

A control surface choosing, with Pattern Select, the pattern that Reason's selection already holds does not win over the input: choose another pattern, or click the pattern button on the panel.

## Clip recording

Press RECORD on Launchnik, or Record on a Launchpad Pro [MK3], so that it turns red, and launch a clip on a live track: at the next switch point, Launchnik tells Rec'n'Run, through the control cable of the live inputs, to record into the clip's pattern, and at the switch point after that to stop. Recording starts at the place in the pattern that the song position matches; an empty pattern gets the length of the switch intervals, so that one take fills it once. A note you strike a hair before the switch point is recorded on it. Launchnik records only while its switch intervals are a bar or longer. REC flashes while Rec'n'Run waits for the switch point and is lit while it records; RUN is switched on if it was paused, and stays on afterwards. Launch a clip on the track again while it records, and the next take follows without a gap: into the same clip, as another overdub, or into the clip you launched. A click on REC ends the recording at once, and a REC you switched on yourself stays on when Launchnik's recording ends.

What Launchnik records is kept, like anything else recorded, only with the next click on KEEP, REC, RUN or a pattern button. KEEP flashes while anything recorded is not yet kept: click it before you save the song, or the take is lost.

## Undoing a take

Messed up a take? Click UNDO, right of KEEP, and it is gone, with nothing else: what you recorded before and anything kept stay. Each click takes back one more step, newest first: a take, which is everything recorded into one pattern from the moment recording starts into it until it stops (all passes of an overdub are one take, unless you launched the clip again on Launchnik for another), or what a duplicate, clear, quantise or bake from Launchnik changed. Up to 16 steps can be taken back, but only those not yet kept; KEEP goes on flashing while anything is still not kept. UNDO is lit for a moment by each undo, and looks inactive while there is nothing to undo.

From Launchnik, double-click its CLEAR button, or double-tap Clear on a Launchpad: Launchnik tells the Rec'n'Run of the track it last recorded through, or of each if several recorded together, to undo, as if you clicked UNDO. Undoing while recording discards the take so far, and recording carries on as a new take.

A click on REC that ends a take keeps it, so UNDO is mainly for takes recorded through Launchnik, and for undoing while REC is still on. An undo cannot be undone: undoing a click on UNDO in Reason does nothing (see [0006](docs/adr/0006-undo-steps-live-only-in-the-realtime-code.md)).

## Duplicating patterns

Set output A of a Launchnik track to Rec'n'Run mode, with the top position of its switch, connect it to the Pattern Select input and the track's live outputs to the live inputs. Each launch button of the track then plays the pattern of its row, pattern 1 in row 1 and so on. When you duplicate a clip of that track onto another of its launch buttons, or a scene, Launchnik tells Rec'n'Run through the control cable to copy the source's pattern onto the destination's: notes and controllers, everything recorded so far, kept or not. What the destination held is replaced. Rec'n'Run copies at once, whether it is on, off or bypassed, running or not; if the destination is playing, the copy plays on from the same place, and if REC records into it, recording carries on on top of the copy.

The copy is not kept yet: KEEP flashes, so click it before you save the song. Undoing the duplicate in Reason does not take Rec'n'Run's copy back; undoing the keep after it does.

## Clearing patterns

Connected in the same way, clearing a clip of that track in Launchnik's clear mode, alone or with its scene, tells Rec'n'Run to erase the pattern of the clip's row: notes and controllers, everything recorded so far, kept or not. Rec'n'Run erases at once, whether it is on, off or bypassed, running or not; if the pattern is playing, its notes end. Only clear mode erases: switching a clip off in Launchnik's setup mode leaves its pattern as it is.

KEEP flashes if the pattern had been kept, so click it before you save the song. Undoing the clear in Reason brings Launchnik's clip back, but not Rec'n'Run's notes; undoing the keep after it does.

## Quantising patterns

Each pattern has a quantisation: off, or a grid of 1/32, 1/16, 1/8, 1/4, 1/2 or 1 bar, straight or as triplets, with a shuffle of 53%, 56%, 60%, 65%, 70% or 75%, or none. Rec'n'Run keeps your notes exactly as you played them and applies the quantisation as it plays them back, so you can change it or turn it off again at any time, and notes you overdub later are quantised too.

Quantised, the start of every note is played on the nearest step of the grid, counted from the pattern's first beat, and so is every press of the sustain pedal. With a shuffle, every second step is played later: at 75%, half a step. Triplet grids play without shuffle. Notes and presses keep their length; other controllers stay as they are. A note exactly halfway between two steps is played on the later one, and one that would land on the end of the pattern on its first beat. A note that now runs past the end of the pattern is cut off there. Two notes of the same pitch that land on the same step are played as one, with the higher velocity and the longer length; presses of the pedal that now overlap become one too. The display shows the notes where they are heard.

You set the quantisation from Launchnik: in its setup mode, its QUANTISE button opens quantise setup, where you choose the grid, triplets and shuffle, and whether quantisation is OFF, ON or AUTO. Connected as for recording, picking a clip of that track in Launchnik's quantise mode, alone or with its scene, gives the pattern of the clip's row that quantisation, or turns its quantisation off if Launchnik's is OFF. With AUTO, a pattern that Launchnik records into while it is empty gets it once recording is over, however it ends: while you record, the notes play as you played them. Changing Launchnik's quantisation while recording goes on changes what the pattern gets when it is over. Whatever you record into a pattern that is already quantised, also with a click on REC, plays as you played it until recording stops, and quantised from then on. A pattern recorded with a click on REC starts unquantised. Clearing a pattern turns its quantisation off; duplicating one copies it.

Rec'n'Run changes the quantisation at once, whether it is on, off or bypassed, running or not. If the pattern is playing, its notes end and it plays on from the same place; if REC records into it, recording carries on.

KEEP flashes if the quantisation changed, so click it before you save the song. Undoing the quantise in Reason does not bring the old quantisation back; undoing the keep after it does. Rec'n'Run does not follow Reason's global shuffle, which rack extensions cannot read.

### Baking

To record an overdub with a different quantisation, bake the pattern first: double-click Launchnik's QUANTISE button, or double-tap the quantise button of your Launchpad. Rec'n'Run then bakes the pattern of the clip you last recorded into through Launchnik: every note recorded so far stays where its quantisation plays it, whatever the quantisation becomes afterwards. The quantisation itself stays, for the notes you record next. Record a kick drum quantised to 1/4, bake it, set Launchnik's quantisation to 1/8 and record the hi-hats: they are quantised to 1/8, the kick drum stays on the crotchets.

Baking changes nothing you hear, and cannot be turned back except with UNDO, until the pattern is kept. Notes of a recording still going on are not baked, and neither are presses of the sustain pedal, which go on following the quantisation. Baking a pattern without quantisation does nothing.

Patterns kept by earlier versions of Rec'n'Run open unquantised; those that were quantised then keep the timing they were quantised to.

## Nudging early notes

Nobody's timing is perfect. With REC on, a note you strike up to a demisemiquaver (a 32nd note) before the pattern's first bar is recorded as struck on that bar: when the pattern comes round again while you overdub, and when it starts, from the transport, RUN or a clip launched on Launchnik. The note still ends where you let go of the key, so it gets shorter by as much as you were early; one let go before the bar still lasts a 64th note. Only the first bar nudges notes, and controllers are never nudged; nothing else is quantised as it is recorded. You hear every note at once: only what is recorded changes.

## Building and testing

```bash
python3 build45.py local45 Testing
```

### Building on Windows

Open a command prompt with the Visual Studio build tools set up, then tell the build where the Jukebox SDK is:

```bat
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
set JUKEBOX_SDK_DIR=C:\path\to\JukeboxSDK\SDK
set LINK=/FORCE:MULTIPLE
python build45.py local45 Testing
```

`JUKEBOX_SDK_DIR` is needed whenever this directory is not inside the SDK's `Examples` folder. `LINK=/FORCE:MULTIPLE` works around a clash over `frexp` between the SDK and Windows UCRT 10.0.26100 and newer. The build installs to `%APPDATA%\Propellerhead Software\RackExtensions_Dev`.

To render the graphics with `tools/preview.sh`, set `RE2DRENDER` to the path of `RE2DRender.exe`.

Recording and playing back controllers, reading the live inputs, which notes sound, which steps UNDO takes back, and what the display shows can be tested without Reason:

```bash
./tests/run.sh
```
