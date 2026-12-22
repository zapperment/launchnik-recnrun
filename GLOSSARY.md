# Launchnik Rec'n'Run

A Player rack extension for Reason that records notes into **patterns** and plays them back. It is a companion to Launchnik, which will select its patterns and control its recording, so that clips can be recorded from a Launchpad assigned to Launchnik.

## Language

**Pattern**:
One of eight note sequences held in the device, each as many bars long as its **length** says, in Reason's current time signature. These are Reason's own player patterns, but the device has no sequencer track, so there is no pattern lane to choose them from: it is meant to be controlled from Launchnik. It keeps in step with Reason's song position: its first bar falls on bar 1 of the song, and again each time its length has gone by, so a two-bar pattern starts on bars 1, 3, 5 and so on. However it starts, by the transport, a pattern button, the **pattern input** or a **record message**, and wherever the play position jumps, it plays from the place in it that the song position matches. Holds about 1,000 notes, each with its exact position, note number, velocity and length; they are kept as played, and its **quantisation** decides when they sound. It also holds the **controllers** played into it, in steps of a thirty-second of a bar (demisemiquavers in 4/4), which it plays back through the **controller outputs**, not to the instrument, as a player can only send notes. A step keeps the average of a pitch bend, mod wheel, aftertouch or control, and a switch as on if it was on at any moment during the step; the sustain pedal is held in finer steps (see **sustain**). A controller never moved in a pattern takes no room, and however much is played, a pattern never runs out of room for controllers.
_Avoid_: Clip (that is Launchnik's word for what a launch button holds), slot

**Length**:
How many bars a **pattern** lasts: 1, 2, 4, 8 or 16, in Reason's current time signature. An **empty** pattern takes one when recording starts into it: the one the **length message** brought if Launchnik's **record message** switched **REC** on, four bars if a click did, also when recording carries on into another empty pattern. A pattern that holds anything keeps its own, so an overdub plays at the pattern's length, whatever Launchnik's is. A **duplicate message** copies it with the rest. Patterns kept before patterns had a length are four bars long.
_Avoid_: Size, pattern length setting, switch interval (that is Launchnik's)

**Empty**:
Said of a **pattern** that holds no notes and no **controllers**, kept or not. Its **length** does not count until recording starts into it.

**Selected pattern**:
The **pattern** that **REC** records into and **RUN** plays, chosen with the pattern buttons 1 to 8, by a control surface or through the **pattern input**; whichever changed it last wins. At most one pattern is selected at a time, or none. A new device has pattern 1 selected. Reason decides how it is saved.

**REC**:
Records the notes and **controllers** the device receives into the **selected pattern** while the device is **running**, on top of the notes already in it (overdub). A played note wins over the same note of the pattern, which is ended first. A note is recorded as long as its key was held, whatever **sustain** does. A note struck a hair before the pattern's first bar is **nudged** onto it. A **controller** is replaced only in the steps in which it was moved while recording, and, where it ends up in the middle of a step, in the next step too; the others keep what they hold. Nothing removes a recorded controller yet. A note still held at the end of the pattern's last bar is cut off there; one still held when recording ends, or when another pattern is selected, ends at that moment, and recording carries on in the newly selected pattern. Without a selected pattern nothing is recorded, and REC stays lit. Notes beyond a full pattern are played but not recorded. What is recorded lasts only until the device is removed or the song is closed, unless it is **kept**. The notes come from a MIDI keyboard assigned to the device, or through the **live inputs**, from Launchnik, which passes on the keyboard assigned to it. Besides a click, Launchnik's **record message** switches it on and off; whichever changed last wins, so a click on REC while it is lit or flashing switches it off, also when Launchnik switched it on, and a record message switches it on again. Lit while it is on, flashing while it is **armed**. Inactive while the device is off or bypassed: it ignores clicks and record messages, and keeps whether it was on for when the device is switched on again, whatever the transport did meanwhile. Never saved, so a song never opens while recording.
_Avoid_: Arm, record mode

**Record message**:
What Launchnik sends on its control output to the **live inputs** for clip recording: **armed** when the user has picked the clip to record into, record at the **switch point** at which recording starts, and stop at the one at which it ends, or when it is called off. A record that follows another without a stop, when one **take** follows another at once, starts a new take, without a gap. Record switches **REC** on and plays the **selected pattern** from the place the song position matches, **running** the device if it was paused or not running; the **length message** comes just before it; stop switches off only what Launchnik switched on, so REC switched on with a click stays on, and **RUN** goes on. Unplugging the control input is a stop.
_Avoid_: Record command, record CV, trigger

**Length message**:
What Launchnik sends on its control output to the **live inputs** just before each **record message** that starts recording: the length of its switch intervals, in bars, which an **empty** pattern takes as its **length** when recording starts into it. Launchnik records only while its switch intervals are a bar or longer. A record without one counts as four bars.
_Avoid_: Interval message, bars message

**Duplicate message**:
What Launchnik sends on its control output to the **live inputs** when a duplicate copies one of its clips onto another of the same track, while that track's output A is in Launchnik's Rec'n'Run mode: a source and a destination **pattern**. At once, the device makes the destination an exact copy of the source, notes and **controllers**, everything recorded so far included, whether or not it is **kept**; what the destination held is gone. It does so whether the device is on, off or bypassed, **running** or not. If the destination is playing, the notes it sounds end and the copy plays on from the same place; if **REC** records into it, recording carries on on top of the copy, and keys still held start their notes afresh in it. The copy is not kept: **KEEP** flashes. Undoing the duplicate in Reason does not take the copy back; **UNDO** does, until it is kept, and undoing the next **keep** in Reason does.
_Avoid_: Copy message, duplicate command

**Clear message**:
What Launchnik sends on its control output to the **live inputs** when its clear mode clears one of its clips, while that track's output A is in Launchnik's Rec'n'Run mode: a **pattern**. At once, the device empties it, notes and **controllers**, everything recorded so far included, whether or not it is **kept**. It does so whether the device is on, off or bypassed, **running** or not. If the pattern is playing, the notes it sounds end; if **REC** records into it, recording carries on into the empty pattern. **KEEP** flashes unless the kept pattern was empty already. Undoing the clear in Reason does not bring the notes back; **UNDO** does, until it is kept, and undoing the next **keep** in Reason does.
_Avoid_: Erase message, delete message, clear command

**Quantise message**:
What Launchnik sends on its control output to the **live inputs** when its quantise mode picks one of its clips, alone or with its scene, while that track's output A is in Launchnik's Rec'n'Run mode: a **pattern**, just after the **quantisation** it is to get. At once, the device gives the pattern that quantisation, whether it is on, off or bypassed, **running** or not; the notes as recorded stay as they are, so a later quantise message can change it or turn it off again. **KEEP** flashes unless the quantisation is the one the pattern had. Undoing the quantise in Reason does not bring the old quantisation back; **UNDO** does, until it is kept, and undoing the next **keep** in Reason does.
_Avoid_: Quantise command, input quantise (nothing is quantised as it is recorded)

**Quantisation**:
How a **pattern** is played back in time: off, or a grid (1/32, 1/16, 1/8, 1/4, 1/2 or 1 bar, straight or as triplets) with a shuffle (off, or 53% to 75%; a triplet grid plays without). Playing it moves the start of each note, and each press of the sustain pedal as a whole, to the nearest step of the grid, counted from the pattern's first beat, a note exactly halfway to the later one, and every second step later by the shuffle; notes keep their lengths. A note that would start on the end of the pattern starts on its first beat instead, one that now runs past the end is cut off there, and two notes of the same pitch on the same step sound as one, with the higher velocity and the longer length. Other **controllers** are not moved. The notes are kept as they were played, so the quantisation can be changed or turned off at any time, except for **baked** notes, which stay where they are, and notes recorded afterwards are played quantised too, once the **take** that records them ends: until then, they play, and the display shows them, as they were played, while the pattern's other notes are quantised. The **display** shows the notes where they are heard. An **empty** pattern's quantisation is off, unless the **quantisation message** before Launchnik's **record message** gives it one; it gets that quantisation only when the **take** ends, however it ends, so that the notes play as they were played while they are being recorded, and not at all if nothing was recorded. A **quantise message** for that pattern while the take goes on gives it nothing at once, but replaces the quantisation it gets when the take ends; a **duplicate message** copies it, a **clear message** turns it off. It is kept with the pattern's notes.
_Avoid_: Quantise (that is what the **quantise message** asks for), groove, swing

**Quantisation message**:
What Launchnik sends on its control output to the **live inputs** just before each **quantise message**, and just before each **record message** that starts recording: a **quantisation**, which the quantise message gives its pattern, and which an **empty** pattern takes when the **take** recorded into it ends. Before a record message it is off unless Launchnik's quantise setting is AUTO.
_Avoid_: Quantise settings message, groove message

**Bake**:
To make the timing of a **pattern**'s notes permanent: every note recorded so far is kept where its **quantisation** plays it, two of the same pitch on the same step as one and one that ran past the end cut off, and is played there from then on, whatever the quantisation becomes; its timing as played is gone. The quantisation stays, for the notes recorded afterwards, so that an overdub can be quantised differently: kick drums baked on crotchets stay where they are while hi-hats recorded later are quantised to quavers. A **take** going on is not baked; its notes are quantised as usual when it ends, and a later bake bakes them. Presses of the sustain pedal are not baked: they go on following the quantisation. Baking a pattern without quantisation, or with nothing new to bake, changes nothing. A bake is a **step**, so **UNDO** takes it back until it is **kept**; **KEEP** flashes. What is heard does not change.
_Avoid_: Freeze, commit, apply quantisation, render

**Bake message**:
What Launchnik sends on its control output to the **live inputs** when the user double-clicks its quantise button, or double-taps the quantise button of a Launchpad: the **pattern** of the most recent recording through Launchnik, which the device **bakes** at once, whether it is on, off or bypassed, **running** or not. Undoing the double-click in Reason does not take the bake back; **UNDO** does, until it is kept.
_Avoid_: Bake command, freeze message

**Armed**:
Said of REC between Launchnik's armed and its record or stop. Nothing is recorded, but notes struck meanwhile wait, as with REC on, so that one struck a hair before recording starts is **nudged** onto the first bar. REC flashes.
_Avoid_: Record-ready, pending

**Live inputs**:
The three jacks on the back panel, gate, note and control, that receive what Launchnik's live outputs pass on: notes and **controllers**, in Poly CV, so that one cable carries all notes held at once. The gate and note inputs also take ordinary monophonic gate and note CV, such as a Matrix's. Whatever arrives is passed on at once, always: notes to the instrument, also while the device is off, not **running** or not recording, and controllers to the **controller outputs**. Notes from the live inputs and from a keyboard assigned to the device are treated alike.
_Avoid_: Live CV In (that is only the caption), Poly inputs

**Pattern input**:
The jack on the back panel, captioned Pattern Select in the CV In section, through which a Launchnik CV output in pattern mode, or any other CV, chooses the **selected pattern**. Its value is rounded to the nearest of nine evenly spaced steps, as a Combinator does: 0 or below stands for no pattern, 1/8 for pattern 1, and so on up to 8/8 or above for pattern 8. A change of step chooses that pattern, which plays on from the place the song position matches; a pattern button or a control surface choosing a pattern afterwards wins in turn. A song opens, and a device is inserted, with the input in charge if a cable is in it, so that the device follows what Launchnik is set to; without one, the pattern chosen in Reason is. Plugging a cable in counts as a change; unplugging it does not, so the pattern it chose goes on playing.
_Avoid_: Pattern CV in

**Controllers**:
Pitch bend, mod wheel, channel aftertouch, the **pedals**, Control 1 to Control 8 and Switch 1 to Switch 8, as Launchnik's control output passes them on. Controls and switches can also come from a keyboard assigned to the device itself, through Remote.
_Avoid_: CC, performance controllers

**Pedals**:
The sustain pedal and the foot switch, each either off or on, and the expression pedal, from 0 to 127. They reach the device only through the **live inputs**. Unplugging the control input puts the sustain pedal and the foot switch off.
_Avoid_: Damper, hold (sustain pedal), legato pedal (foot switch), volume pedal (expression pedal)

**Sustain**:
What the sustain pedal's **controller output** emits, whether it comes from the **live inputs** or from the **selected pattern**. While it is on, every note that sounds goes on sounding after its key is let go or, in a **pattern**, after its end, until sustain goes off or the note is struck again, by a key or by the pattern. It holds notes also while the device is off, not **running** or not recording; only bypassing the device ends them. A pattern holds it in four steps to a demisemiquaver: on wherever the pedal was down while recording, off wherever it was let go, and off in a step in which it was both. In a step that holds nothing, sustain is whatever the live pedal is. A live pedal that is down when the pattern starts again stays in charge until the pattern next starts with the pedal up. Notes held only by sustain ring on over the end of the pattern; when the pattern's playback stops, jumps or changes to another pattern, the pattern's notes end all the same.
_Avoid_: Hold, damper

**Controller outputs**:
The jacks on the back panel, one for each **controller**, captioned Control CV Out, that emit as monophonic CV what arrives on the **live inputs** or is played back from the **selected pattern**. Played back, a controller glides in a straight line from step to step, and a switch jumps. Moving a controller on the live inputs takes its output over from the pattern until the pattern next starts from its beginning; the other outputs go on playing back. This is the only way the device passes controllers on: they reach an instrument through cables from these outputs.
_Avoid_: CV outs, control outputs (Launchnik's control output is a live output)

**Nudge**:
What REC does with a note struck up to a demisemiquaver before the **selected pattern**'s first bar: it records the note as struck on that bar, whether the pattern comes round again while overdubbing or starts there, by the transport or by **RUN**, which may only be known at that moment. A nudged note still ends where its key was let go, so it is shorter by as much as it was early; one let go before the bar still lasts a hemidemisemiquaver. A note struck while REC is on but the device is not yet recording counts too. One struck while REC is **armed** is nudged onto the moment recording starts, wherever that falls in the pattern. Otherwise only the first bar nudges, not other bars nor the moment REC is switched on, and **controllers** are never nudged. You hear every note at once; the nudge only changes what is recorded.
_Avoid_: Quantise (that is what the **quantise message** does, to a whole pattern), snap

**Running**:
Said of the device while it plays the **selected pattern**. It starts and stops with Reason's transport, every time, and **RUN** starts or pauses it on its own. It is not saved: a song always opens with the device not running. While the device is off or bypassed it is not running and ignores **RUN**.
_Avoid_: Playing (that is Reason's transport)

**RUN**:
The button that shows whether the device is **running**. A press starts it while Reason is stopped, to hear a pattern on its own (from its first bar, at the song tempo, and **REC** records then too), and pauses it while Reason plays; the next transport start runs it again. Inactive while the device is off or bypassed. Available to a control surface, but not automatable.
_Avoid_: Play, start

**ON**:
The player's on/off button. While it is off the device passes on the notes it receives and does nothing else, and **RUN** looks inactive. Switched on again, the device is **running** if Reason is playing. Saved with the song, not with the **patch**, and available to a control surface. A new device has it on.
_Avoid_: Bypass, power

**Keep**:
To copy everything recorded so far, in all eight **patterns**, into the device's saved state, so that it is saved with the song and the **patch**. Every click on **KEEP**, **REC**, **RUN** or a pattern button keeps, unless nothing new was recorded; a click on **ON** or **UNDO** does not, and neither can a control surface or Launchnik, so a **take** recorded through Launchnik is lost when the song is saved without a click on the panel. A keep forgets every **step**, so **UNDO** cannot take back what is kept. Each keep is one undo step in Reason, so Reason's undo takes back the last keep, together with anything recorded since that is not yet kept.
_Avoid_: Save, commit

**KEEP**:
The button beside **RUN** that shows whether anything recorded is not yet **kept**, and keeps it when clicked. It flashes from the moment anything is recorded or copied by a **duplicate message**, or anything kept is erased by a **clear message** or moved by a **quantise message**, also while recording goes on, lit first and then changing every quarter of a second, whatever the transport does, and looks inactive while everything is kept. It works whether the device is on, off or bypassed. Every click that keeps, on KEEP or another button, stops the flashing, which starts again as soon as anything more is recorded. Not available to a control surface.
_Avoid_: Save, commit

**Take**:
What one recording records into one **pattern**, notes and **controllers**: from the moment recording starts into the pattern until it stops, because **REC** goes off, Launchnik's **record message** says stop, the transport stops or another pattern is selected, in which case recording carries on as a new take there. Launchnik's record message sent again without a stop also ends a take and starts the next one into the same pattern; a note still held then belongs to the new one. Otherwise all the passes of an overdub round the pattern are one take. A take is a **step** until it is **kept**.
_Avoid_: Recording (that is what REC does), pass, overdub

**Step**:
One change of the **patterns** not yet **kept** that **UNDO** can take back: a **take**, or what a **duplicate message**, **clear message**, **quantise message** or **bake message** changed. The device remembers up to 16 steps, newest first; a seventeenth makes the oldest one impossible to undo, though it stays not kept until it is kept. Every **keep** forgets all steps, and so does undoing a keep in Reason, which drops whatever was not yet kept. Steps are not saved.
_Avoid_: Undo step (that is Reason's), history entry, action

**UNDO**:
The button to the right of **KEEP** that undoes the newest **step**: the **patterns** become exactly what they were just before it, notes, **controllers**, **length** and **quantisation**, and the step is forgotten, so the next undo takes back the step before. Only what is not yet **kept** can be undone; kept data is Reason's undo's business. **KEEP** goes on flashing while anything is still not kept. Undoing a **take** that is still being recorded discards it so far, and recording carries on as a new take from that moment, with keys still held starting their notes afresh. If an undone pattern is playing, the notes it sounds end and it plays on from the same place. Besides a click, Launchnik's **undo message** undoes. Inactive while there is no step to undo, otherwise unlit, and lit for 200 milliseconds by every undo. It works whether the device is on, off or bypassed. A click on it keeps nothing. Like every click that reaches the device, it is a step of Reason's undo history, named Undo Recording, but undoing it in Reason takes nothing back, as an undo cannot be undone; redoing it undoes once more. Not available to a control surface.
_Avoid_: Kill, revert, discard, Reason's undo

**Undo message**:
What Launchnik sends on its control output to the **live inputs** when the user double-clicks its clear button, or double-taps the clear button of a Launchpad, to the track of the most recent recording through Launchnik: the device does what a click on **UNDO** does, and does nothing if there is no **step** to undo.
_Avoid_: Kill message, undo command

**Display**:
The green screen on the front panel that shows what the **selected pattern** holds at this moment, everything recorded so far included, whether or not it is **kept**, in **lanes**, across the whole pattern from its first beat, whatever its **length**. It follows recording as it happens, and duplicate, clear and quantise messages at once. While the device is **running**, the **playhead** moves across it. Without a selected pattern it is empty.
_Avoid_: LC display, screen, big display (that is Launchnik's)

**Lane**:
A horizontal strip of the **display** for one kind of data, with its label at the top left: notes, velocity, then each **controller** in turn. A lane is shown only while the **selected pattern** holds something for it, and the shown lanes share the display's height; the notes lane is the tallest. Notes are a piano roll, velocity a bar at each note's start, a controller a filled graph of its steps, a switch or pedal a block wherever it is on. A controller is shown as its output holds it: through steps that hold nothing it keeps the value of the step before, round the end of the pattern as it loops, so a switch shows from where it went on until it went off. Only the sustain pedal shows nothing in steps that hold nothing, as the live pedal is in charge there.
_Avoid_: Track, row, channel

**Playhead**:
The vertical line across the **display** that shows where the **selected pattern** plays or records while the device is **running**, moving smoothly from left to right with the music. It is hidden while the device is not running.
_Avoid_: Position line, cursor, play position (that is Reason's)

**Patch**:
The device settings saved in a `.repatch` file and loaded with the patch browser: the eight **kept** **patterns**. Loading one replaces all eight. The Init Patch has eight empty patterns. **ON** is saved only with the song, **REC** and **running** not at all.

## Relationships

- **Launchnik** selects the **selected pattern** through the **pattern input**, switches **REC** with **record messages**, passes on notes and **controllers** to be recorded through the **live inputs**, copies **patterns** with **duplicate messages**, erases them with **clear messages**, quantises them with **quantise messages**, **bakes** them with **bake messages** and takes back their newest **step** with **undo messages**.
