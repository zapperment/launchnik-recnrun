#include <cstring>

#include "Steps.h"

CSteps::TStep& CSteps::Slot(int iIndex) {
	return fSlots[(fFirst + iIndex) % (kMaxSteps + 1)];
}

const CSteps::TStep& CSteps::Newest() const {
	return fSlots[(fFirst + fCount - 1) % (kMaxSteps + 1)];
}

CSteps::TStep& CSteps::Push() {
	if (fCount == kMaxSteps) {
		fFirst = (fFirst + 1) % (kMaxSteps + 1);
		--fCount;
	}
	++fCount;
	return Slot(fCount - 1);
}

void CSteps::Store(TStep& oStep, int iPattern, const TState& iState) {
	int notes = iState.fNotesLength;
	if (notes < 0) notes = 0;
	if (notes > CPattern::kMaxTextLength) notes = CPattern::kMaxTextLength;
	int controllers = iState.fControllersLength;
	if (controllers < 0) controllers = 0;
	if (controllers > CControllers::kMaxTextLength) controllers = CControllers::kMaxTextLength;
	oStep.fPattern = iPattern;
	std::memcpy(oStep.fNotes, iState.fNotes, static_cast<size_t>(notes));
	oStep.fNotes[notes] = 0;
	oStep.fNotesLength = notes;
	std::memcpy(oStep.fControllers, iState.fControllers, static_cast<size_t>(controllers));
	oStep.fControllers[controllers] = 0;
	oStep.fControllersLength = controllers;
}

bool CSteps::Holds(const TStep& iStep, const TState& iState) {
	return iStep.fNotesLength == iState.fNotesLength && iStep.fControllersLength == iState.fControllersLength &&
		std::memcmp(iStep.fNotes, iState.fNotes, static_cast<size_t>(iState.fNotesLength)) == 0 &&
		std::memcmp(iStep.fControllers, iState.fControllers, static_cast<size_t>(iState.fControllersLength)) == 0;
}

void CSteps::Remember(int iPattern, const TState& iBefore) {
	EndTake();
	Store(Push(), iPattern, iBefore);
}

void CSteps::ForgetIfUnchanged(const TState& iAfter) {
	if (fCount > 0 && Holds(Newest(), iAfter)) {
		--fCount;
	}
}

void CSteps::BeginTake(int iPattern, const TState& iBefore) {
	EndTake();
	fTakePattern = iPattern;
	fTakeIsStep = false;
	// The slot after the newest step is free: there are kMaxSteps + 1.
	fTakeSlot = (fFirst + fCount) % (kMaxSteps + 1);
	Store(fSlots[fTakeSlot], iPattern, iBefore);
}

void CSteps::Changed(int iPattern, const TState& iNow) {
	if (iPattern != fTakePattern || fTakeIsStep || Holds(fSlots[fTakeSlot], iNow)) {
		return;
	}
	// The waiting slot becomes the newest step, dropping the oldest if
	// there are kMaxSteps already.
	if (fCount == kMaxSteps) {
		fFirst = (fFirst + 1) % (kMaxSteps + 1);
		--fCount;
	}
	++fCount;
	fTakeIsStep = true;
}

void CSteps::EndTake() {
	fTakePattern = -1;
	fTakeIsStep = false;
}

void CSteps::DropNewest() {
	EndTake();
	if (fCount > 0) {
		--fCount;
	}
}

void CSteps::Forget() {
	EndTake();
	fCount = 0;
}
