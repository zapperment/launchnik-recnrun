#include "EarlyNotes.h"

bool CEarlyNotes::Strike(int iNoteNumber, int iVelocity, double iTime, int iPattern, double iPosition) {
	if (fCount >= kMaxNotes) {
		return false;
	}
	TNote& note = fNotes[fCount++];
	note.fNoteNumber = iNoteNumber;
	note.fVelocity = iVelocity;
	note.fStruck = iTime;
	note.fHeld = true;
	note.fReleased = 0.0;
	note.fPattern = iPattern;
	note.fPosition = iPosition;
	return true;
}

bool CEarlyNotes::Release(int iNoteNumber, double iTime) {
	for (int i = fCount - 1; i >= 0; --i) {
		TNote& note = fNotes[i];
		if (note.fNoteNumber == iNoteNumber && note.fHeld) {
			note.fHeld = false;
			note.fReleased = iTime;
			return true;
		}
	}
	return false;
}

template <typename TPredicate>
int CEarlyNotes::Take(TPredicate iTaken, TNote oNotes[kMaxNotes]) {
	int taken = 0;
	int kept = 0;
	for (int i = 0; i < fCount; ++i) {
		if (iTaken(fNotes[i])) {
			oNotes[taken++] = fNotes[i];
		}
		else {
			fNotes[kept++] = fNotes[i];
		}
	}
	fCount = kept;
	return taken;
}

int CEarlyNotes::TakeNudged(double iStart, TNote oNotes[kMaxNotes]) {
	return Take([iStart](const TNote& iNote) {
		return iNote.fStruck <= iStart && iStart - iNote.fStruck <= kWindow;
	}, oNotes);
}

int CEarlyNotes::TakeExpired(double iNextStart, TNote oNotes[kMaxNotes]) {
	return Take([iNextStart](const TNote& iNote) {
		return iNextStart - iNote.fStruck > kWindow;
	}, oNotes);
}

int CEarlyNotes::TakeFrom(double iFrom, TNote oNotes[kMaxNotes]) {
	return Take([iFrom](const TNote& iNote) {
		return iNote.fStruck >= iFrom;
	}, oNotes);
}
