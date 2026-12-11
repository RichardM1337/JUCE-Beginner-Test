cmake -B build -S . -G Ninja
cmake --build build --parallel
./build/squawkBox_artefacts/Standalone/squawkBox
