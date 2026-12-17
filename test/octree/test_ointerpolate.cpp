#include "gtest/gtest.h"
#include "domain/octree/operator/ointerpolate.hpp"
#include "test_octree.h"

using namespace carpio;
using namespace carpio::octree_test;

namespace {

using Grid = UniformGrid2;

template<class G>
auto MakeField(std::shared_ptr<G> grid) {
    using Ghost = RegularGhost<G>;
    using Order = OOrderMorton_<G, Ghost, CenterTag>;
    auto ghost = std::make_shared<Ghost>(grid);
    auto order = std::make_shared<Order>(grid, ghost);
    return OFieldCenter_<2, double, G, Ghost, Order>(grid, ghost, order);
}

double Linear(double x, double y, double) {
    return 2 * x + 3 * y + 1;
}

BoundaryIndex Dirichlet() {
    BoundaryIndex bi;
    for (int i = 0; i < 4; ++i) {
        bi.insert(i, std::make_shared<BoundaryConditionFunXYZ>(BoundaryCondition::_BC1_, Linear));
    }
    return bi;
}

template<class G>
void CheckLinear(std::shared_ptr<G> grid) {
    auto field = MakeField(grid);
    field.assign(Linear);
    const auto bi = Dirichlet();
    for (auto axis : {_X_, _Y_}) {
        const auto result = InterpolateCenterToFace(field, bi, axis);
        for (auto node : field.order()) {
            for (const auto& face : grid->faces(node, axis)) {
                const auto p = face.center();
                const auto expected = Linear(p(_X_), p(_Y_), 0);
                EXPECT_NEAR(result(face), expected, 1e-12);
                EXPECT_NEAR(InterpolateAtFace(field, face, bi), expected, 1e-12);
            }
        }
    }
}

TEST(ointerpolate, nonuniform_same_level_and_boundary_extrapolation) {
    NonUniformGrid2::ArrCellSize lengths;
    lengths[_X_] = {1.0, 2.0, 0.5};
    lengths[_Y_] = {0.5, 1.5};
    auto grid = std::make_shared<NonUniformGrid2>(NonUniformGrid2::Point(0, 0), lengths);
    auto field = MakeField(grid);
    field.assign(Linear);
    for (auto axis : {_X_, _Y_}) {
        auto result = InterpolateCenterToFace(field, axis);
        for (const auto& face : result.order()) {
            const auto p = face.center();
            EXPECT_NEAR(result(face), Linear(p(_X_), p(_Y_), 0), 1e-12);
        }
    }
    grid->root_node(1, 0)->new_full_children();
    CheckLinear(grid);
}

TEST(ointerpolate, recursive_projection_across_two_coarser_levels) {
    auto grid = std::make_shared<Grid>(Grid::Point(0, 0), 1.0, 3, 3);
    auto root = grid->root_node(1, 1);
    root->new_full_children();
    root->child[0]->new_full_children();
    root->child[0]->child[3]->new_full_children();
    // The upper X+ subface of child[0]->child[2] needs a Y+ projection
    // into child[2], followed by an X- projection into root (0, 1).
    CheckLinear(grid);
    auto field = MakeField(grid);
    field.assign(0.0);
    field(grid->root_node(0, 1)) = 1.0;
    const auto c = root->child[0]->child[2];
    const auto p = root->child[0]->child[3]->child[2];
    // The root at y=1.5 retains 3/4 at y=1.75. The next projections
    // transfer (1/8)/(3/4) and (1/16)/(3/8), then the face takes 1/3.
    EXPECT_NEAR(InterpolateAtFace(field, OFace_<Grid>(c, p, _X_, _P_)),
                (3.0 / 4) * (1.0 / 6) * (1.0 / 6) * (1.0 / 3), 1e-12);
}

TEST(ointerpolate, tangential_boundary_uses_neumann_or_opposite_side_extrapolation) {
    auto grid = std::make_shared<Grid>(Grid::Point(0, 0), 1.0, 2, 2);
    auto c = grid->root_node(0, 0);
    auto right = grid->root_node(1, 0);
    right->new_full_children();
    auto field = MakeField(grid);
    field.assign(Linear);
    OFace_<Grid> face(c, right->child[0], _X_, _P_);
    const double expected = Linear(1, 0.25, 0);
    EXPECT_NEAR(InterpolateAtFace(field, face), expected, 1e-12);
    field(grid->root_node(0, 1)) = 100;
    BoundaryIndex bi;
    bi.insert(2, std::make_shared<BoundaryConditionValue>(BoundaryCondition::_BC2_, 3.0));
    EXPECT_NEAR(InterpolateAtFace(field, face, bi), expected, 1e-12);
}

TEST(ointerpolate, quadratic_error_scales_with_squared_cell_width) {
    auto error = [](double h) {
        auto grid = std::make_shared<Grid>(Grid::Point(0, 0), h, 2, 2);
        auto right = grid->root_node(1, 0);
        right->new_full_children();
        auto field = MakeField(grid);
        auto square = [](double x, double y, double) { return x * x + y * y; };
        field.assign(square);
        OFace_<Grid> face(grid->root_node(0, 0), right->child[2], _X_, _P_);
        return InterpolateAtFace(field, face) - square(h, 0.75 * h, 0);
    };
    EXPECT_GT(error(1.0), 0);
    EXPECT_NEAR(error(1.0), 4 * error(0.5), 1e-12);
}

TEST(ointerpolate, nearest_fine_pair_at_different_levels) {
    auto grid = std::make_shared<Grid>(Grid::Point(0, 0), 1.0, 2, 2);
    auto c = grid->root_node(0, 0);
    auto u = grid->root_node(0, 1);
    auto right = grid->root_node(1, 0);
    right->new_full_children();
    u->new_full_children();
    u->child[0]->new_full_children();
    CheckLinear(grid);
    auto field = MakeField(grid);
    field.assign(1000.0);
    field(c) = 0;
    field(right->child[2]) = 0;
    field(u->child[0]->child[1]) = 3;
    field(u->child[1]) = 9;
    // R lies one third of the way from (3/8, 9/8) to (3/4, 5/4).
    // R = (1/2, 7/6), v_R = 5, v_Q = 15/8, v_F = 5/8.
    OFace_<Grid> face(c, right->child[2], _X_, _P_);
    EXPECT_NEAR(InterpolateAtFace(field, face), 5.0 / 8, 1e-12);
}

TEST(ointerpolate, random_tree_both_orientations_and_constant_preservation) {
    auto grid = MakeRandomUniformOctree2(0, 0, 0.25, 4, 5);
    CheckLinear(grid);
    auto field = MakeField(grid);
    field.assign(7.0);
    for (const auto& face : grid->faces()) {
        EXPECT_NEAR(InterpolateAtFace(field, face), 7.0, 1e-12);
    }
}

TEST(ointerpolate, boundary_conditions_and_reusing_output) {
    auto grid = std::make_shared<Grid>(Grid::Point(0, 0), 1.0, 1, 1);
    auto field = MakeField(grid);
    field.assign(4.0);
    auto result = InterpolateCenterToFace(field, _X_);
    EXPECT_EQ(result[0], 4);
    EXPECT_EQ(result[1], 4);
    BoundaryIndex bi;
    bi.insert(0, std::make_shared<BoundaryConditionValue>(BoundaryCondition::_BC2_, 2.0));
    bi.insert(1, std::make_shared<BoundaryConditionValue>(BoundaryCondition::_BC1_, 9.0));
    InterpolateCenterToFace(field, result, bi);
    EXPECT_EQ(result[0], 3);
    EXPECT_EQ(result[1], 9);
    InterpolateCenterToFace(field, result);
    EXPECT_EQ(result[1], 4);
    auto other = MakeField(grid);
    EXPECT_THROW(InterpolateCenterToFace(other, result), std::invalid_argument);
    field.sporder()->rebuild();
    EXPECT_THROW(InterpolateCenterToFace(field, result), std::logic_error);
}

} // namespace
