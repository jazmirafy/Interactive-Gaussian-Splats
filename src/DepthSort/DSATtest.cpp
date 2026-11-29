#include "DepthSortingAndTransparency.h"

#include <cassert>
#include <chrono>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

namespace {

    enum class RunMode {
        Case1,
        Case2,
        Case3,
        All
    };

    bool approxEqual(float a, float b, float eps = 2e-3f) {
        return std::fabs(a - b) <= eps;
    }

    void writePpm(const std::string& path, const std::vector<glm::vec3>& pixels, int width, int height) {
        std::ofstream out(path, std::ios::binary);
        out << "P6\n" << width << " " << height << "\n255\n";
        for (const auto& c : pixels) {
            const glm::vec3 clamped = glm::clamp(c, 0.0f, 1.0f);
            const unsigned char r = static_cast<unsigned char>(std::round(clamped.r * 255.0f));
            const unsigned char g = static_cast<unsigned char>(std::round(clamped.g * 255.0f));
            const unsigned char b = static_cast<unsigned char>(std::round(clamped.b * 255.0f));
            out.put(static_cast<char>(r));
            out.put(static_cast<char>(g));
            out.put(static_cast<char>(b));
        }
    }

    void runCase1MultiEllipsoids() {
        DSAT::CameraView cam;
        cam.view_width = 256;
        cam.view_height = 256;
        cam.vertical_fov_radians = glm::radians(60.0f);
        cam.near = 0.05f;
        cam.view = glm::lookAt(
            glm::vec3(0.0f, 0.0f, 0.0f),
            glm::vec3(0.0f, 0.0f, -1.0f),
            glm::vec3(0.0f, 1.0f, 0.0f)
        );

        std::vector<DSAT::Ellipsoid> splats;

        // 0: Behind camera (z = +2.0 in RH view space) -> should be culled
        splats.push_back({
            glm::vec3(0.0f, 0.0f, 2.0f),
            glm::vec3(1.0f),
            glm::quat(1.0f, 0.0f, 0.0f, 0.0f),
            glm::vec3(1.0f, 1.0f, 1.0f),
            0.9f
            });

        // 1: Far stretched cyan-blue ellipse on the left (z = -7.0)
        splats.push_back({
            glm::vec3(-1.3f, 0.2f, -7.0f),
            glm::vec3(1.3f, 0.35f, 0.5f),
            glm::angleAxis(glm::radians(25.0f), glm::normalize(glm::vec3(0.0f, 0.0f, 1.0f))),
            glm::vec3(0.1f, 0.7f, 1.0f),
            0.75f
            });

        // 2: Mid-far warm amber ellipse on the right (z = -6.0)
        splats.push_back({
            glm::vec3(1.2f, -0.25f, -6.0f),
            glm::vec3(0.45f, 1.2f, 0.5f),
            glm::angleAxis(glm::radians(-35.0f), glm::normalize(glm::vec3(0.0f, 0.0f, 1.0f))),
            glm::vec3(1.0f, 0.65f, 0.1f),
            0.8f
            });

        // 3: Mid-depth emerald green ellipsoid slightly above center (z = -5.0)
        splats.push_back({
            glm::vec3(0.0f, 0.45f, -5.0f),
            glm::vec3(0.9f, 0.5f, 0.5f),
            glm::angleAxis(glm::radians(15.0f), glm::normalize(glm::vec3(0.0f, 1.0f, 0.0f))),
            glm::vec3(0.15f, 0.9f, 0.4f),
            0.75f
            });

        // 4: Closer magenta-violet ellipsoid overlapping green and amber (z = -4.0)
        splats.push_back({
            glm::vec3(0.35f, 0.1f, -4.0f),
            glm::vec3(0.75f, 0.45f, 0.5f),
            glm::angleAxis(glm::radians(-20.0f), glm::normalize(glm::vec3(0.0f, 0.0f, 1.0f))),
            glm::vec3(0.85f, 0.2f, 0.9f),
            0.7f
            });

        // 5: Nearest coral-red ellipsoid in front (z = -3.2)
        splats.push_back({
            glm::vec3(-0.25f, -0.25f, -3.2f),
            glm::vec3(0.55f, 0.55f, 0.5f),
            glm::quat(1.0f, 0.0f, 0.0f, 0.0f),
            glm::vec3(1.0f, 0.25f, 0.2f),
            0.8f
            });

        std::vector<DSAT::ProjectedEllipsoid> proj;
        for (std::size_t i = 0; i < splats.size(); ++i) {
            DSAT::ProjectedEllipsoid p;
            if (DSAT::projectEllipsoid(splats[i], cam, p)) {
                proj.push_back(p);
            }
        }

        assert(proj.size() == 5);

        DSAT::sortProjectedEllipsoids(proj, DSAT::SortOrder::front_to_back);
        for (std::size_t i = 1; i < proj.size(); ++i) {
            assert(proj[i - 1].view_depth <= proj[i].view_depth);
        }

        const glm::vec3 bg(0.05f, 0.05f, 0.08f);
        const auto f2b = DSAT::compositeProjectedEllipsoids(proj, cam, DSAT::SortOrder::front_to_back, bg);

        DSAT::sortProjectedEllipsoids(proj, DSAT::SortOrder::back_to_front);
            const auto b2f = DSAT::compositeProjectedEllipsoids(proj, cam, DSAT::SortOrder::back_to_front, bg);

        assert(f2b.size() == b2f.size());
        for (std::size_t i = 0; i < f2b.size(); ++i) {
            assert(approxEqual(f2b[i].r, b2f[i].r, 2e-3f));
            assert(approxEqual(f2b[i].g, b2f[i].g, 2e-3f));
            assert(approxEqual(f2b[i].b, b2f[i].b, 2e-3f));
        }

        writePpm("multi_splats.ppm", f2b, cam.view_width, cam.view_height);
        std::cout << "[Case 1] Passed. Wrote multi_splats.ppm\n";
    }

