#include "gtest/gtest.h"
#include "domain/structure/structure.hpp"

namespace {
using namespace carpio;
using Grid = SGridUniform_<3>;
using Ghost = SGhostRegular_<3, Grid>;
using Order = SOrderXYZ_<3, Grid, Ghost, VertexTag>;
using Domain = StructureDomain_<3, Grid, Ghost, Order>;
using Field = Domain::FieldVertexExp;
using Index = Domain::Index;
using BC = BoundaryCondition;

class VertexIntersection : public ::testing::Test {
protected:
    const std::shared_ptr<Grid> grid = std::make_shared<Grid>(
        Point_<Vt, 3>(0, 0, 0), 4, 1.0, 2);
    const std::shared_ptr<Ghost> ghost = std::make_shared<Ghost>(grid);
    const std::shared_ptr<Order> order = std::make_shared<Order>(grid, ghost);
    const std::shared_ptr<Field> field =
        Domain::NewspFieldExpCoeOne(grid, ghost, order, VertexTag{});
    BoundaryIndex bi;

    auto resolve(Index target) {
        return _FindBoundaryVertexValueInExp(*field, Index(0, 2, 0), target, bi, 0.0,
            Field::GridTag{}, Field::GhostTag{}, Field::OrderTag{}, Field::DimTag{});
    }
};

TEST_F(VertexIntersection, evaluates_both_faces_at_the_edge) {
    bi.insert(0, std::make_shared<BoundaryConditionFunXYZ>(BC::_BC1_,
        [](Vt, Vt y, Vt z) { return y + z; }));
    bi.insert(3, std::make_shared<BoundaryConditionFunXYZ>(BC::_BC1_,
        [](Vt x, Vt, Vt z) { return x + 1 + z; }));
    const auto e = resolve(Index(-1, 3, 0));
    EXPECT_TRUE(e.empty());
    EXPECT_DOUBLE_EQ(e.value(), 1.25);
}

TEST_F(VertexIntersection, rejects_incompatible_values) {
    bi.insert(0, std::make_shared<BoundaryConditionValue>(BC::_BC1_, 0.0));
    bi.insert(3, std::make_shared<BoundaryConditionValue>(BC::_BC1_, 1.0));
    EXPECT_THROW(resolve(Index(-1, 3, 0)), std::invalid_argument);
}

TEST_F(VertexIntersection, maps_periodic_axes_before_dirichlet) {
    bi.insert(0, std::make_shared<BoundaryConditionValue>(BC::_BC3_));
    bi.insert(3, std::make_shared<BoundaryConditionValue>(BC::_BC3_));
    bi.insert(4, std::make_shared<BoundaryConditionFunXYZ>(BC::_BC1_,
        [](Vt x, Vt y, Vt z) { return x + 2*y + z; }));
    const auto e = resolve(Index(-1, 3, -1));
    EXPECT_TRUE(e.empty());
    EXPECT_DOUBLE_EQ(e.value(), 1.25);
}

TEST_F(VertexIntersection, dirichlet_determines_value_with_neumann) {
    bi.insert(0, std::make_shared<BoundaryConditionValue>(BC::_BC2_, 2.0));
    bi.insert(3, std::make_shared<BoundaryConditionValue>(BC::_BC1_, 0.0));
    const auto e = resolve(Index(-1, 3, 0));
    EXPECT_TRUE(e.empty());
    EXPECT_DOUBLE_EQ(e.value(), 0.0);
}

TEST_F(VertexIntersection, combines_neumann_offsets_after_periodic_mapping) {
    bi.insert(0, std::make_shared<BoundaryConditionValue>(BC::_BC2_, 2.0));
    bi.insert(3, std::make_shared<BoundaryConditionValue>(BC::_BC2_, 3.0));
    bi.insert(4, std::make_shared<BoundaryConditionValue>(BC::_BC3_));
    const auto e = resolve(Index(-1, 3, -1));
    ASSERT_EQ(e.size(), 1u);
    EXPECT_DOUBLE_EQ(e.at(Index(0, 2, 2)), 1.0);
    EXPECT_DOUBLE_EQ(e.value(), -1.25);
}
} // namespace
