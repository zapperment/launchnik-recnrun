// Tests of when a record message without a stop before it starts a new take.
#include "../NextTake.h"

#include "Check.h"

namespace {

void Record(CNextTake& ioNext, int iInto, int iBatches) {
	for (int batch = 0; batch < iBatches; ++batch) {
		ioNext.Advance(iInto, false);
	}
}

void TestIntoTheSamePatternItStartsATake() {
	CNextTake next;
	CHECK(!next.Starts(-1));
	CHECK(!next.Starts(3));
	Record(next, 3, 1000);
	CHECK(next.Starts(3));
	// The take it starts is young: the message does not start another.
	next.Advance(3, true);
	CHECK(!next.Starts(3));
	Record(next, 3, 1000);
	CHECK(next.Starts(3));
}

void TestIntoAnotherPatternTheTakeHasBegunAlready() {
	CNextTake next;
	Record(next, 3, 1000);
	// The pattern changed in this very batch.
	CHECK(!next.Starts(5));
	// The message comes a few batches after the pattern.
	next.Advance(5, true);
	Record(next, 5, 4);
	CHECK(!next.Starts(5));
	Record(next, 5, 1000);
	CHECK(next.Starts(5));
}

void TestNothingStartsWhileNothingRecords() {
	CNextTake next;
	Record(next, -1, 1000);
	CHECK(!next.Starts(-1));
	CHECK(!next.Starts(2));
}

} // namespace

int main() {
	TestIntoTheSamePatternItStartsATake();
	TestIntoAnotherPatternTheTakeHasBegunAlready();
	TestNothingStartsWhileNothingRecords();
	return ReportChecks("NextTake");
}
