
cmake -G=Ninja -B build  -DCMAKE_BUILD_TYPE=Debug
ninja -C build Aloe.Tests

./build/Tests/tests.exe
