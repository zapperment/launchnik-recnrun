#pragma once

// Vocabulary follows CONTEXT.md: quantisation, pattern, sustain.
//
// A pattern's quantisation: off, or a grid, straight or as triplets, with a
// shuffle. It is applied when the pattern is played and shown, never to the
// notes as recorded, so it can be changed or turned off at any time. Knows
// nothing of the host, so that it can be tested on the command line.
//
// Positions are in ticks (15360 PPQ), counted from the pattern's first beat.
struct TQuantisation {
	// The grids, finest first; kGridOff means no quantisation.
	enum EGrid {
		kGridOff,
		kGrid32nd,
		kGrid16th,
		kGrid8th,
		kGridQuarter,
		kGridHalf,
		kGridBar,
		kGridCount
	};
	// The shuffles: off, then 53%, 56%, 60%, 65%, 70% and 75%.
	static const int kShuffleCount = 7;
	static const int kShufflePercent[kShuffleCount];

	int fGrid = kGridOff;
	bool fTriplets = false;
	int fShuffle = 0;

	bool IsOn() const { return fGrid > kGridOff && fGrid < kGridCount; }
	bool operator==(const TQuantisation& iOther) const;
	bool operator!=(const TQuantisation& iOther) const { return !(*this == iOther); }

	// As Launchnik's quantisation message carries it: 0 for off, otherwise
	// 1 + (grid - 1) + 6 if triplets + 12 times the shuffle, up to 84. A value
	// out of range reads as off.
	static const int kMaxMessageValue = 84;
	int MessageValue() const;
	static TQuantisation FromMessageValue(int iValue);

	// The grid's step in ticks, for a bar iBarLength ticks long; 0 if off.
	double GridTicks(double iBarLength) const;

	// Where something that starts at iStart in a pattern iLength ticks long
	// is played: on the nearest step of the grid, a start exactly halfway on
	// the later one, every second step later by the shuffle, unless the grid
	// is triplets. One that would land on or after iLength is played at 0.
	// Off, or with iStart outside the pattern, it stays where it is.
	double Start(double iStart, double iLength, double iBarLength) const;
};
