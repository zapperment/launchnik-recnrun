#include "TakeQuantisation.h"

void CTakeQuantisation::Begin(int iPattern, const TQuantisation& iQuantisation) {
	if (iPattern < 0 || iPattern == fPattern) {
		return;
	}
	fPattern = iPattern;
	fQuantisation = iQuantisation;
}

bool CTakeQuantisation::Replace(int iPattern, const TQuantisation& iQuantisation) {
	if (iPattern < 0 || iPattern != fPattern) {
		return false;
	}
	fQuantisation = iQuantisation;
	return true;
}

int CTakeQuantisation::End(int iTakeInto, TQuantisation& oQuantisation) {
	if (fPattern < 0 || fPattern == iTakeInto) {
		return -1;
	}
	const int pattern = fPattern;
	oQuantisation = fQuantisation;
	fPattern = -1;
	fQuantisation = TQuantisation();
	return pattern;
}
