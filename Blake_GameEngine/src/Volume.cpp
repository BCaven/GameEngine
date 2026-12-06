#include "Volume.h"

#include <SDL3/SDL.h>

/*
Read from existing graph

TODO: I am undecided on throwing errors vs logging them and returning nullptr

The other loaders fail but do not halt the program

Format:

*/
std::shared_ptr<Volume> Volume::fromFile(std::string filepath)
{

    std::ifstream file(filepath, std::ios::binary);
    if (!file)
    {
        spdlog::error("Could not open the voronoi file!");
        return nullptr;
    }

    std::array<char, 8> magic{};
    std::uint32_t version = 0;
    std::uint64_t numPoints = 0;
    std::uint64_t numEdges = 0;

    if (!file.read(magic.data(), magic.size()) ||
        !file.read(reinterpret_cast<char*>(&version), sizeof(version)) ||
        !file.read(reinterpret_cast<char*>(&numPoints), sizeof(numPoints)) ||
        !file.read(reinterpret_cast<char*>(&numEdges), sizeof(numEdges)))
    {
        spdlog::error("Bad fileheader!");
        return nullptr;
        //throw std::runtime_error("Truncated Voronoi file header");
    }
    
    constexpr std::array<char, 8> expectedMagic{
        'V', 'O', 'R', 'O', '3', 'D', '\0', '\0'
    };
    if (magic != expectedMagic || version != 1)
    {
        spdlog::error("Unexpected header!");
        return nullptr;
        //throw std::runtime_error("Invalid or unsupported Voronoi file");
    }

    auto volume = std::make_shared<Volume>();

    std::vector<float> rawPoints;
    rawPoints.resize(static_cast<size_t>(numPoints * 3));
    volume->offsets.resize(static_cast<size_t>(numPoints + 1));
    volume->adjacency.resize(static_cast<size_t>(numEdges));

    auto readArray = [&file](auto& values)
    {
        const auto bytes = values.size() * sizeof(values[0]);
        if (bytes != 0 &&
            !file.read(reinterpret_cast<char*>(values.data()),
                       static_cast<std::streamsize>(bytes)))
            throw std::runtime_error("Truncated Voronoi file payload");
    };

    readArray(rawPoints);
    readArray(volume->offsets);
    readArray(volume->adjacency);

    if (volume->offsets.front() != 0 || volume->offsets.back() != numEdges)
    {
        throw std::runtime_error("Invalid CSR offsets");
    }

    volume->points.reserve(static_cast<size_t>(numPoints));
    glm::vec3 min(FLT_MAX);
    glm::vec3 max(-FLT_MAX);
    for (int i = 0; i < numPoints * 3; i+= 3)
    {
        auto point = glm::vec4(rawPoints[i], rawPoints[i + 1], rawPoints[i + 2], 0);
        for (int j = 0; j < 3; j++)
        {
            min[j] = point[j] < min[j] ? point[j] : min[j];
            max[j] = point[j] > max[j] ? point[j] : max[j];
        }

        volume->points.push_back(point);
    }

    volume->aabb_max = max;
    volume->aabb_min = min;


    return volume;
}