    void runCase2ThousandsOfRandomSplats(std::size_t splatCount = 5000) {
        DSAT::CameraView cam;
        cam.view_width = 256;
        cam.view_height = 256;
        cam.vertical_fov_radians = glm::radians(60.0f);
        cam.near = 0.05f;
        cam.view = glm::lookAt(
            glm::vec3(0.0f, 0.0f, 0.0f),
            glm::vec3(0.0f, 0.0f, -1.0f),
            glm::vec3(0.0f, 1.0f, 0.0f)
        );

        // Fixed seed so test results and timing are repeatable
        std::mt19937 rng(20261128u);
        std::uniform_real_distribution<float> xyDist(-3.0f, 3.0f);
        std::uniform_real_distribution<float> zDist(-12.0f, -2.0f);
        std::uniform_real_distribution<float> radiusDist(0.06f, 0.45f);
        std::uniform_real_distribution<float> angleDist(-3.14159265f, 3.14159265f);
        std::uniform_real_distribution<float> axisDist(-1.0f, 1.0f);
        std::uniform_real_distribution<float> colorDist(0.15f, 1.0f);
        std::uniform_real_distribution<float> alphaDist(0.08f, 0.35f);

        std::vector<DSAT::Ellipsoid> splats;
        splats.reserve(splatCount);

        for (std::size_t i = 0; i < splatCount; ++i) {
            glm::vec3 axis(axisDist(rng), axisDist(rng), axisDist(rng));
            if (glm::length(axis) < 1e-4f) {
                axis = glm::vec3(0.0f, 1.0f, 0.0f);
            }
            else {
                axis = glm::normalize(axis);
            }

            DSAT::Ellipsoid s;
            s.position = glm::vec3(xyDist(rng), xyDist(rng), zDist(rng));
            s.radii = glm::vec3(radiusDist(rng), radiusDist(rng), radiusDist(rng));
            s.orientation = glm::angleAxis(angleDist(rng), axis);
            s.albedo = glm::vec3(colorDist(rng), colorDist(rng), colorDist(rng));
            s.alpha = alphaDist(rng);
            splats.push_back(s);
        }

        const auto tStart = std::chrono::steady_clock::now();

        std::vector<DSAT::ProjectedEllipsoid> proj;
        proj.reserve(splats.size());
        for (std::size_t i = 0; i < splats.size(); ++i) {
            DSAT::ProjectedEllipsoid p;
            if (DSAT::projectEllipsoid(splats[i], cam, p)) {
                proj.push_back(p);
            }
        }

        DSAT::sortProjectedEllipsoids(proj, DSAT::SortOrder::front_to_back);
        for (std::size_t i = 1; i < proj.size(); ++i) {
            assert(proj[i - 1].view_depth <= proj[i].view_depth);
        }

        const glm::vec3 bg(0.03f, 0.03f, 0.05f);
        const auto f2b = DSAT::compositeProjectedEllipsoids(proj, cam, DSAT::SortOrder::front_to_back, bg);

        const auto tEnd = std::chrono::steady_clock::now();
        const double elapsedMs = std::chrono::duration<double, std::milli>(tEnd - tStart).count();

        DSAT::sortProjectedEllipsoids(proj, DSAT::SortOrder::back_to_front);
        const auto b2f = DSAT::compositeProjectedEllipsoids(proj, cam, DSAT::SortOrder::back_to_front, bg);

        assert(f2b.size() == b2f.size());
        for (std::size_t i = 0; i < f2b.size(); ++i) {
            assert(approxEqual(f2b[i].r, b2f[i].r, 5e-3f));
            assert(approxEqual(f2b[i].g, b2f[i].g, 5e-3f));
            assert(approxEqual(f2b[i].b, b2f[i].b, 5e-3f));
        }

        writePpm("random_splats.ppm", f2b, cam.view_width, cam.view_height);
        std::cout << "[Case 2] Passed (" << splatCount << " generated, " << proj.size()
            << " visible in " << elapsedMs << " ms). Wrote random_splats.ppm\n";
    }

