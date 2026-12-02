#include "gaussian/PlyLoader.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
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

float readBinaryScalar(std::istream& input, const std::string& type)
{
    auto read = [&input](auto tag) -> float
    {
        using T = decltype(tag);
        T value{};
        if (!input.read(reinterpret_cast<char*>(&value), sizeof(T)))
            throw std::runtime_error("truncated binary ply vertex data");
        return static_cast<float>(value);
    };
    if (type == "float" || type == "float32") return read(float{});
    if (type == "double" || type == "float64") return read(double{});
    if (type == "uchar" || type == "uint8") return read(std::uint8_t{});
    if (type == "char" || type == "int8") return read(std::int8_t{});
    if (type == "ushort" || type == "uint16") return read(std::uint16_t{});
    if (type == "short" || type == "int16") return read(std::int16_t{});
    if (type == "uint" || type == "uint32") return read(std::uint32_t{});
    if (type == "int" || type == "int32") return read(std::int32_t{});
    throw std::runtime_error("unsupported binary ply property type " + type);
}
}

namespace gaussian
{
PlyLoadResult PlyLoader::load(const std::filesystem::path& path) const
{
    // Open in binary mode even for ASCII PLY so Windows does not translate
    // arbitrary binary vertex bytes as text (notably 0x1A and CR/LF pairs).
    std::ifstream input(path, std::ios::binary);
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
    std::string version;
    std::size_t vertexCount = 0;
    bool vertexElement = false;
    bool headerEnded = false;
    std::vector<std::string> names;
    std::vector<std::string> types;
    std::unordered_map<std::string, std::size_t> indices;

    while (std::getline(input, line))
    {
        std::istringstream header(line);
        std::string keyword;
        header >> keyword;
        if (keyword == "format")
        {
            header >> format >> version;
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
            types.push_back(type);
        }
        else if (keyword == "end_header")
        {
            headerEnded = true;
            break;
        }
    }

    if (!headerEnded || version != "1.0" || (format != "ascii" && format != "binary_little_endian"))
    {
        throw std::runtime_error("only ascii or binary_little_endian 1.0 ply files are supported");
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
        for (std::size_t property = 0; property < values.size(); ++property)
        {
            float& value = values[property];
            const bool read = format == "ascii"
                ? static_cast<bool>(input >> value)
                : (value = readBinaryScalar(input, types[property]), true);
            if (!read || !std::isfinite(value))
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
