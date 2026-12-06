#pragma once
#include "Shape.h"
//  #include <Python.h> // TODO: avoid this if possible, for now just reading pre-constructed graphs
#include <array>
#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <vector>

/**
Wrapper for volumes defined by Delaunay triangulation

TODO: maybe write the builder yourself in compute shaders
- for now, this class is built from files containing pre-existing graphs

 */
class Volume
{
    
public:

    glm::vec3 aabb_min;
    glm::vec3 aabb_max;
    // TODO: uploading these to gpu
    std::vector<glm::vec4> points;
    std::vector<std::uint32_t> offsets; // number of points + 1
    std::vector<std::uint32_t> adjacency;

    Volume() {}
    ~Volume() = default;

    static std::shared_ptr<Volume> fromFile(std::string filepath = "assets/example_voronoi.bvgf");

};