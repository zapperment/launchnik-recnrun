#pragma once

// Vocabulary follows GLOSSARY.md: take, record message.
//
// Launchnik sends its record message again, without a stop before it, when one
// take follows another at once: into the same pattern or into another. Into
// the same pattern, the message itself starts the new take. Into another, the
// pattern input has started it already, a few batches before the message
// arrives (the quantisation message and the length message go first), and the
// message must not start one more. Knows nothing of the host, so that it can
// be tested on the command line.
class CNextTake {
public:
	// A take younger than this is the one the message is about.
	static const int kSettlingBatches = 16;

	// Call at the end of every batch, with the pattern recording goes into, or
	// -1, and whether a take began in this batch.
	void Advance(int iInto, bool iTakeBegan) {
		if (iInto != fInto || iTakeBegan) {
			fInto = iInto;
			fBatches = 0;
		}
		else if (fBatches < kSettlingBatches) {
			++fBatches;
		}
	}
	// Whether a record message that follows another without a stop starts a new
	// take, while recording goes into iInto, or -1.
	bool Starts(int iInto) const {
		return iInto >= 0 && iInto == fInto && fBatches >= kSettlingBatches;
	}

private:
	int fInto = -1;
	int fBatches = 0;
};