    void runCase3RenderSplatFrame() {
        DSAT::CameraView cam;
        cam.view_width = 256;
        cam.view_height = 256;
        cam.vertical_fov_radians = glm::radians(60.0f);
        cam.near = 0.05f;
        cam.view = glm::lookAt(
            glm::vec3(0.0f, 0.0f, 0.0f),
            glm::vec3(0.0f, 0.0f, -1.0f),
            glm::vec3(0.0f, 1.0f, 0.0f)
        );

        const glm::vec3 ambient(0.08f, 0.06f, 0.12f);
        const std::size_t expectedPixelCount =
            static_cast<std::size_t>(cam.view_width) * static_cast<std::size_t>(cam.view_height);

        // 1. All splats behind camera or closer than near plane should leave pure ambient color
        const std::vector<DSAT::Ellipsoid> onlyCulledSplats = {
            {
                glm::vec3(0.0f, 0.0f, 3.0f),
                glm::vec3(1.0f),
                glm::quat(1.0f, 0.0f, 0.0f, 0.0f),
                glm::vec3(1.0f, 0.0f, 0.0f),
                1.0f
            },
            {
                glm::vec3(0.0f, 0.0f, -0.02f),
                glm::vec3(0.5f),
                glm::quat(1.0f, 0.0f, 0.0f, 0.0f),
                glm::vec3(0.0f, 1.0f, 0.0f),
                1.0f
            }
        };

        const auto culledFrame = DSAT::renderSplatFrame(
            onlyCulledSplats, cam, DSAT::SortOrder::front_to_back, ambient
        );
        assert(culledFrame.size() == expectedPixelCount);
        for (const auto& px : culledFrame) {
            assert(approxEqual(px.r, ambient.r, 1e-5f));
            assert(approxEqual(px.g, ambient.g, 1e-5f));
            assert(approxEqual(px.b, ambient.b, 1e-5f));
        }

        // 2. Overlapping semi-transparent splats at varied depths (unsorted input)
        const std::vector<DSAT::Ellipsoid> sceneSplats = {
            // Behind camera (culled)
            {
                glm::vec3(0.0f, 0.0f, 1.5f),
                glm::vec3(1.0f),
                glm::quat(1.0f, 0.0f, 0.0f, 0.0f),
                glm::vec3(1.0f, 1.0f, 1.0f),
                0.9f
            },
            // Foreground cyan splat
            {
                glm::vec3(-0.35f, 0.25f, -3.5f),
                glm::vec3(0.8f, 0.45f, 0.4f),
                glm::angleAxis(glm::radians(20.0f), glm::normalize(glm::vec3(0.0f, 0.0f, 1.0f))),
                glm::vec3(0.1f, 0.85f, 0.95f),
                0.65f
            },
            // Background gold splat
            {
                glm::vec3(0.25f, -0.2f, -6.5f),
                glm::vec3(1.1f, 0.7f, 0.4f),
                glm::angleAxis(glm::radians(-15.0f), glm::normalize(glm::vec3(0.0f, 0.0f, 1.0f))),
                glm::vec3(1.0f, 0.75f, 0.15f),
                0.8f
            },
            // Middle magenta splat overlapping both
            {
                glm::vec3(0.0f, 0.0f, -4.8f),
                glm::vec3(0.75f, 0.75f, 0.4f),
                glm::quat(1.0f, 0.0f, 0.0f, 0.0f),
                glm::vec3(0.9f, 0.25f, 0.75f),
                0.6f
            }
        };

        const auto f2bFrame = DSAT::renderSplatFrame(
            sceneSplats, cam, DSAT::SortOrder::front_to_back, ambient
        );
        const auto b2fFrame = DSAT::renderSplatFrame(
            sceneSplats, cam, DSAT::SortOrder::back_to_front, ambient
        );

        assert(f2bFrame.size() == expectedPixelCount);
        assert(b2fFrame.size() == expectedPixelCount);

        for (std::size_t i = 0; i < expectedPixelCount; ++i) {
            assert(approxEqual(f2bFrame[i].r, b2fFrame[i].r, 2e-3f));
            assert(approxEqual(f2bFrame[i].g, b2fFrame[i].g, 2e-3f));
            assert(approxEqual(f2bFrame[i].b, b2fFrame[i].b, 2e-3f));
        }

        // Center pixel should be affected by splats rather than remaining pure ambient
        const std::size_t centerIdx =
            static_cast<std::size_t>(cam.view_height / 2) * static_cast<std::size_t>(cam.view_width) +
            static_cast<std::size_t>(cam.view_width / 2);
        const float centerDelta =
            std::fabs(f2bFrame[centerIdx].r - ambient.r) +
            std::fabs(f2bFrame[centerIdx].g - ambient.g) +
            std::fabs(f2bFrame[centerIdx].b - ambient.b);
        assert(centerDelta > 1e-2f);

        writePpm("render_splat_frame.ppm", f2bFrame, cam.view_width, cam.view_height);
        std::cout << "[Case 3] Passed. Wrote render_splat_frame.ppm\n";
    }

