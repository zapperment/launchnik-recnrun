#include "Controllers.h"

namespace {

const char kFormatVersion = '1';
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

const int kSwitchCharacters = (CControllers::kStepCount + 2) / 3;

} // namespace

int CControllers::MaxValue(int iController) {
	return iController == kPitchBend ? kPitchBendMax : 127;
}

bool CControllers::IsSwitch(int iController) {
	return iController >= kFirstSwitch && iController < kControllerCount;
}

CControllers::CControllers() {
	for (int pattern = 0; pattern < kPatternCount; ++pattern) {
		Clear(pattern);
		fChanged[pattern] = false;
	}
	for (int controller = 0; controller < kControllerCount; ++controller) {
		fLive[controller] = controller == kPitchBend ? kPitchBendRest : 0;
		fMovedSinceBatch[controller] = false;
		fOnSinceBatch[controller] = false;
		fTakenOver[controller] = false;
		fOutput[controller] = fLive[controller];
		fStepMoved[controller] = false;
		fStepOn[controller] = false;
		fStepSum[controller] = 0.0;
	}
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
	fLive[iController] = value;
	fMovedSinceBatch[iController] = true;
	if (value > 0) {
		fOnSinceBatch[iController] = true;
	}
}

void CControllers::FinishStep() {
	if (fRecordingPattern >= 0 && fRecordingStep >= 0 && fStepBatches > 0) {
		for (int controller = 0; controller < kControllerCount; ++controller) {
			if (!fStepMoved[controller]) {
				continue;
			}
			const int value = IsSwitch(controller) ? (fStepOn[controller] ? 127 : 0)
				: static_cast<int>(fStepSum[controller] / fStepBatches + 0.5);
			SetStep(fRecordingPattern, controller, fRecordingStep, value);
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

void CControllers::Advance(bool iRunning, bool iRecording, int iPattern, double iPosition, double iLength, bool iRestarted) {
	const bool playing = iRunning && iPattern >= 0 && iPattern < kPatternCount && iLength > 0.0;

	// The pattern starting again from its beginning, or from anywhere after a
	// jump, hands every controller back to it.
	if (!playing || iRestarted || iPosition < fLastPosition) {
		for (bool& takenOver : fTakenOver) {
			takenOver = false;
		}
	}
	fLastPosition = playing ? iPosition : 0.0;

	if (playing && iRecording) {
		int step = static_cast<int>(iPosition * kStepCount / iLength);
		step = Clamp(step, 0, kStepCount - 1);
		if (iPattern != fRecordingPattern || step != fRecordingStep) {
			FinishStep();
			fRecordingPattern = iPattern;
			fRecordingStep = step;
		}
		for (int controller = 0; controller < kControllerCount; ++controller) {
			fStepSum[controller] += fLive[controller];
			fStepMoved[controller] = fStepMoved[controller] || fMovedSinceBatch[controller];
			fStepOn[controller] = fStepOn[controller] || fOnSinceBatch[controller] || fLive[controller] > 0;
		}
		++fStepBatches;
	}
	else {
		FinishStep();
	}

	for (int controller = 0; controller < kControllerCount; ++controller) {
		if (playing && fMovedSinceBatch[controller]) {
			fTakenOver[controller] = true;
		}
		if (!playing || fTakenOver[controller]) {
			fOutput[controller] = fLive[controller];
		}
		else {
			const int value = PlaybackValue(iPattern, controller, iPosition, iLength);
			if (value >= 0) {
				fOutput[controller] = value;
			}
		}
		fMovedSinceBatch[controller] = false;
		fOnSinceBatch[controller] = false;
	}
}

int CControllers::PlaybackValue(int iPattern, int iController, double iPosition, double iLength) const {
	const double at = iPosition * kStepCount / iLength;
	int step = static_cast<int>(at);
	step = Clamp(step, 0, kStepCount - 1);
	const int value = fSteps[iPattern][iController][step];
	if (value < 0 || IsSwitch(iController)) {
		return value;
	}
	const int next = fSteps[iPattern][iController][(step + 1) % kStepCount];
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

int CControllers::GetStep(int iPattern, int iController, int iStep) const {
	if (iPattern < 0 || iPattern >= kPatternCount || iController < 0 || iController >= kControllerCount || iStep < 0 || iStep >= kStepCount) {
		return -1;
	}
	return fSteps[iPattern][iController][iStep];
}

void CControllers::SetStep(int iPattern, int iController, int iStep, int iValue) {
	if (iPattern < 0 || iPattern >= kPatternCount || iController < 0 || iController >= kControllerCount || iStep < 0 || iStep >= kStepCount) {
		return;
	}
	int value = iValue < 0 ? -1 : Clamp(iValue, 0, MaxValue(iController));
	if (IsSwitch(iController) && value > 0) {
		value = 127;
	}
	if (fSteps[iPattern][iController][iStep] != value) {
		fSteps[iPattern][iController][iStep] = static_cast<short>(value);
		fChanged[iPattern] = true;
	}
}

void CControllers::Clear(int iPattern) {
	for (int controller = 0; controller < kControllerCount; ++controller) {
		for (int step = 0; step < kStepCount; ++step) {
			fSteps[iPattern][controller][step] = -1;
		}
	}
	fChanged[iPattern] = true;
}

bool CControllers::TakeChanged(int iPattern) {
	const bool changed = fChanged[iPattern];
	fChanged[iPattern] = false;
	return changed;
}

int CControllers::Encode(int iPattern, char oText[]) const {
	int length = 0;
	for (int controller = 0; controller < kControllerCount; ++controller) {
		const short* steps = fSteps[iPattern][controller];
		bool any = false;
		for (int step = 0; step < kStepCount && !any; ++step) {
			any = steps[step] >= 0;
		}
		if (!any) {
			continue;
		}
		if (length == 0) {
			oText[length++] = kFormatVersion;
		}
		oText[length++] = kDigits[controller];
		if (IsSwitch(controller)) {
			for (int character = 0; character < kSwitchCharacters; ++character) {
				int packed = 0;
				for (int i = 2; i >= 0; --i) {
					const int step = character * 3 + i;
					const int state = step >= kStepCount || steps[step] < 0 ? 0 : (steps[step] > 0 ? 2 : 1);
					packed = packed * 3 + state;
				}
				oText[length++] = kDigits[packed];
			}
			continue;
		}
		const int characters = CharactersPerStep(controller);
		const int nothing = (1 << (6 * characters)) - 1;
		for (int step = 0; step < kStepCount; ++step) {
			const int value = steps[step] < 0 ? nothing : steps[step];
			for (int i = characters - 1; i >= 0; --i) {
				oText[length++] = kDigits[(value >> (6 * i)) & 63];
			}
		}
	}
	oText[length] = 0;
	return length;
}

bool CControllers::Load(int iPattern, const char iText[], int iLength) {
	Clear(iPattern);
	if (iLength <= 0) {
		return true;
	}
	if (iText[0] != kFormatVersion) {
		return false;
	}
	int at = 1;
	while (at < iLength) {
		const int controller = DigitValue(iText[at++]);
		if (controller < 0 || controller >= kControllerCount) {
			Clear(iPattern);
			return false;
		}
		if (IsSwitch(controller)) {
			if (at + kSwitchCharacters > iLength) {
				Clear(iPattern);
				return false;
			}
			for (int character = 0; character < kSwitchCharacters; ++character) {
				int packed = DigitValue(iText[at++]);
				if (packed < 0 || packed >= 27) {
					Clear(iPattern);
					return false;
				}
				for (int i = 0; i < 3; ++i) {
					const int state = packed % 3;
					packed /= 3;
					const int step = character * 3 + i;
					if (step < kStepCount) {
						fSteps[iPattern][controller][step] = static_cast<short>(state == 0 ? -1 : (state == 2 ? 127 : 0));
					}
				}
			}
			continue;
		}
		const int characters = CharactersPerStep(controller);
		const int nothing = (1 << (6 * characters)) - 1;
		if (at + characters * kStepCount > iLength) {
			Clear(iPattern);
			return false;
		}
		for (int step = 0; step < kStepCount; ++step) {
			int value = 0;
			for (int i = 0; i < characters; ++i) {
				const int digit = DigitValue(iText[at++]);
				if (digit < 0) {
					Clear(iPattern);
					return false;
				}
				value = (value << 6) | digit;
			}
			fSteps[iPattern][controller][step] = static_cast<short>(value == nothing ? -1 : Clamp(value, 0, MaxValue(controller)));
		}
	}
	fChanged[iPattern] = true;
	return true;
}
