This folder includes work on the following tasks:
world/screen space projection
depth sorting
transparency and alpha blending
handling overlapping gaussians
rendering correctness
compositing error handling

to run the compositing test cases on dummy gaussian data from the command line:
1. cd .../Interactive-Gaussian-Splats/src/DepthSort
2. g++ -std=c++17 -O2 DepthSortingAndTransparency.cpp DSATtest.cpp -I. -I External/glm -o test_compositing.exe
test_compositing.exe

AI Disclosure
1. the test script is largely ai generated to expedite rendering and error testing

script dependencies:
1. struct ProjectedEllipsoid must have all fields filled before running sorting/compositing
2. struct CameraView must have all fields filled before running projection/compositing
3. this code assumes a right handed view matrix with the camera looking down -z
4. glm should be in the external folder for local testing
