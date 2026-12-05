#include "PatternSelection.h"

int CPatternSelection::StepOf(double iValue) {
	const double scaled = iValue * kPatternCount + 0.5;
	if (scaled < 1.0) {
		return 0;
	}
	if (scaled >= kPatternCount) {
		return kPatternCount;
	}
	return static_cast<int>(scaled);
}

void CPatternSelection::Load(const TReason& iReason, bool iConnected, double iValue, double iPlayPos) {
	fReason = iReason;
	fFromInput = iConnected;
	fInputStep = iConnected ? StepOf(iValue) : -1;
	fInputPattern = fInputStep - 1;
	SetInputStart(iPlayPos);
}

bool CPatternSelection::Update(const TReason& iReason, bool iConnected, double iValue, double iPlayPos) {
	if (iReason.fIndex != fReason.fIndex || iReason.fStart != fReason.fStart || iReason.fClicks != fReason.fClicks) {
		fFromInput = false;
	}
	fReason = iReason;

	// Unplugging is no change: the pattern the input chose goes on playing.
	// Plugging in is one.
	if (!iConnected) {
		fInputStep = -1;
		return false;
	}
	const int step = StepOf(iValue);
	if (step == fInputStep) {
		return false;
	}
	fInputStep = step;
	fFromInput = true;
	fInputPattern = step - 1;
	SetInputStart(iPlayPos);
	return true;
}

void CPatternSelection::SetInputStart(double iPlayPos) {
	fInputStart = static_cast<double>(static_cast<long long>(iPlayPos / kStartGrid + (iPlayPos < 0.0 ? -0.5 : 0.5))) * kStartGrid;
}

void CPatternSelection::Relaunch(double iPlayPos) {
	fInputPattern = Selected();
	fFromInput = true;
	SetInputStart(iPlayPos);
}

int CPatternSelection::Selected() const {
	const int index = fFromInput ? fInputPattern : fReason.fIndex;
	return (index >= 0 && index < kPatternCount) ? index : -1;
}

double CPatternSelection::Start() const {
	return fFromInput ? fInputStart : fReason.fStart;
}
