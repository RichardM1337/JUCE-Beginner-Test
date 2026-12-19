cmake -B build -G Ninja
cmake --build build --parallel # parallel flag for linux devices
./build/squawkBox_artefacts/Standalone/squawkBox
# In Visual Studio, you may have to configure it so that CMake uses Ninja