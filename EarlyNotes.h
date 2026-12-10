#pragma once

// Notes struck in the last demisemiquaver, held back from recording in case
// the selected pattern's first bar comes within that time, so that they can
// be nudged onto it (CONTEXT.md, "Nudge"). A pattern can start without
// warning (a clip launched through the pattern input, the transport, RUN),
// so every note struck while REC is on waits here first. One that is not
// nudged in time is recorded where it was played, if it was struck while
// recording.
//
// Times are in ticks (15360 PPQ) since the device was created, as CRecNRun's
// fElapsed. No Jukebox calls, so that it can be tested without Reason.
class CEarlyNotes {
public:
	// How early a note may be struck and still be nudged: a demisemiquaver.
	static constexpr double kWindow = 15360.0 / 8.0;
	// A nudged note let go before the bar still lasts a hemidemisemiquaver.
	static constexpr double kMinimumNudgedLength = 15360.0 / 16.0;
	static const int kMaxNotes = 64;

	struct TNote {
		int fNoteNumber;
		int fVelocity;
		double fStruck;
		bool fHeld;
		double fReleased;
		// Where the note would be recorded if it is not nudged: the pattern
		// being recorded when it was struck (-1 for none) and its position
		// in that pattern.
		int fPattern;
		double fPosition;
	};

	// Returns false if no more notes fit; the note is then to be recorded at
	// once, as if there were no nudging.
	bool Strike(int iNoteNumber, int iVelocity, double iTime, int iPattern, double iPosition);

	// Returns true if the note let go was waiting here (the latest one struck
	// with that number and still held).
	bool Release(int iNoteNumber, double iTime);

	// The selected pattern's first bar comes at iStart: takes out the notes
	// struck up to kWindow before it, in the order they were struck, into
	// oNotes. Returns how many.
	int TakeNudged(double iStart, TNote oNotes[kMaxNotes]);

	// Takes out the notes struck at iFrom or later, in the order they were
	// struck: those waiting when recording starts.
	int TakeFrom(double iFrom, TNote oNotes[kMaxNotes]);

	// Takes out the notes that can no longer be nudged by a first bar at
	// iNextStart or later.
	int TakeExpired(double iNextStart, TNote oNotes[kMaxNotes]);

	void Clear() { fCount = 0; }
	int Count() const { return fCount; }

private:
	template <typename TPredicate>
	int Take(TPredicate iTaken, TNote oNotes[kMaxNotes]);

	TNote fNotes[kMaxNotes];
	int fCount = 0;
};
