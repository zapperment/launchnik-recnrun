#pragma once

// Which pattern is the selected pattern, and where it starts: Reason's own
// selection (pattern buttons, Remote) or the pattern input,
// whichever changed last (CONTEXT.md, docs/adr/0002). Reason's selection is
// /transport/pattern_index, which the realtime code cannot write, so the
// pattern input's choice is held here beside it.
//
// No Jukebox calls, so that it can be tested without Reason.
class CPatternSelection {
public:
	static const int kPatternCount = 8;
	// Ticks (15360 PPQ) of a demisemiquaver, the grid a pattern chosen by the
	// pattern input starts on.
	static constexpr double kStartGrid = 1920.0;

	// The step of a pattern input value, as a Combinator reads it: 0 for no
	// pattern, 1 to 8 for patterns 1 to 8, the nearest of nine evenly spaced
	// steps from 0 to 1.
	static int StepOf(double iValue);

	// Reason's selection: its pattern index (-1 for none), its pattern start
	// position, and the count of pattern button clicks.
	struct TReason {
		int fIndex;
		double fStart;
		int fClicks;
	};

	// On the first batch, when a song is opened or the device inserted: the
	// pattern input is in charge if a cable is in it, so that the device
	// follows what Launchnik is set to; otherwise Reason's selection is.
	void Load(const TReason& iReason, bool iConnected, double iValue, double iPlayPos);

	// Once a batch. Returns true if the pattern input has just chosen a
	// pattern; its start is then iPlayPos on the grid, or is to be set with
	// SetInputStart() once Reason's transport starts. Reason's selection
	// counts as changed if any of its three parts changed. If both change in
	// the same batch, the pattern input wins.
	bool Update(const TReason& iReason, bool iConnected, double iValue, double iPlayPos);

	// Sets where the pattern input's pattern starts: iPlayPos on the grid.
	void SetInputStart(double iPlayPos);

	// Launchnik's record message: the selected pattern plays from its first
	// bar from iPlayPos on the grid, as if the pattern input had just chosen
	// it. A later change of either selection wins as usual.
	void Relaunch(double iPlayPos);

	bool FromInput() const { return fFromInput; }
	// The selected pattern, 0 to 7, or -1 for none.
	int Selected() const;
	// Where the selected pattern's first bar lies, in ticks of the song.
	double Start() const;

private:
	TReason fReason = { -1, 0.0, 0 };
	bool fFromInput = false;
	// The pattern input's last step, or -1 while no cable is in it.
	int fInputStep = -1;
	int fInputPattern = -1;
	double fInputStart = 0.0;
};
