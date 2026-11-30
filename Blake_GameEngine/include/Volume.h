#include "Shape.h"
#include <Python.h>

/**
Wrapper for volumes defined by Delaunay triangulation

Needs to use the python c++ api to call paragram
TODO: maybe write it yourself in compute shaders


 */
class Volume: public Shape
{
public:
    Volume() : Shape(0, {}) {}
    ~Volume() = default;

    static std::shared_ptr<Volume> fromFile(std::string filepath);
};