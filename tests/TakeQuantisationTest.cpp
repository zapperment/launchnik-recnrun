// Tests of the quantisation an empty pattern waits for until its take ends
// (CTakeQuantisation).

#include "../TakeQuantisation.h"
#include "Check.h"

namespace {

TQuantisation Grid(int iGrid) {
	TQuantisation quantisation;
	quantisation.fGrid = iGrid;
	return quantisation;
}

const TQuantisation kSixteenths = Grid(TQuantisation::kGrid16th);
const TQuantisation kQuarters = Grid(TQuantisation::kGridQuarter);

void TestNothingWaitsAtFirst() {
	CTakeQuantisation take;
	TQuantisation quantisation = kQuarters;
	CHECK(take.Pattern() == -1);
	CHECK(take.End(-1, quantisation) == -1);
	CHECK(quantisation == kQuarters);
}

void TestThePatternWaitsWhileItsTakeGoesOn() {
	CTakeQuantisation take;
	take.Begin(3, kSixteenths);
	CHECK(take.Pattern() == 3);
	TQuantisation quantisation;
	CHECK(take.End(3, quantisation) == -1);
	CHECK(take.Pattern() == 3);
}

void TestThePatternGetsItsQuantisationWhenRecordingStops() {
	CTakeQuantisation take;
	take.Begin(3, kSixteenths);
	TQuantisation quantisation;
	CHECK(take.End(-1, quantisation) == 3);
	CHECK(quantisation == kSixteenths);
	// Only once.
	CHECK(take.Pattern() == -1);
	CHECK(take.End(-1, quantisation) == -1);
}

void TestSelectingAnotherPatternEndsTheTake() {
	CTakeQuantisation take;
	take.Begin(3, kSixteenths);
	TQuantisation quantisation;
	CHECK(take.End(5, quantisation) == 3);
	CHECK(quantisation == kSixteenths);
}

void TestBeginningAgainKeepsWhatThePatternWaitsFor() {
	CTakeQuantisation take;
	take.Begin(3, kSixteenths);
	take.Begin(3, kQuarters);
	TQuantisation quantisation;
	CHECK(take.End(-1, quantisation) == 3);
	CHECK(quantisation == kSixteenths);
}

void TestAQuantiseMessageReplacesWhatThePatternWaitsFor() {
	CTakeQuantisation take;
	take.Begin(3, kSixteenths);
	CHECK(take.Replace(3, kQuarters));
	CHECK(take.Pattern() == 3);
	TQuantisation quantisation;
	CHECK(take.End(-1, quantisation) == 3);
	CHECK(quantisation == kQuarters);
}

void TestAQuantiseMessageForAnotherPatternQuantisesIt() {
	CTakeQuantisation take;
	CHECK(!take.Replace(3, kQuarters));
	take.Begin(3, kSixteenths);
	CHECK(!take.Replace(4, kQuarters));
	CHECK(!take.Replace(-1, kQuarters));
	TQuantisation quantisation;
	CHECK(take.End(-1, quantisation) == 3);
	CHECK(quantisation == kSixteenths);
	// Once the take has ended, a quantise message quantises at once.
	CHECK(!take.Replace(3, kQuarters));
}

void TestNoPatternWaitsForNothing() {
	CTakeQuantisation take;
	take.Begin(-1, kSixteenths);
	CHECK(take.Pattern() == -1);
}

} // namespace

int main() {
	TestNothingWaitsAtFirst();
	TestThePatternWaitsWhileItsTakeGoesOn();
	TestThePatternGetsItsQuantisationWhenRecordingStops();
	TestSelectingAnotherPatternEndsTheTake();
	TestBeginningAgainKeepsWhatThePatternWaitsFor();
	TestAQuantiseMessageReplacesWhatThePatternWaitsFor();
	TestAQuantiseMessageForAnotherPatternQuantisesIt();
	TestNoPatternWaitsForNothing();

	return ReportChecks("TakeQuantisation");
}
