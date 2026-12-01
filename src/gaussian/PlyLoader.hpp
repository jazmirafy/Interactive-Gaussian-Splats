#pragma once

#include "gaussian/Gaussian.hpp"

#include <filesystem>
#include <string>
#include <vector>

namespace gaussian
{
struct PlyLoadResult
{
    GaussianSet data;
    std::vector<std::string> warnings;
};

class PlyLoader
{
public:
    PlyLoadResult load(const std::filesystem::path& path) const;
};
}
