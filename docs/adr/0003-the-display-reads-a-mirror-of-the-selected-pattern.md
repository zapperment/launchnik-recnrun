# The display reads a mirror of the selected pattern

The **display** shows the **selected pattern**. The realtime code already shows all eight patterns as realtime strings, five parts of notes and two of controllers each, 56 strings in all. A custom display can only draw what it lists among its values, or loads them itself, and only listed values make it redraw. Recon redraws every display once for each value it lists while it builds the rack window, and the display is very large (2,789 × 1,483 px). So listing the 56 strings and the selection would add something like half a second each time the rack window is built (see Launchnik's bug #23).

Instead, the realtime code mirrors the selected pattern into seven more realtime strings, in the encoding it already uses for keeping. An eighth string holds the pattern's length in ticks as digits, since that depends on the time signature. At first, the display listed only those eight. It is drawn in C++ and decodes them with the same code that loads a kept pattern. When the selection changes, or the selected pattern changes, the realtime code rewrites the mirror. It respects the limit of one write every 25 ms for each string.

Since patterns can be 16 bars long, the mirror of the controllers takes up to eight strings, and the display would list fifteen. So it lists only the length and a **revision**, a short string the realtime code changes once it has written every part of the mirror; drawing, the display loads the parts itself, which every display callback may do. Only listed values make it redraw, and the revision changes whenever the mirror does.

## Considered options

- **List all 56 strings and the selection.** This needs no new properties, but it costs load time on every rack-window build and redraws the display whenever any pattern changes.
- **Listing every part of the mirror.** Simplest, but up to fifteen values on the largest display.
- **A summary at display resolution**, such as a downsampled piano roll and graphs. That would be fewer bytes, but it means a second encoding to maintain, and the notes still need several strings.

## Consequences

- The **playhead** is drawn by a second display on top, which lists only where the pattern is and how long it lasts at the current tempo, as a ninth string; a C++ custom display can only list the device's own properties, not the tempo. Moving it then does not draw the whole pattern again. The host passes the realtime code's reports to a display only now and then, so this display is drawn every 20 ms and moves the playhead on at tempo between reports (see `Playhead.h`).
- There are nine more realtime properties and a native object for the playhead. They are not saved, so they change no song.
- What the display shows can trail recording by up to 25 ms.
