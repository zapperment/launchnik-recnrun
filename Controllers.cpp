#include "Controllers.h"

namespace {

const char kFormatVersion = '2';
const char kOldFormatVersion = '1';
const char kDigits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

int DigitValue(char iCharacter) {
	if (iCharacter >= 'A' && iCharacter <= 'Z') {
		return iCharacter - 'A';
	}
	if (iCharacter >= 'a' && iCharacter <= 'z') {
		return iCharacter - 'a' + 26;
	}
	if (iCharacter >= '0' && iCharacter <= '9') {
		return iCharacter - '0' + 52;
	}
	if (iCharacter == '-') {
		return 62;
	}
	if (iCharacter == '_') {
		return 63;
	}
	return -1;
}

// Characters per step: pitch bend 3, the others 2; switches are packed three
// steps to a character instead.
int CharactersPerStep(int iController) {
	return iController == CControllers::kPitchBend ? 3 : 2;
}

int Clamp(int iValue, int iMin, int iMax) {
	return iValue < iMin ? iMin : (iValue > iMax ? iMax : iValue);
}

// Switches are packed three steps to a character.
int SwitchCharacters(int iController, int iBars) {
	return (CControllers::StepCount(iController, iBars) + 2) / 3;
}

bool IsBars(int iBars) {
	return iBars == 1 || iBars == 2 || iBars == 4 || iBars == 8 || iBars == 16;
}

} // namespace

int CControllers::MaxValue(int iController) {
	return iController == kPitchBend ? kPitchBendMax : 127;
}

bool CControllers::IsSwitch(int iController) {
	return (iController >= kFirstSwitch && iController < kFirstSwitch + kSwitchCount) || iController == kSustain || iController == kFootSwitch;
}

int CControllers::StepCount(int iController, int iBars) {
	return (iController == kSustain ? kSustainStepsPerBar : kStepsPerBar) * iBars;
}

void CControllers::SetBars(int iPattern, int iBars) {
	if (iPattern < 0 || iPattern >= kPatternCount || !IsBars(iBars) || iBars == fBars[iPattern]) {
		return;
	}
	fBars[iPattern] = iBars;
	for (int controller = 0; controller < kControllerCount; ++controller) {
		short* steps = Steps(iPattern, controller);
		for (int step = StepCount(controller, iBars); step < StepCount(controller, kMaxBars); ++step) {
			steps[step] = -1;
		}
	}
	MarkChanged(iPattern);
}

short* CControllers::Steps(int iPattern, int iController) {
	return iController == kSustain ? fSustainSteps[iPattern] : fSteps[iPattern][iController];
}

const short* CControllers::Steps(int iPattern, int iController) const {
	return iController == kSustain ? fSustainSteps[iPattern] : fSteps[iPattern][iController];
}

CControllers::CControllers() {
	for (int pattern = 0; pattern < kPatternCount; ++pattern) {
		fBars[pattern] = kDefaultBars;
		fPlayedSustainLength[pattern] = -1.0;
		Clear(pattern);
		fChanged[pattern] = false;
	}
	for (int controller = 0; controller < kControllerCount; ++controller) {
		fLive[controller] = controller == kPitchBend ? kPitchBendRest : 0;
		fMovedSinceBatch[controller] = false;
		fOnSinceBatch[controller] = false;
		fOffSinceBatch[controller] = false;
		fTakenOver[controller] = false;
		fOutput[controller] = fLive[controller];
		fStepMoved[controller] = false;
		fStepOn[controller] = false;
		fStepSum[controller] = 0.0;
		fStepLast[controller] = fLive[controller];
	}
	fSustainPattern = -1;
	fSustainStep = -1;
	fSustainMoved = false;
	fSustainUp = false;
	fSustainDown = false;
	fRecordingPattern = -1;
	fRecordingStep = -1;
	fStepBatches = 0;
	fLastPosition = 0.0;
}

