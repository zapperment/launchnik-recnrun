#include "SoundingNotes.h"

void CSoundingNotes::StartBatch() {
	fEventCount = 0;
}

void CSoundingNotes::Send(int iNoteNumber, int iVelocity, int iFrame) {
	if (fEventCount >= kMaxEvents) {
		return;
	}
	TEvent& event = fEvents[fEventCount++];
	event.fNoteNumber = static_cast<unsigned char>(iNoteNumber);
	event.fVelocity = static_cast<unsigned char>(iVelocity);
	event.fFrame = iFrame;
}

void CSoundingNotes::SetSustain(bool iOn) {
	fSustain = iOn;
	if (iOn) {
		return;
	}
	for (int noteNumber = 0; noteNumber < kNoteCount; ++noteNumber) {
		if (fSustained[noteNumber] != kNotSustained) {
			fSustained[noteNumber] = kNotSustained;
			Send(noteNumber, 0, 0);
		}
	}
}

void CSoundingNotes::KeyDown(int iNoteNumber, int iVelocity, int iFrame) {
	if (fPatternSounding[iNoteNumber] || fSustained[iNoteNumber] != kNotSustained) {
		Send(iNoteNumber, 0, iFrame);
		fPatternSounding[iNoteNumber] = false;
		fSustained[iNoteNumber] = kNotSustained;
	}
	Send(iNoteNumber, iVelocity, iFrame);
	fHeld[iNoteNumber] = true;
}

void CSoundingNotes::KeyUp(int iNoteNumber, int iFrame) {
	if (fSustain && (fHeld[iNoteNumber] || fSustained[iNoteNumber] != kNotSustained)) {
		fSustained[iNoteNumber] = kSustainedKey;
	}
	else {
		Send(iNoteNumber, 0, iFrame);
	}
	fHeld[iNoteNumber] = false;
}

void CSoundingNotes::StartPatternNote(int iNoteNumber, int iVelocity, int iFrame, double iEnd) {
	if (fHeld[iNoteNumber]) {
		return;
	}
	if (fPatternSounding[iNoteNumber] || fSustained[iNoteNumber] != kNotSustained) {
		Send(iNoteNumber, 0, iFrame);
		fSustained[iNoteNumber] = kNotSustained;
	}
	Send(iNoteNumber, iVelocity, iFrame);
	fPatternSounding[iNoteNumber] = true;
	fPatternNoteEnd[iNoteNumber] = iEnd;
}

void CSoundingNotes::EndPatternNotesUntil(double iBatchStart, double iBatchEnd, double iTicksPerFrame, int iLastFrame) {
	for (int noteNumber = 0; noteNumber < kNoteCount; ++noteNumber) {
		if (!fPatternSounding[noteNumber] || fPatternNoteEnd[noteNumber] >= iBatchEnd) {
			continue;
		}
		fPatternSounding[noteNumber] = false;
		if (fSustain) {
			fSustained[noteNumber] = kSustainedPatternNote;
			continue;
		}
		int frame = static_cast<int>((fPatternNoteEnd[noteNumber] - iBatchStart) / iTicksPerFrame);
		frame = frame < 0 ? 0 : (frame > iLastFrame ? iLastFrame : frame);
		Send(noteNumber, 0, frame);
	}
}

void CSoundingNotes::EndPatternNotes() {
	for (int noteNumber = 0; noteNumber < kNoteCount; ++noteNumber) {
		if (fPatternSounding[noteNumber] || fSustained[noteNumber] == kSustainedPatternNote) {
			fPatternSounding[noteNumber] = false;
			fSustained[noteNumber] = kNotSustained;
			Send(noteNumber, 0, 0);
		}
	}
}

void CSoundingNotes::Sort() {
	for (int i = 1; i < fEventCount; ++i) {
		const TEvent event = fEvents[i];
		int j = i - 1;
		while (j >= 0 && fEvents[j].fFrame > event.fFrame) {
			fEvents[j + 1] = fEvents[j];
			--j;
		}
		fEvents[j + 1] = event;
	}
}
