#include "Quantisation.h"

const int TQuantisation::kShufflePercent[kShuffleCount] = { 50, 53, 56, 60, 65, 70, 75 };

namespace {

// A whole note, in ticks.
const double kWholeNote = 4 * 15360.0;

} // namespace

bool TQuantisation::operator==(const TQuantisation& iOther) const {
	if (!IsOn() || !iOther.IsOn()) {
		return IsOn() == iOther.IsOn();
	}
	return fGrid == iOther.fGrid && fTriplets == iOther.fTriplets && fShuffle == iOther.fShuffle;
}

int TQuantisation::MessageValue() const {
	if (!IsOn()) {
		return 0;
	}
	const int shuffle = fShuffle >= 0 && fShuffle < kShuffleCount ? fShuffle : 0;
	return 1 + (fGrid - 1) + (fTriplets ? 6 : 0) + 12 * shuffle;
}

TQuantisation TQuantisation::FromMessageValue(int iValue) {
	TQuantisation quantisation;
	if (iValue < 1 || iValue > kMaxMessageValue) {
		return quantisation;
	}
	const int value = iValue - 1;
	quantisation.fGrid = 1 + value % 6;
	quantisation.fTriplets = (value / 6) % 2 == 1;
	quantisation.fShuffle = value / 12;
	return quantisation;
}

double TQuantisation::GridTicks(double iBarLength) const {
	double ticks = 0.0;
	switch (fGrid) {
		case kGrid32nd: ticks = kWholeNote / 32; break;
		case kGrid16th: ticks = kWholeNote / 16; break;
		case kGrid8th: ticks = kWholeNote / 8; break;
		case kGridQuarter: ticks = kWholeNote / 4; break;
		case kGridHalf: ticks = kWholeNote / 2; break;
		case kGridBar: ticks = iBarLength; break;
		default: return 0.0;
	}
	return fTriplets ? ticks * 2.0 / 3.0 : ticks;
}

double TQuantisation::Start(double iStart, double iLength, double iBarLength) const {
	const double grid = GridTicks(iBarLength);
	if (grid <= 0.0 || iStart < 0.0 || iStart >= iLength) {
		return iStart;
	}
	// Rounded to whole ticks, so that every step of a straight grid of 4/4
	// lies on a tick and a triplet one on the nearest.
	const long long step = static_cast<long long>(iStart / grid + 0.5);
	double start = static_cast<double>(static_cast<long long>(step * grid + 0.5));
	if (step % 2 == 1 && !fTriplets && fShuffle > 0 && fShuffle < kShuffleCount) {
		start += static_cast<double>(static_cast<long long>((kShufflePercent[fShuffle] - 50) * 2 * grid / 100.0 + 0.5));
	}
	return start >= iLength ? 0.0 : start;
}
