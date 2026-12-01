#include "DepthSortingAndTransparency.h"

#include <algorithm>
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdlib>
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
        Case4,
        All
    };

    bool approxEqual(float a, float b, float eps = 2e-3f) {
        return std::fabs(a - b) <= eps;
    }

    float maxPixelDiff(const std::vector<glm::vec3>& a, const std::vector<glm::vec3>& b) {
        const std::size_t n = std::min(a.size(), b.size());
        float maxDiff = 0.0f;
        for (std::size_t i = 0; i < n; ++i) {
            maxDiff = std::max(maxDiff, std::fabs(a[i].r - b[i].r));
            maxDiff = std::max(maxDiff, std::fabs(a[i].g - b[i].g));
            maxDiff = std::max(maxDiff, std::fabs(a[i].b - b[i].b));
        }
        return maxDiff;
    }

    void assertOrderInvariant(
        const std::vector<glm::vec3>& f2b,
        const std::vector<glm::vec3>& b2f,
        int width,
        float eps,
        const char* label
    ) {
        assert(f2b.size() == b2f.size());
        for (std::size_t i = 0; i < f2b.size(); ++i) {
            const float dr = std::fabs(f2b[i].r - b2f[i].r);
            const float dg = std::fabs(f2b[i].g - b2f[i].g);
            const float db = std::fabs(f2b[i].b - b2f[i].b);
            if (dr > eps || dg > eps || db > eps) {
                const int px = width > 0 ? static_cast<int>(i) % width : static_cast<int>(i);
                const int py = width > 0 ? static_cast<int>(i) / width : 0;
                std::cerr << "[" << label << "] Order mismatch at idx=" << i
                    << " (" << px << ", " << py << ")"
                    << " f2b=(" << f2b[i].r << ", " << f2b[i].g << ", " << f2b[i].b << ")"
                    << " b2f=(" << b2f[i].r << ", " << b2f[i].g << ", " << b2f[i].b << ")"
                    << " diff=(" << dr << ", " << dg << ", " << db << ")"
                    << " maxDiff=" << maxPixelDiff(f2b, b2f) << "\n";
                assert(approxEqual(f2b[i].r, b2f[i].r, eps));
                assert(approxEqual(f2b[i].g, b2f[i].g, eps));
                assert(approxEqual(f2b[i].b, b2f[i].b, eps));
            }
        }
    }

    bool writePpm(const std::string& path, const std::vector<glm::vec3>& pixels, int width, int height) {
        if (width <= 0 || height <= 0 || pixels.size() != static_cast<std::size_t>(width) * static_cast<std::size_t>(height)) {
            return false;
        }
        std::ofstream out(path, std::ios::binary);
        if (!out.is_open()) {
            return false;
        }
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
        out.flush();
        return out.good();
    }

    std::vector<DSAT::Ellipsoid> makeDemoEllipsoids(float alpha = 0.9f) {
        std::vector<DSAT::Ellipsoid> result;
        result.reserve(8u * 12u);

        for (int z = 0; z < 8; ++z) {
            for (int x = 0; x < 12; ++x) {
                DSAT::Ellipsoid value;
                value.position = glm::vec3(
                    (static_cast<float>(x) - 5.5f) * 0.18f,
                    (static_cast<float>(z) - 3.5f) * 0.18f,
                    0.0f
                );
                value.radii = glm::vec3(
                    0.065f + 0.01f * static_cast<float>(z % 3),
                    0.035f,
                    0.02f
                );
                value.orientation = glm::angleAxis(
                    glm::radians(static_cast<float>(x * 7)),
                    glm::vec3(0.0f, 0.0f, 1.0f)
                );
                value.albedo = glm::vec3(
                    0.2f + 0.06f * static_cast<float>(x),
                    0.25f + 0.08f * static_cast<float>(z),
                    0.9f
                );
                value.alpha = alpha;
                result.push_back(value);
            }
        }

        return result;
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
        for (std::size_t i = 1; i < proj.size(); ++i) {
            assert(proj[i - 1].view_depth >= proj[i].view_depth);
        }
        const auto b2f = DSAT::compositeProjectedEllipsoids(proj, cam, DSAT::SortOrder::back_to_front, bg);

        assertOrderInvariant(f2b, b2f, cam.view_width, 2e-3f, "Case 1");

        assert(writePpm("multi_splats.ppm", f2b, cam.view_width, cam.view_height));
        std::cout << "[Case 1] Passed (max diff " << maxPixelDiff(f2b, b2f)
            << "). Wrote multi_splats.ppm\n";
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
        for (std::size_t i = 1; i < proj.size(); ++i) {
            assert(proj[i - 1].view_depth >= proj[i].view_depth);
        }
        const auto b2f = DSAT::compositeProjectedEllipsoids(proj, cam, DSAT::SortOrder::back_to_front, bg);

        assertOrderInvariant(f2b, b2f, cam.view_width, 5e-3f, "Case 2");

        assert(writePpm("random_splats.ppm", f2b, cam.view_width, cam.view_height));
        std::cout << "[Case 2] Passed (" << splatCount << " generated, " << proj.size()
            << " visible in " << elapsedMs << " ms, max diff " << maxPixelDiff(f2b, b2f)
            << "). Wrote random_splats.ppm\n";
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

        assertOrderInvariant(f2bFrame, b2fFrame, cam.view_width, 2e-3f, "Case 3");

        const std::size_t centerIdx =
            static_cast<std::size_t>(cam.view_height / 2) * static_cast<std::size_t>(cam.view_width) +
            static_cast<std::size_t>(cam.view_width / 2);
        const float centerDelta =
            std::fabs(f2bFrame[centerIdx].r - ambient.r) +
            std::fabs(f2bFrame[centerIdx].g - ambient.g) +
            std::fabs(f2bFrame[centerIdx].b - ambient.b);
        assert(centerDelta > 1e-2f);

        assert(writePpm("render_splat_frame.ppm", f2bFrame, cam.view_width, cam.view_height));
        std::cout << "[Case 3] Passed (max diff " << maxPixelDiff(f2bFrame, b2fFrame)
            << "). Wrote render_splat_frame.ppm\n";
    }

    void runCase4DemoGaussians() {
        DSAT::CameraView cam;
        cam.view_width = 256;
        cam.view_height = 256;
        cam.vertical_fov_radians = glm::radians(60.0f);
        cam.near = 0.05f;
        cam.view = glm::lookAt(
            glm::vec3(0.0f, 0.0f, 3.0f),
            glm::vec3(0.0f, 0.0f, -1.0f),
            glm::vec3(0.0f, 1.0f, 0.0f)
        );

        const std::vector<DSAT::Ellipsoid> splats = makeDemoEllipsoids(0.9f);
        assert(splats.size() == 96);

        std::vector<DSAT::ProjectedEllipsoid> proj;
        proj.reserve(splats.size());
        for (const auto& s : splats) {
            DSAT::ProjectedEllipsoid p;
            if (DSAT::projectEllipsoid(s, cam, p)) {
                proj.push_back(p);
            }
        }

        assert(proj.size() == 96);

        DSAT::sortProjectedEllipsoids(proj, DSAT::SortOrder::front_to_back);
        for (std::size_t i = 1; i < proj.size(); ++i) {
            assert(proj[i - 1].view_depth <= proj[i].view_depth);
        }

        const glm::vec3 bg(0.04f, 0.04f, 0.07f);
        const auto f2b = DSAT::compositeProjectedEllipsoids(proj, cam, DSAT::SortOrder::front_to_back, bg);

        DSAT::sortProjectedEllipsoids(proj, DSAT::SortOrder::back_to_front);
        for (std::size_t i = 1; i < proj.size(); ++i) {
            assert(proj[i - 1].view_depth >= proj[i].view_depth);
        }
        const auto b2f = DSAT::compositeProjectedEllipsoids(proj, cam, DSAT::SortOrder::back_to_front, bg);

        // High-opacity (0.9f) accumulation can drift up to ~1.6e-2f from float rounding
        assertOrderInvariant(f2b, b2f, cam.view_width, 2e-2f, "Case 4 (alpha=0.9)");

        // Lower-opacity (0.5f) check across the 96-splat grid can still have ~5e-3f float drift
        const auto lowAlphaSplats = makeDemoEllipsoids(0.5f);
        std::vector<DSAT::ProjectedEllipsoid> lowProj;
        lowProj.reserve(lowAlphaSplats.size());
        for (const auto& s : lowAlphaSplats) {
            DSAT::ProjectedEllipsoid p;
            if (DSAT::projectEllipsoid(s, cam, p)) {
                lowProj.push_back(p);
            }
        }
        DSAT::sortProjectedEllipsoids(lowProj, DSAT::SortOrder::front_to_back);
        const auto lowF2b = DSAT::compositeProjectedEllipsoids(lowProj, cam, DSAT::SortOrder::front_to_back, bg);
        DSAT::sortProjectedEllipsoids(lowProj, DSAT::SortOrder::back_to_front);
        const auto lowB2f = DSAT::compositeProjectedEllipsoids(lowProj, cam, DSAT::SortOrder::back_to_front, bg);
        assertOrderInvariant(lowF2b, lowB2f, cam.view_width, 1e-2f, "Case 4 (alpha=0.5)");

        const auto frame = DSAT::renderSplatFrame(splats, cam, DSAT::SortOrder::front_to_back, bg);
        assert(frame.size() == f2b.size());
        for (std::size_t i = 0; i < frame.size(); ++i) {
            assert(approxEqual(frame[i].r, f2b[i].r, 1e-5f));
            assert(approxEqual(frame[i].g, f2b[i].g, 1e-5f));
            assert(approxEqual(frame[i].b, f2b[i].b, 1e-5f));
        }

        assert(writePpm("demo_gaussians.ppm", frame, cam.view_width, cam.view_height));
        std::cout << "[Case 4] Passed (" << proj.size() << " visible, max f2b/b2f diff "
            << maxPixelDiff(f2b, b2f) << ", low-alpha diff " << maxPixelDiff(lowF2b, lowB2f)
            << ", max render diff " << maxPixelDiff(frame, f2b)
            << "). Wrote demo_gaussians.ppm\n";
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
                else if (val == "4") {
                    mode = RunMode::Case4;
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
        std::cerr << "Usage: " << argv[0] << " [--case 1|2|3|4|all] [--count N]\n";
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
    if (mode == RunMode::Case4 || mode == RunMode::All) {
        runCase4DemoGaussians();
    }
    return 0;
}