void CControllers::SetLive(int iController, int iValue) {
	if (iController < 0 || iController >= kControllerCount) {
		return;
	}
	const int value = Clamp(iValue, 0, MaxValue(iController));
	// Launchnik sends every controller when its track becomes live, and the
	// pedals as off when it no longer is; a pedal that stays as it is was not
	// moved.
	if ((iController == kSustain || iController == kFootSwitch) && value == fLive[iController]) {
		return;
	}
	fLive[iController] = value;
	fMovedSinceBatch[iController] = true;
	if (value > 0) {
		fOnSinceBatch[iController] = true;
	}
	else {
		fOffSinceBatch[iController] = true;
	}
}

void CControllers::FinishStep() {
	if (fRecordingPattern >= 0 && fRecordingStep >= 0 && fStepBatches > 0) {
		for (int controller = 0; controller < kControllerCount; ++controller) {
			if (!fStepMoved[controller] || controller == kSustain) {
				continue;
			}
			const int value = IsSwitch(controller) ? (fStepOn[controller] ? 127 : 0)
				: static_cast<int>(fStepSum[controller] / fStepBatches + 0.5);
			SetStep(fRecordingPattern, controller, fRecordingStep, value);
			// Where it ended up; recording the next step replaces it if the
			// controller is moved in it.
			if (fStepLast[controller] != value) {
				SetStep(fRecordingPattern, controller, (fRecordingStep + 1) % StepCount(controller, fBars[fRecordingPattern]), fStepLast[controller]);
			}
		}
	}
	fRecordingPattern = -1;
	fRecordingStep = -1;
	fStepBatches = 0;
	for (int controller = 0; controller < kControllerCount; ++controller) {
		fStepMoved[controller] = false;
		fStepOn[controller] = false;
		fStepSum[controller] = 0.0;
	}
}

void CControllers::FinishSustainStep() {
	if (fSustainPattern >= 0 && (fSustainMoved || fSustainDown)) {
		SetStep(fSustainPattern, kSustain, fSustainStep, fSustainUp ? 0 : 127);
	}
	fSustainPattern = -1;
	fSustainStep = -1;
	fSustainMoved = false;
	fSustainUp = false;
	fSustainDown = false;
}

void CControllers::RecordSustain(int iPattern, double iPosition, double iLength) {
	const int stepCount = StepCount(kSustain, fBars[iPattern]);
	const int step = Clamp(static_cast<int>(iPosition * stepCount / iLength), 0, stepCount - 1);
	if (iPattern != fSustainPattern || step != fSustainStep) {
		FinishSustainStep();
		fSustainPattern = iPattern;
		fSustainStep = step;
	}
	fSustainMoved = fSustainMoved || fMovedSinceBatch[kSustain];
	fSustainUp = fSustainUp || fOffSinceBatch[kSustain] || fLive[kSustain] == 0;
	fSustainDown = fSustainDown || fOnSinceBatch[kSustain] || fLive[kSustain] > 0;
}