    bool parseArgs(int argc, char* argv[], RunMode& mode, std::size_t& randomCount) {
        mode = RunMode::All;
        randomCount = 5000;

        for (int i = 1; i < argc; ++i) {
            if (std::strcmp(argv[i], "--case") == 0 && i + 1 < argc) {
                const std::string val = argv[++i];
                if (val == "1") {
                    mode = RunMode::Case1;
                }
                else if (val == "2") {
                    mode = RunMode::Case2;
                }
                else if (val == "3") {
                    mode = RunMode::Case3;
                }
                else if (val == "all") {
                    mode = RunMode::All;
                }
                else {
                    return false;
                }
            }
            else if (std::strcmp(argv[i], "--count") == 0 && i + 1 < argc) {
                const long parsed = std::strtol(argv[++i], nullptr, 10);
                if (parsed <= 0) {
                    return false;
                }
                randomCount = static_cast<std::size_t>(parsed);
            }
            else {
                return false;
            }
        }
        return true;
    }

} // namespace

int main(int argc, char* argv[]) {
    RunMode mode = RunMode::All;
    std::size_t randomCount = 5000;
    if (!parseArgs(argc, argv, mode, randomCount)) {
        std::cerr << "Usage: " << argv[0] << " [--case 1|2|all] [--count N]\n";
        return 1;
    }

    if (mode == RunMode::Case1 || mode == RunMode::All) {
        runCase1MultiEllipsoids();
    }
    if (mode == RunMode::Case2 || mode == RunMode::All) {
        
        runCase2ThousandsOfRandomSplats(randomCount);
    }
    if (mode == RunMode::Case3 || mode == RunMode::All) {
        runCase3RenderSplatFrame();
    }
    return 0;
}