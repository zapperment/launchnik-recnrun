#pragma once

#include "Jukebox.h"
#include "Quantisation.h"

// One recorded note. Positions and lengths are in 15360 PPQ, counted from the
// first beat of the pattern.
struct TRecordedNote {
	TJBox_Int32 fStart;
	TJBox_Int32 fLength;
	TJBox_UInt8 fNoteNumber;
	TJBox_UInt8 fVelocity;
};

// A pattern as the realtime code holds it: its notes in the order they were
// recorded, as they were played, its quantisation, and the same as text,
// which is how the pattern is kept. It also holds its notes as they are
// played back, quantised (see docs/adr/0005), except the baked ones, which
// are played where they are (docs/adr/0007), and those of the take going
// on.
//
// The text is empty for a pattern without notes. Otherwise it is the format
// version "4", the pattern's length in bars as one character, its
// quantisation in two (the grid, plus 6 for triplets; the shuffle), how many
// of its first notes are baked in two (most significant first), and ten
// characters per note, each carrying six bits (A-Z, a-z, 0-9, "-", "_"), most
// significant first, of
//   start (23 bits) | length (23 bits) | note number (7 bits) | velocity (7 bits)
// A note is only ever added at the end, so an earlier text of the same pattern
// is always the start of a later one (docs/adr/0004). Version "2" had no
// quantisation, and version "1" no length either, so its patterns are four
// bars long, and 22 bits for start and length, with two unused bits on top.
// Version "3" had no baked notes, and a header of four characters.
class CPattern {
public:
	static const int kMaxNotes = 1000;
	static const int kNoteTextLength = 10;
	static const int kHeaderLength = 6;
	static const int kMaxTextLength = kHeaderLength + kMaxNotes * kNoteTextLength;
	// The largest start or length the text can carry, a little more than 16
	// bars of 16/2.
	static const TJBox_Int32 kMaxPosition = (1 << 23) - 1;
	// The lengths a pattern can have, in bars, and that of a pattern kept
	// before patterns had a length.
	static const int kDefaultBars = 4;
	static const int kMaxBars = 16;
	static bool IsBars(int iBars);

	void Clear();

	// Replaces the notes, the length and the quantisation with those of a kept
	// text. Notes that cannot be read are left out; a text of an unknown
	// version or length gives an empty pattern. An empty text leaves the
	// length as it is, and the quantisation off.
	void Load(const char iText[], int iLength);

	// The pattern's length in bars; setting it rewrites the text.
	int Bars() const { return fBars; }
	void SetBars(int iBars);

	// Adds a note at the end, unless the pattern is full.
	bool Add(const TRecordedNote& iNote);

	// The quantisation; setting another one rewrites the text.
	const TQuantisation& Quantisation() const { return fQuantisation; }
	void SetQuantisation(const TQuantisation& iQuantisation);

	// A bar of Reason's time signature in ticks, which the played notes
	// depend on; 4/4 until set.
	void SetBarLength(TJBox_Int32 iBarLength);
	TJBox_Int32 Length() const { return fBars * fBarLength; }

	// The notes as they are played: each where its quantisation puts it (see
	// PlayedNote()), and, while it is on, two of the same pitch that start
	// together as one, with the higher velocity and the longer length.
	int PlayedCount() const { return fPlayedCount; }
	const TRecordedNote& Played(int iIndex) const { return fPlayed[iIndex]; }

	// Where a note of a pattern iLength ticks long is played: its start as
	// iQuantisation puts it (TQuantisation::Start()), its length cut off at
	// iLength. A note that starts at or after iLength stays as it is.
	static TRecordedNote PlayedNote(const TRecordedNote& iNote, const TQuantisation& iQuantisation, TJBox_Int32 iLength, TJBox_Int32 iBarLength);

	// The notes from the iFirst-th on that the quantisation plays from iFrom
	// up to iTo but that were played (and recorded) before iFrom or from iTo
	// on, so that it moved them in, as they are played, into oNotes, which
	// must have room for kMaxNotes; returns how many. Two of the same pitch
	// moved onto the same place are one, as in Played().
	int MovedInto(int iFirst, TJBox_Int32 iFrom, TJBox_Int32 iTo, TRecordedNote oNotes[]) const;

	// A take: from BeginTake() until EndTake(), the notes added are played
	// as they were played, unquantised, while the others are played as the
	// quantisation puts them (launchnik-recnrun#33). Clearing or loading the
	// pattern meanwhile starts the take afresh with the notes it then holds.
	// EndTake() returns the index of the take's first note, or -1 if no take
	// was going on; TakeFrom() says the same while it goes on.
	void BeginTake();
	int EndTake();
	int TakeFrom() const { return fTakeFrom; }

	// Bakes the notes (launchnik#72): every note not yet baked, except those
	// of a take going on, is rewritten where the quantisation plays it, two
	// of the same pitch on the same place as one, and is played where it is
	// from then on, whatever the quantisation. The quantisation stays, for
	// the notes recorded afterwards. Returns false, changing nothing, while
	// the quantisation is off or there is nothing to bake.
	bool Bake();
	bool CanBake() const;
	// How many notes are baked: always the first ones.
	int BakedCount() const { return fBaked; }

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
		TQuantisation fQuantisation;
		int fBaked;
		int fFirstNoteAt;
	};
	static bool ReadInfo(const char iText[], int iLength, TTextInfo& oInfo);
	static bool ReadNote(const char iText[], const TTextInfo& iInfo, TRecordedNote& oNote);

private:
	void Encode();
	void EncodeHeader();
	void UpdatePlayed();
	void AddPlayed(const TRecordedNote& iNote, bool iAsPlayed);
	int BakeNotes(int iFrom, int iTo, const TQuantisation& iQuantisation);

	TRecordedNote fNotes[kMaxNotes];
	int fNoteCount = 0;
	char fText[kMaxTextLength + 1] = {};
	int fTextLength = 0;
	int fBars = kDefaultBars;
	TQuantisation fQuantisation;
	TJBox_Int32 fBarLength = 4 * 15360;
	TRecordedNote fPlayed[kMaxNotes];
	int fPlayedCount = 0;
	int fTakeFrom = -1;
	int fBaked = 0;
};
