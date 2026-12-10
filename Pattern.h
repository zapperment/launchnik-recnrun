#pragma once

#include "Jukebox.h"

// One recorded note. Positions and lengths are in 15360 PPQ, counted from the
// first beat of the pattern.
struct TRecordedNote {
	TJBox_Int32 fStart;
	TJBox_Int32 fLength;
	TJBox_UInt8 fNoteNumber;
	TJBox_UInt8 fVelocity;
};

// A pattern as the realtime code holds it: its notes in the order they were
// recorded, and the same notes as text, which is how the pattern is kept.
//
// The text is empty for a pattern without notes. Otherwise it is the format
// version "2", the pattern's length in bars as one character, and ten
// characters per note, each carrying six bits (A-Z, a-z, 0-9, "-", "_"), most
// significant first, of
//   start (23 bits) | length (23 bits) | note number (7 bits) | velocity (7 bits)
// A note is only ever added at the end, so an earlier text of the same pattern
// is always the start of a later one (docs/adr/0004). Version "1" had no
// length, so its patterns are four bars long, and 22 bits for start and
// length, with two unused bits on top.
class CPattern {
public:
	static const int kMaxNotes = 1000;
	static const int kNoteTextLength = 10;
	static const int kMaxTextLength = 2 + kMaxNotes * kNoteTextLength;
	// The largest start or length the text can carry, a little more than 16
	// bars of 16/2.
	static const TJBox_Int32 kMaxPosition = (1 << 23) - 1;
	// The lengths a pattern can have, in bars, and that of a pattern kept
	// before patterns had a length.
	static const int kDefaultBars = 4;
	static const int kMaxBars = 16;
	static bool IsBars(int iBars);

	void Clear();

	// Replaces the notes, and the length, with those of a kept text. Notes
	// that cannot be read are left out; a text of an unknown version or
	// length gives an empty pattern. An empty text leaves the length as it is.
	void Load(const char iText[], int iLength);

	// The pattern's length in bars; setting it rewrites the text.
	int Bars() const { return fBars; }
	void SetBars(int iBars);

	// Adds a note at the end, unless the pattern is full.
	bool Add(const TRecordedNote& iNote);

	// Moves the start of every note that starts within the first iLength
	// ticks to the nearest multiple of iGrid, a note exactly halfway to the
	// later one; one that would move onto iLength moves onto 0 instead. A
	// note keeps its length, but is cut off at iLength. Notes of the same
	// pitch that end up starting together become one, with the higher
	// velocity and the longer length. The notes keep their order, so a
	// pattern that was quantised already keeps its text.
	void Quantise(TJBox_Int32 iGrid, TJBox_Int32 iLength);

	bool IsFull() const { return fNoteCount >= kMaxNotes; }
	int NoteCount() const { return fNoteCount; }
	const TRecordedNote& Note(int iIndex) const { return fNotes[iIndex]; }
	const char* Text() const { return fText; }
	int TextLength() const { return fTextLength; }

	// Whether iText is the start of this pattern's text (or all of it).
	bool StartsWith(const char iText[], int iLength) const;

	// Reading a text without a pattern, as the display does: its version,
	// its length in bars and where its first note starts, false for a text
	// that is empty or cannot be read; and one note of it, kNoteTextLength
	// characters, false for a note that cannot be read.
	struct TTextInfo {
		char fVersion;
		int fBars;
		int fFirstNoteAt;
	};
	static bool ReadInfo(const char iText[], int iLength, TTextInfo& oInfo);
	static bool ReadNote(const char iText[], const TTextInfo& iInfo, TRecordedNote& oNote);

private:
	void Encode();

	TRecordedNote fNotes[kMaxNotes];
	int fNoteCount = 0;
	char fText[kMaxTextLength + 1] = {};
	int fTextLength = 0;
	int fBars = kDefaultBars;
};
