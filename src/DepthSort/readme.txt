This folder includes work on the following tasks:
depth sorting
transparency and alpha blending
handling overlapping gaussians
rendering correctness

to run the compositing test cases on dummy gaussian data from the command line:
1. cd .../Interactive-Gaussian-Splats/src/DepthSort
2. g++ -std=c++17 -O2 DepthSortingAndTransparency.cpp DSATtest.cpp -I. -I External/glm -o test_compositing.exe
test_compositing.exe

AI Disclosure
1. projectEllipsoid is a temporary test function and includes ai generated code
2. the test script is largely ai generated to expedite a visual proof of concept and computational check

project dependencies:
1. struct ProjectedEllipsoid must have all fields filled before running sorting/compositing
2. struct CameraView must have all fields filled before running compositing
3. this code assumes a right handed view matrix with the camera looking down -z
4. this code works in screen space with projected gaussians
5. glm should be in the external folder

Notes:
1. this code does not handle culling or camera transforms and should have its project ellipsoid class replaced
2. this code is not designed for real time optimization
3. it is assumed that projected ellipsoid and camera view have legal input data. see project ellipsoid for projected ellipsoid struct details


Building for main in root directory:
cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE="C:/Users/samue/vcpkg/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
.\build\Release\InteractiveGaussianSplats.exe