#!/bin/sh
# Builds and runs the tests of what can be tested without Reason: recording
# and playing back controllers, reading the live inputs, which notes sound,
# and which pattern is selected. PolyCV.h needs the SDK's JukeboxTypes.h.
set -e
cd "$(dirname "$0")"
mkdir -p build
clang++ -std=c++17 -Wall -Wextra -I../../../API -o build/ControllersTest ControllersTest.cpp ../Controllers.cpp
clang++ -std=c++17 -Wall -Wextra -I../../../API -o build/LiveInputTest LiveInputTest.cpp ../LiveInput.cpp ../Controllers.cpp ../PolyCV.cpp
clang++ -std=c++17 -Wall -Wextra -o build/SoundingNotesTest SoundingNotesTest.cpp ../SoundingNotes.cpp
clang++ -std=c++17 -Wall -Wextra -o build/PatternSelectionTest PatternSelectionTest.cpp ../PatternSelection.cpp
./build/ControllersTest
./build/LiveInputTest
./build/SoundingNotesTest
./build/PatternSelectionTest
