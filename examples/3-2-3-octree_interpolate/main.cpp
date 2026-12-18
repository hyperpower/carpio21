#include "dim2.h"
#include <filesystem>

int main() {
    std::filesystem::create_directories(FIG_PATH);
    std::filesystem::create_directories(DATA_PATH);
    octree_example::CaseQuadratic2D();
    octree_example::CaseNonlinear2D();
}
