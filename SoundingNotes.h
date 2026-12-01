#pragma once

// Vocabulary follows CONTEXT.md: sustain, pattern.
//
// The notes that sound: those whose keys are held, those of the pattern, and
// those that only sustain still holds (see docs/adr/0001). Says which notes to
// send to the instrument. Knows nothing of the host, so that it can be tested
// on the command line.
class CSoundingNotes {
public:
	static const int kNoteCount = 128;
	struct TEvent {
		unsigned char fNoteNumber;
		// 1..127 starts the note, 0 ends it.
		unsigned char fVelocity;
		int fFrame;
	};

	// Starts a batch; frames count from its start, times are in ticks and
	// never jump.
	void StartBatch();

	// While sustain is on, notes go on sounding; when it goes off, those only
	// it held end.
	void SetSustain(bool iOn);

	void KeyDown(int iNoteNumber, int iVelocity, int iFrame);
	void KeyUp(int iNoteNumber, int iFrame);

	// A note of the pattern, unless its key is held, which wins. It ends at
	// iEnd.
	void StartPatternNote(int iNoteNumber, int iVelocity, int iFrame, double iEnd);
	// Ends the pattern's notes that end before iBatchEnd.
	void EndPatternNotesUntil(double iBatchStart, double iBatchEnd, double iTicksPerFrame, int iLastFrame);
	// Ends all of the pattern's notes, whatever sustain does.
	void EndPatternNotes();

	// What to send, in the order of its frames; events on the same frame keep
	// the order they were made in, so a note ended and started again stays so.
	void Sort();
	int EventCount() const { return fEventCount; }
	const TEvent& Event(int iIndex) const { return fEvents[iIndex]; }

private:
	void Send(int iNoteNumber, int iVelocity, int iFrame);

	// What sustain holds a note for, once its key is up or the pattern has
	// ended it.
	enum ESustained { kNotSustained, kSustainedKey, kSustainedPatternNote };

	bool fSustain = false;
	bool fHeld[kNoteCount] = {};
	bool fPatternSounding[kNoteCount] = {};
	double fPatternNoteEnd[kNoteCount] = {};
	ESustained fSustained[kNoteCount] = {};

	static const int kMaxEvents = 1024;
	TEvent fEvents[kMaxEvents] = {};
	int fEventCount = 0;
};