void CControllers::Advance(bool iRunning, bool iRecording, int iPattern, double iPosition, double iLength, bool iRestarted) {
	const bool playing = iRunning && iPattern >= 0 && iPattern < kPatternCount && iLength > 0.0;

	// The pattern starting again from its beginning, or from anywhere after a
	// jump, hands every controller back to it, but for a sustain pedal that is
	// down.
	if (!playing || iRestarted || iPosition < fLastPosition) {
		for (bool& takenOver : fTakenOver) {
			takenOver = false;
		}
		fTakenOver[kSustain] = fLive[kSustain] > 0;
	}
	fLastPosition = playing ? iPosition : 0.0;

	if (playing && iRecording) {
		const int stepCount = StepCount(kModWheel, fBars[iPattern]);
		int step = static_cast<int>(iPosition * stepCount / iLength);
		step = Clamp(step, 0, stepCount - 1);
		if (iPattern != fRecordingPattern || step != fRecordingStep) {
			FinishStep();
			fRecordingPattern = iPattern;
			fRecordingStep = step;
		}
		for (int controller = 0; controller < kControllerCount; ++controller) {
			fStepSum[controller] += fLive[controller];
			fStepLast[controller] = fLive[controller];
			fStepMoved[controller] = fStepMoved[controller] || fMovedSinceBatch[controller];
			fStepOn[controller] = fStepOn[controller] || fOnSinceBatch[controller] || fLive[controller] > 0;
		}
		++fStepBatches;
		RecordSustain(iPattern, iPosition, iLength);
	}
	else {
		FinishStep();
		FinishSustainStep();
	}

	for (int controller = 0; controller < kControllerCount; ++controller) {
		if (playing && fMovedSinceBatch[controller]) {
			fTakenOver[controller] = true;
		}
		if (!playing || fTakenOver[controller]) {
			fOutput[controller] = fLive[controller];
		}
		else {
			if (controller == kSustain && fQuantisation[iPattern].IsOn()) {
				UpdatePlayedSustain(iPattern, iLength);
			}
			const int value = PlaybackValue(iPattern, controller, iPosition, iLength);
			if (value >= 0) {
				fOutput[controller] = value;
			}
			else if (controller == kSustain) {
				fOutput[controller] = fLive[controller];
			}
		}
		fMovedSinceBatch[controller] = false;
		fOnSinceBatch[controller] = false;
		fOffSinceBatch[controller] = false;
	}
}

int CControllers::PlaybackValue(int iPattern, int iController, double iPosition, double iLength) const {
	const short* steps = iController == kSustain && fQuantisation[iPattern].IsOn() ? fPlayedSustain[iPattern] : Steps(iPattern, iController);
	const int stepCount = StepCount(iController, fBars[iPattern]);
	const double at = iPosition * stepCount / iLength;
	const int step = Clamp(static_cast<int>(at), 0, stepCount - 1);
	const int value = steps[step];
	if (value < 0 || IsSwitch(iController)) {
		return value;
	}
	const int next = steps[(step + 1) % stepCount];
	if (next < 0) {
		return value;
	}
	double fraction = at - step;
	if (fraction < 0.0) {
		fraction = 0.0;
	}
	if (fraction > 1.0) {
		fraction = 1.0;
	}
	return static_cast<int>(value + (next - value) * fraction + 0.5);
}

double CControllers::GetOutput(int iController) const {
	if (iController < 0 || iController >= kControllerCount) {
		return 0.0;
	}
	const int value = fOutput[iController];
	if (iController == kPitchBend) {
		return (value - kPitchBendRest) / static_cast<double>(kPitchBendRest);
	}
	if (IsSwitch(iController)) {
		return value > 0 ? 1.0 : 0.0;
	}
	return value / 127.0;
}

void CControllers::QuantiseSustainSteps(const short iSteps[], int iStepCount, double iLength, double iBarLength, const TQuantisation& iQuantisation, short oSteps[]) {
	if (!iQuantisation.IsOn() || iLength <= 0.0 || iStepCount <= 0) {
		for (int step = 0; step < iStepCount; ++step) {
			oSteps[step] = iSteps[step];
		}
		return;
	}
	for (int step = 0; step < iStepCount; ++step) {
		oSteps[step] = -1;
	}
	const double stepLength = iLength / iStepCount;
	int step = 0;
	while (step < iStepCount) {
		int first = step;
		int last = step;
		int down = step;
		if (iSteps[step] == 127) {
			while (last + 1 < iStepCount && iSteps[last + 1] == 127) {
				++last;
			}
			step = last + 1;
			if (first > 0 && iSteps[first - 1] == 0) {
				--first;
			}
			if (last + 1 < iStepCount && iSteps[last + 1] == 0) {
				++last;
			}
		}
		else {
			const bool tap = iSteps[step] == 0 && (step == 0 || iSteps[step - 1] != 127) && (step + 1 == iStepCount || iSteps[step + 1] != 127);
			++step;
			if (!tap) {
				continue;
			}
		}
		// Where the pedal goes down, and where it goes down once quantised.
		const double target = iQuantisation.Start(down * stepLength, iLength, iBarLength);
		int targetStep = static_cast<int>(target / stepLength + 0.5);
		if (targetStep >= iStepCount) {
			targetStep = 0;
		}
		const int shift = targetStep - down;
		for (int from = first; from <= last; ++from) {
			const int to = from + shift;
			// On wins over off, and off over nothing, so overlapping presses
			// become one.
			if (to >= 0 && to < iStepCount && iSteps[from] > oSteps[to]) {
				oSteps[to] = iSteps[from];
			}
		}
	}
}

