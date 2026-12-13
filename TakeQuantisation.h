#pragma once

#include "Quantisation.h"

// Vocabulary follows CONTEXT.md: quantisation, quantise message, take.
//
// The quantisation an empty pattern gets from the quantisation message before
// Launchnik's record message, held back until the take recorded into it ends,
// however it ends, so that the notes play as they were played while they are
// being recorded (launchnik-recnrun#33). A quantise message for that pattern
// while the take goes on replaces what it waits for. Knows nothing of the
// host, so that it can be tested on the command line.
class CTakeQuantisation {
public:
	// Recording into iPattern, which is empty, starts: once the take ends, it
	// is to get iQuantisation. Nothing changes while iPattern waits already.
	void Begin(int iPattern, const TQuantisation& iQuantisation);

	// A quantise message gives iPattern iQuantisation: if iPattern waits, it
	// is to get iQuantisation instead, and the message has done all it does,
	// so true. Otherwise false, and the message quantises iPattern at once.
	bool Replace(int iPattern, const TQuantisation& iQuantisation);

	// Recording now goes into iTakeInto, or -1 if it goes nowhere: if the
	// pattern that waits is another one, its take has ended. Returns that
	// pattern, with the quantisation it is to get in oQuantisation, and it
	// waits no more; otherwise -1.
	int End(int iTakeInto, TQuantisation& oQuantisation);

	// The pattern that waits, or -1.
	int Pattern() const { return fPattern; }

private:
	int fPattern = -1;
	TQuantisation fQuantisation;
};
