#!/bin/sh
# Builds and runs the tests of what can be tested without Reason: recording
# and playing back controllers, reading the live inputs, which notes sound,
# which pattern is selected, which early notes are nudged, which steps UNDO takes back, quantisation and when a take gets it, when one take follows another, what the display shows, and where it draws the playhead. PolyCV.h needs the SDK's JukeboxTypes.h.
set -e
cd "$(dirname "$0")"
mkdir -p build
clang++ -std=c++17 -Wall -Wextra -I../../../API -o build/ControllersTest ControllersTest.cpp ../Controllers.cpp ../Quantisation.cpp
clang++ -std=c++17 -Wall -Wextra -I../../../API -o build/LiveInputTest LiveInputTest.cpp ../LiveInput.cpp ../Controllers.cpp ../Quantisation.cpp ../PolyCV.cpp
clang++ -std=c++17 -Wall -Wextra -o build/SoundingNotesTest SoundingNotesTest.cpp ../SoundingNotes.cpp
clang++ -std=c++17 -Wall -Wextra -o build/PatternSelectionTest PatternSelectionTest.cpp ../PatternSelection.cpp
clang++ -std=c++17 -Wall -Wextra -o build/EarlyNotesTest EarlyNotesTest.cpp ../EarlyNotes.cpp
clang++ -std=c++17 -Wall -Wextra -I../../../API -o build/PatternTest PatternTest.cpp ../Pattern.cpp ../Quantisation.cpp
clang++ -std=c++17 -Wall -Wextra -I../../../API -o build/DisplayTest DisplayTest.cpp ../Display.cpp ../Pattern.cpp ../Controllers.cpp ../Quantisation.cpp
clang++ -std=c++17 -Wall -Wextra -I../../../API -o build/StepsTest StepsTest.cpp ../Steps.cpp
clang++ -std=c++17 -Wall -Wextra -o build/PlayheadTest PlayheadTest.cpp ../Playhead.cpp
clang++ -std=c++17 -Wall -Wextra -I../../../API -o build/TakeQuantisationTest TakeQuantisationTest.cpp ../TakeQuantisation.cpp ../Quantisation.cpp
clang++ -std=c++17 -Wall -Wextra -o build/NextTakeTest NextTakeTest.cpp
./build/ControllersTest
./build/LiveInputTest
./build/SoundingNotesTest
./build/PatternSelectionTest
./build/EarlyNotesTest
./build/PatternTest
./build/DisplayTest
./build/PlayheadTest
./build/StepsTest
./build/TakeQuantisationTest
./build/NextTakeTest