void CControllers::SetQuantisation(int iPattern, const TQuantisation& iQuantisation) {
	if (iPattern < 0 || iPattern >= kPatternCount || iQuantisation == fQuantisation[iPattern]) {
		return;
	}
	fQuantisation[iPattern] = iQuantisation;
	fPlayedSustainLength[iPattern] = -1.0;
}

void CControllers::UpdatePlayedSustain(int iPattern, double iLength) {
	if (iLength == fPlayedSustainLength[iPattern]) {
		return;
	}
	fPlayedSustainLength[iPattern] = iLength;
	QuantiseSustainSteps(fSustainSteps[iPattern], StepCount(kSustain, fBars[iPattern]), iLength, iLength / fBars[iPattern], fQuantisation[iPattern], fPlayedSustain[iPattern]);
}

bool CControllers::HoldsAny(int iPattern) const {
	for (int controller = 0; controller < kControllerCount; ++controller) {
		const short* steps = Steps(iPattern, controller);
		for (int step = 0; step < StepCount(controller, fBars[iPattern]); ++step) {
			if (steps[step] >= 0) {
				return true;
			}
		}
	}
	return false;
}

int CControllers::GetStep(int iPattern, int iController, int iStep) const {
	if (iPattern < 0 || iPattern >= kPatternCount || iController < 0 || iController >= kControllerCount || iStep < 0 || iStep >= StepCount(iController, fBars[iPattern])) {
		return -1;
	}
	return Steps(iPattern, iController)[iStep];
}

void CControllers::SetStep(int iPattern, int iController, int iStep, int iValue) {
	if (iPattern < 0 || iPattern >= kPatternCount || iController < 0 || iController >= kControllerCount || iStep < 0 || iStep >= StepCount(iController, fBars[iPattern])) {
		return;
	}
	int value = iValue < 0 ? -1 : Clamp(iValue, 0, MaxValue(iController));
	if (IsSwitch(iController) && value > 0) {
		value = 127;
	}
	short& step = Steps(iPattern, iController)[iStep];
	if (step != value) {
		step = static_cast<short>(value);
		MarkChanged(iPattern);
	}
}

void CControllers::MarkChanged(int iPattern) {
	fChanged[iPattern] = true;
	fPlayedSustainLength[iPattern] = -1.0;
}

void CControllers::Clear(int iPattern) {
	for (int controller = 0; controller < kControllerCount; ++controller) {
		short* steps = Steps(iPattern, controller);
		for (int step = 0; step < StepCount(controller, kMaxBars); ++step) {
			steps[step] = -1;
		}
	}
	MarkChanged(iPattern);
}

bool CControllers::TakeChanged(int iPattern) {
	const bool changed = fChanged[iPattern];
	fChanged[iPattern] = false;
	return changed;
}

