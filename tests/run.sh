#!/bin/sh
# Builds and runs the tests of what can be tested without Reason: recording
# and playing back controllers, and reading the live inputs. PolyCV.h needs
# the SDK's JukeboxTypes.h.
set -e
cd "$(dirname "$0")"
mkdir -p build
clang++ -std=c++17 -Wall -Wextra -I../../../API -o build/ControllersTest ControllersTest.cpp ../Controllers.cpp
clang++ -std=c++17 -Wall -Wextra -I../../../API -o build/LiveInputTest LiveInputTest.cpp ../LiveInput.cpp ../Controllers.cpp ../PolyCV.cpp
./build/ControllersTest
./build/LiveInputTest
