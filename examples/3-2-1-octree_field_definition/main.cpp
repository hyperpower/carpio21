#include "dim1.h"
#include "dim2.h"
#include "dim3.h"

#include <filesystem>

int main() {
    std::filesystem::create_directories(FIG_PATH);
    octree_example::Plot1D();
    octree_example::Plot2D();
    octree_example::Plot3D();
}