int CControllers::Encode(int iPattern, char oText[]) const {
	int length = 0;
	const int bars = fBars[iPattern];
	for (int controller = 0; controller < kControllerCount; ++controller) {
		const short* steps = Steps(iPattern, controller);
		const int stepCount = StepCount(controller, bars);
		bool any = false;
		for (int step = 0; step < stepCount && !any; ++step) {
			any = steps[step] >= 0;
		}
		if (!any) {
			continue;
		}
		if (length == 0) {
			oText[length++] = kFormatVersion;
			oText[length++] = kDigits[bars];
		}
		oText[length++] = kDigits[controller];
		if (IsSwitch(controller)) {
			for (int character = 0; character < SwitchCharacters(controller, bars); ++character) {
				int packed = 0;
				for (int i = 2; i >= 0; --i) {
					const int step = character * 3 + i;
					const int state = step >= stepCount || steps[step] < 0 ? 0 : (steps[step] > 0 ? 2 : 1);
					packed = packed * 3 + state;
				}
				oText[length++] = kDigits[packed];
			}
			continue;
		}
		const int characters = CharactersPerStep(controller);
		const int nothing = (1 << (6 * characters)) - 1;
		for (int step = 0; step < stepCount; ++step) {
			const int value = steps[step] < 0 ? nothing : steps[step];
			for (int i = characters - 1; i >= 0; --i) {
				oText[length++] = kDigits[(value >> (6 * i)) & 63];
			}
		}
	}
	oText[length] = 0;
	return length;
}

bool CControllers::ReadHeader(const char iText[], int iLength, int& oBars, int& oAt) {
	if (iLength <= 0) {
		return false;
	}
	if (iText[0] == kOldFormatVersion) {
		oBars = kDefaultBars;
		oAt = 1;
		return true;
	}
	if (iText[0] != kFormatVersion || iLength < 2 || !IsBars(DigitValue(iText[1]))) {
		return false;
	}
	oBars = DigitValue(iText[1]);
	oAt = 2;
	return true;
}

bool CControllers::ReadController(const char iText[], int iLength, int iBars, int& ioAt, int& oController, short oSteps[]) {
	if (ioAt >= iLength) {
		return false;
	}
	const int controller = DigitValue(iText[ioAt++]);
	if (controller < 0 || controller >= kControllerCount) {
		return false;
	}
	oController = controller;
	if (IsSwitch(controller)) {
		const int switchCharacters = SwitchCharacters(controller, iBars);
		if (ioAt + switchCharacters > iLength) {
			return false;
		}
		for (int character = 0; character < switchCharacters; ++character) {
			int packed = DigitValue(iText[ioAt++]);
			if (packed < 0 || packed >= 27) {
				return false;
			}
			for (int i = 0; i < 3; ++i) {
				const int state = packed % 3;
				packed /= 3;
				const int step = character * 3 + i;
				if (step < StepCount(controller, iBars)) {
					oSteps[step] = static_cast<short>(state == 0 ? -1 : (state == 2 ? 127 : 0));
				}
			}
		}
		return true;
	}
	const int characters = CharactersPerStep(controller);
	const int nothing = (1 << (6 * characters)) - 1;
	const int stepCount = StepCount(controller, iBars);
	if (ioAt + characters * stepCount > iLength) {
		return false;
	}
	for (int step = 0; step < stepCount; ++step) {
		int value = 0;
		for (int i = 0; i < characters; ++i) {
			const int digit = DigitValue(iText[ioAt++]);
			if (digit < 0) {
				return false;
			}
			value = (value << 6) | digit;
		}
		oSteps[step] = static_cast<short>(value == nothing ? -1 : Clamp(value, 0, MaxValue(controller)));
	}
	return true;
}

bool CControllers::Load(int iPattern, const char iText[], int iLength) {
	Clear(iPattern);
	if (iLength <= 0) {
		return true;
	}
	int bars = 0;
	int at = 0;
	if (!ReadHeader(iText, iLength, bars, at)) {
		return false;
	}
	fBars[iPattern] = bars;
	short steps[kMaxSustainStepCount];
	while (at < iLength) {
		int controller = 0;
		if (!ReadController(iText, iLength, bars, at, controller, steps)) {
			Clear(iPattern);
			return false;
		}
		short* held = Steps(iPattern, controller);
		for (int step = 0; step < StepCount(controller, bars); ++step) {
			held[step] = steps[step];
		}
	}
	MarkChanged(iPattern);
	return true;
}
