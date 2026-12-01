#include "gaussian/PlyLoader.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <unordered_map>

namespace
{
constexpr float shConstant = 0.28209479177387814f;

float sigmoid(float value)
{
    const float exponential = std::exp(-value);
    return 1.0f / (1.0f + exponential);
}

float displayColor(float value)
{
    return std::clamp(0.5f + shConstant * value, 0.0f, 1.0f);
}
}

namespace gaussian
{
PlyLoadResult PlyLoader::load(const std::filesystem::path& path) const
{
    std::ifstream input(path);
    if (!input)
    {
        throw std::runtime_error("could not open ply file " + path.string());
    }
    std::string line;
    if (!std::getline(input, line) || line != "ply")
    {
        throw std::runtime_error("file is not a ply file");
    }

    std::string format;
    std::size_t vertexCount = 0;
    bool vertexElement = false;
    bool headerEnded = false;
    std::vector<std::string> names;
    std::unordered_map<std::string, std::size_t> indices;

    while (std::getline(input, line))
    {
        std::istringstream header(line);
        std::string keyword;
        header >> keyword;
        if (keyword == "format")
        {
            header >> format;
        }
        else if (keyword == "element")
        {
            std::string name;
            std::size_t count = 0;
            header >> name >> count;
            vertexElement = name == "vertex";
            if (vertexElement)
            {
                vertexCount = count;
            }
        }
        else if (keyword == "property" && vertexElement)
        {
            std::string type;
            std::string name;
            header >> type >> name;
            if (type == "list")
            {
                throw std::runtime_error("list properties are not supported");
            }
            indices.emplace(name, names.size());
            names.push_back(name);
        }
        else if (keyword == "end_header")
        {
            headerEnded = true;
            break;
        }
    }

    if (!headerEnded || format != "ascii 1.0")
    {
        throw std::runtime_error("only ascii 1.0 ply files are supported");
    }

    const char* required[] = {"x", "y", "z", "f_dc_0", "f_dc_1", "f_dc_2", "opacity", "scale_0", "scale_1", "scale_2", "rot_0", "rot_1", "rot_2", "rot_3"};
    for (const char* name : required)
    {
        if (!indices.contains(name))
        {
            throw std::runtime_error(std::string("missing required ply property ") + name);
        }
    }

    PlyLoadResult result;
    result.data.values.reserve(vertexCount);
    for (const std::string& name : names)
    {
        if (name.rfind("f_rest_", 0) == 0)
        {
            result.warnings.emplace_back("f_rest spherical harmonics are present and ignored");
            break;
        }
    }

    for (std::size_t vertex = 0; vertex < vertexCount; ++vertex)
    {
        std::vector<float> values(names.size());
        for (float& value : values)
        {
            if (!(input >> value) || !std::isfinite(value))
            {
                throw std::runtime_error("truncated or invalid ascii ply vertex data");
            }
        }
        auto value = [&values, &indices](const char* name) { return values.at(indices.at(name)); };
        Gaussian item;
        item.position = glm::vec3(value("x"), value("y"), value("z"));
        item.scale = glm::vec3(std::exp(value("scale_0")), std::exp(value("scale_1")), std::exp(value("scale_2")));
        item.rotation = glm::normalize(glm::quat(value("rot_0"), value("rot_1"), value("rot_2"), value("rot_3")));
        item.opacity = sigmoid(value("opacity"));
        item.color = glm::vec3(displayColor(value("f_dc_0")), displayColor(value("f_dc_1")), displayColor(value("f_dc_2")));
        result.data.values.push_back(item);
    }
    if (result.data.values.empty())
    {
        result.warnings.emplace_back("ply file contains no vertices");
    }
    return result;
}
}
