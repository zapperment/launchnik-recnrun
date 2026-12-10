#pragma once

// Which pattern is the selected pattern: Reason's own selection (pattern
// buttons, Remote) or the pattern input, whichever changed last (CONTEXT.md, docs/adr/0002). Reason's selection is
// /transport/pattern_index, which the realtime code cannot write, so the
// pattern input's choice is held here beside it.
//
// No Jukebox calls, so that it can be tested without Reason.
class CPatternSelection {
public:
	static const int kPatternCount = 8;

	// The step of a pattern input value, as a Combinator reads it: 0 for no
	// pattern, 1 to 8 for patterns 1 to 8, the nearest of nine evenly spaced
	// steps from 0 to 1.
	static int StepOf(double iValue);

	// Reason's selection: its pattern index (-1 for none), its pattern start
	// position, and the count of pattern button clicks. A pattern plays in
	// step with the song position, wherever its pattern clip starts, but a new
	// pattern clip still counts as a change.
	struct TReason {
		int fIndex;
		double fStart;
		int fClicks;
	};

	// On the first batch, when a song is opened or the device inserted: the
	// pattern input is in charge if a cable is in it, so that the device
	// follows what Launchnik is set to; otherwise Reason's selection is.
	void Load(const TReason& iReason, bool iConnected, double iValue);

	// Once a batch. Returns true if the pattern input has just chosen a
	// pattern. Reason's selection counts as changed if any of its three parts
	// changed. If both change in the same batch, the pattern input wins.
	bool Update(const TReason& iReason, bool iConnected, double iValue);

	bool FromInput() const { return fFromInput; }
	// The selected pattern, 0 to 7, or -1 for none.
	int Selected() const;

private:
	TReason fReason = { -1, 0.0, 0 };
	bool fFromInput = false;
	// The pattern input's last step, or -1 while no cable is in it.
	int fInputStep = -1;
	int fInputPattern = -1;
};
