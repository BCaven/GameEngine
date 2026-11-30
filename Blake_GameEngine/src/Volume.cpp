#include "Volume.h"

std::shared_ptr<Volume> Volume::fromFile(std::string filepath)
{
    Py_Initialize();
    PyObject* module = PyImport_ImportModule("paragram_loader");
    if (!module)
    {
        PyErr_Print();
    }
    else
    {
        // TODO: function, args, result
        // grab the function
        PyObject* function = PyObject_GetAttrString(module, "loadFromFile");
    }
    Py_Finalize();
    return nullptr;
}