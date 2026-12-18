#include "gtest/gtest.h"
#include "test_octree.h"
#include "algebra/algebra_define.hpp"
#include "domain/octree/field/ofield_center.hpp"
#include "domain/octree/io/ognuplot_actor_field.hpp"
#include "domain/octree/order/oorder_morton_center.hpp"
#include "domain/octree/operator/ocommon.hpp"

#include <sstream>

using namespace carpio;
using namespace carpio::octree_test;

namespace {

template<class A, class B>
concept CanAddAssign = requires(A a, B b) { a += b; };

template<class A>
concept CanInvert = requires(A a) { a.new_inverse(); };

class OFieldCenterTest : public ::testing::Test {
protected:
    using Grid = UniformGrid2;
    using Ghost = RegularGhost<Grid>;
    using Order = OOrderMorton_<Grid, Ghost, CenterTag>;
    using Field = OFieldCenter_<2, double, Grid, Ghost, Order>;
    using Exp = LinearPolynomial_<Vt, Field::cpNode>;
    using ExpField = OFieldCenter_<2, Exp, Grid, Ghost, Order>;

    static_assert(Addable<Field, ExpField>);
    static_assert(Subtractable<ExpField, Field>);
    static_assert(Multipliable<Field, ExpField>);
    static_assert(Divisible<ExpField, Field>);
    static_assert(!Multipliable<ExpField, ExpField>);
    static_assert(!Divisible<ExpField, ExpField>);
    static_assert(!Divisible<Field, ExpField>);
    static_assert(!Divisible<double, ExpField>);
    static_assert(!CanInvert<ExpField>);
    static_assert(!CanAddAssign<Field, ExpField>);

    std::shared_ptr<Grid> grid = std::make_shared<Grid>(Grid::Point(0, 0), 2.0, 2, 1);
    std::shared_ptr<Ghost> ghost = std::make_shared<Ghost>(grid);
    std::shared_ptr<Order> order;

    void SetUp() override {
        grid->root_node(0, 0)->new_full_children();
        order = std::make_shared<Order>(grid, ghost);
    }
};

TEST_F(OFieldCenterTest, contour_uses_ordered_leaf_bounds_and_values) {
    Field field(grid, ghost, order);
    field.assign([](double x, double y, double) { return x - 2.0 * y; });
    auto actor = ToGnuplotActorContour(field);
    ASSERT_EQ(actor.data().size(), 5u);
    St i = 0;
    for (const auto& row : actor.data()) {
        std::istringstream input(row);
        double x, y, xmin, xmax, ymin, ymax, value;
        ASSERT_TRUE(input >> x >> y >> xmin >> xmax >> ymin >> ymax >> value);
        const auto& cell = (*order)[i++]->cell;
        EXPECT_EQ(x, cell.center(_X_));
        EXPECT_EQ(y, cell.center(_Y_));
        EXPECT_EQ(xmin, cell.origin().x());
        EXPECT_EQ(xmax, cell.get_maxium().x());
        EXPECT_EQ(ymin, cell.origin().y());
        EXPECT_EQ(ymax, cell.get_maxium().y());
        EXPECT_EQ(value, x - 2.0 * y);
    }
    order->rebuild();
    EXPECT_THROW(ToGnuplotActorContour(field), std::logic_error);
}

TEST_F(OFieldCenterTest, common_operator_visits_ordered_leaves_and_checks_revision) {
    struct Operator : OOperatorCommon_<Field> {
        using OOperatorCommon_<Field>::_spbi;
    };
    Operator op;
    BoundaryIndex bi;
    op.set(bi);
    ASSERT_NE(op._spbi, nullptr);
    EXPECT_NE(op._spbi.get(), &bi);
    Field field(grid, ghost, order);
    St count = 0;
    op.Loop(field, [&](Field& f, Field::cpNode node) {
        EXPECT_EQ(node, (*order)[count]);
        EXPECT_TRUE(node->is_leaf());
        EXPECT_FALSE(ghost->is_ghost(node));
        f(node) = static_cast<double>(++count);
    });
    EXPECT_EQ(count, 5u);
    double sum = 0;
    ForEach(std::as_const(field), [&](const Field& f, Field::cpNode node) {
        sum += f(node);
    });
    EXPECT_EQ(sum, 15.0);
    order->rebuild();
    EXPECT_THROW(ForEach(field, [](Field&, Field::cpNode) {}), std::logic_error);
    EXPECT_THROW(IntVolume(field), std::logic_error);
}

TEST_F(OFieldCenterTest, volume_integral_weights_numeric_and_linear_fields_per_leaf) {
    Field field(grid, ghost, order);
    field.assign(3.0);
    const auto weighted = IntVolume(field);
    const auto phi = ExpField(grid, ghost, order).new_compatible_coe_one() + 2.0;
    const auto rows = IntVolume(phi);
    EXPECT_EQ(&weighted.order(), order.get());
    EXPECT_EQ(&rows.order(), order.get());
    double total = 0;
    for (auto node : *order) {
        const double volume = node->is_root() ? 4.0 : 1.0;
        EXPECT_EQ(weighted(node), 3.0 * volume);
        EXPECT_EQ(rows(node).at(node), volume);
        EXPECT_EQ(rows(node).value(), 2.0 * volume);
        EXPECT_EQ(field(node), 3.0);
        EXPECT_EQ(phi(node).at(node), 1.0);
        total += weighted(node);
    }
    EXPECT_EQ(total, 24.0);
}

TEST_F(OFieldCenterTest, initializes_unknowns_and_assigns_by_leaf) {
    Field field(grid, ghost, order);
    ExpField exp(grid, ghost, order);
    const auto ones = field.new_compatible_coe_one();
    const auto phi = exp.new_compatible_coe_one();
    field.assign([](Field::cpNode node) { return node->cell.volume(); });
    exp.assign([](Field::cpNode node) { return Exp(node) + 3.0; });
    const auto inverse = field.new_inverse();
    const auto negative = -field;
    for (auto node : *order) {
        EXPECT_EQ(ones(node), 1.0);
        ASSERT_EQ(phi(node).size(), 1u);
        EXPECT_EQ(phi(node).at(node), 1.0);
        EXPECT_EQ(phi(node).value(), 0.0);
        EXPECT_EQ(exp(node).value(), 3.0);
        EXPECT_EQ(exp(node).at(node), 1.0);
        EXPECT_EQ(inverse(node), 1.0 / node->cell.volume());
        EXPECT_EQ(negative(node), -node->cell.volume());
    }
}

TEST_F(OFieldCenterTest, mixed_arithmetic_preserves_coefficients_and_constants) {
    Field f(grid, ghost, order);
    f.assign(Field::Arr{1, 2, 4, 8, 16});
    ExpField e(grid, ghost, order);
    auto phi = e.new_compatible_coe_one();
    e = 2 * phi + 3.0;
    static_assert(std::same_as<decltype(f + e), ExpField>);
    static_assert(std::same_as<decltype(e / f), ExpField>);
    auto check = [&](const ExpField& result, double coefficient, double constant,
                     double scale = 0.0) {
        EXPECT_EQ(&result.order(), order.get());
        for (auto node : *order) {
            EXPECT_EQ(result(node).at(node), coefficient);
            EXPECT_EQ(result(node).value(), constant + scale * f(node));
        }
    };
    check(e + f, 2, 3, 1);
    check(f + e, 2, 3, 1);
    check(e - f, 2, 3, -1);
    check(f - e, -2, -3, 1);
    check(-e, -2, -3);
    check(5.0 - e, -2, 2);
    check(e + phi, 3, 3);
    check(e - phi, 1, 3);
    check(e * 3, 6, 9);
    check(e / 2, 1, 1.5);
    const auto left = f * e;
    const auto right = e * f;
    const auto quotient = e / f;
    const auto residual = f * (phi - 3.0) / 2.0;
    for (auto node : *order) {
        EXPECT_EQ(left(node).at(node), 2 * f(node));
        EXPECT_EQ(left(node).value(), 3 * f(node));
        EXPECT_EQ(right(node).at(node), 2 * f(node));
        EXPECT_EQ(right(node).value(), 3 * f(node));
        EXPECT_EQ(quotient(node).at(node), 2 / f(node));
        EXPECT_EQ(quotient(node).value(), 3 / f(node));
        EXPECT_EQ(residual(node).at(node), f(node) / 2);
        EXPECT_EQ(residual(node).value(), -1.5 * f(node));
    }
}

TEST_F(OFieldCenterTest, combines_unknowns_from_distinct_leaves) {
    Field weight(grid, ghost, order);
    weight.assign([](Field::cpNode node) { return node->cell.volume(); });
    ExpField neighbor(grid, ghost, order);
    const auto phi = neighbor.new_compatible_coe_one();
    neighbor.assign([&](Field::cpNode node) {
        return Exp((*order)[(order->get_order(node) + 1) % order->size()]);
    });
    const auto residual = weight * (phi - neighbor) + 2.0;
    const auto rows = residual.to_array();
    for (St i = 0; i < rows.size(); ++i) {
        ASSERT_EQ(rows[i].size(), 2u);
        EXPECT_EQ(rows[i].at((*order)[i]), weight[i]);
        EXPECT_EQ(rows[i].at((*order)[(i + 1) % rows.size()]), -weight[i]);
        EXPECT_EQ(rows[i].value(), 2.0);
    }
}

TEST_F(OFieldCenterTest, compound_operations_update_in_place) {
    Field f(grid, ghost, order);
    f.assign(2.0);
    auto volume = f.new_volume();
    ((f += volume) -= 1) *= 2;
    f /= volume;
    ExpField e(grid, ghost, order);
    auto phi = e.new_compatible_coe_one();
    e += phi;
    e += f;
    e -= 1;
    e *= volume;
    e /= 2;
    e *= 4;
    e /= volume;
    e -= f;
    e += 3;
    e -= phi;
    for (auto node : *order) {
        EXPECT_EQ(f(node), 2 + 2 / volume(node));
        EXPECT_EQ(e(node).at(node), 1.0);
        EXPECT_EQ(e(node).value(), f(node) + 1);
    }
    e -= e;
    EXPECT_TRUE(e[0].empty());
    EXPECT_EQ(e[0].value(), 0.0);
}

TEST_F(OFieldCenterTest, mixed_operations_check_both_orders_and_revisions) {
    Field f(grid, ghost, order);
    ExpField e(grid, ghost, order);
    auto other = std::make_shared<Grid>(Grid::Point(0, 0), 2.0, 5, 1);
    auto mask = std::make_shared<Ghost>(other);
    Field foreign(other, mask, std::make_shared<Order>(other, mask));
    EXPECT_THROW(e += foreign, std::invalid_argument);
    EXPECT_THROW(foreign * e, std::invalid_argument);
    order->rebuild();
    f.reset();
    EXPECT_THROW(f + e, std::logic_error);
    EXPECT_THROW(e *= f, std::logic_error);
    EXPECT_THROW(e.new_compatible_coe_one(), std::logic_error);
}

TEST_F(OFieldCenterTest, node_and_contiguous_index_access_share_storage) {
    Field field(grid, ghost, order);
    const Field& view = field;
    ASSERT_EQ(field.size(), 5u);
    field.assign(3.0);
    for (St i = 0; i < field.size(); ++i) {
        auto node = (*order)[i];
        EXPECT_EQ(view(node), 3.0);
        field[i] = double(i);
        EXPECT_EQ(view(node), double(i));
        field(node) += 1.0;
        EXPECT_EQ(view[i], double(i + 1));
    }
    EXPECT_THROW(field[field.size()], std::out_of_range);
    EXPECT_THROW(view[view.size()], std::out_of_range);
    EXPECT_THROW(field(grid->root_node(0, 0)), std::invalid_argument);
    EXPECT_THROW(view(grid->root_node(-1, 0)), std::invalid_argument);
}

TEST_F(OFieldCenterTest, samples_leaf_centers_and_time) {
    Field field(grid, ghost, order);
    field.assign([](double x, double y, double z) { return x + 10*y + 100*z; });
    EXPECT_EQ(field[0], 5.5);
    EXPECT_EQ(field[3], 16.5);
    EXPECT_EQ(field[4], 13.0);
    field.assign([](double x, double y, double z, double t) {
        return (x + y + z) * t;
    }, 2.5);
    EXPECT_EQ(field[0], 2.5);
    EXPECT_EQ(field[4], 10.0);
}

TEST_F(OFieldCenterTest, solver_array_round_trip_uses_morton_order_and_copies_values) {
    Field field(grid, ghost, order);
    Field::Arr input{10, 20, 30, 40, 50};
    field.assign(input);
    input[0] = -1;
    EXPECT_EQ(field((*order)[0]), 10);
    auto output = field.to_array();
    ASSERT_EQ(output.size(), field.size());
    for (St i = 0; i < output.size(); ++i) {
        EXPECT_EQ(output[i], 10 * (i + 1));
    }
    output[1] = -1;
    EXPECT_EQ(field[1], 20);
    EXPECT_THROW(field.assign(Field::Arr(4)), std::invalid_argument);
}

TEST_F(OFieldCenterTest, zero_and_volume_fields_share_geometry_and_order) {
    Field field(grid, ghost, order);
    field.assign(17);
    const auto zero = field.new_compatible_zero();
    const auto volume = field.new_volume();
    const auto inverse = field.new_inverse_volume();
    EXPECT_EQ(&zero.grid(), grid.get());
    EXPECT_EQ(&zero.ghost(), ghost.get());
    EXPECT_EQ(&zero.order(), order.get());
    const auto product = volume * inverse;
    for (St i = 0; i < field.size(); ++i) {
        EXPECT_EQ(zero[i], 0);
        EXPECT_EQ(volume[i], i < 4 ? 1.0 : 4.0);
        EXPECT_EQ(inverse[i], i < 4 ? 1.0 : 0.25);
        EXPECT_EQ(product[i], 1);
        EXPECT_EQ(field[i], 17);
    }
}

TEST_F(OFieldCenterTest, arithmetic_is_elementwise_and_preserves_operands) {
    Field a(grid, ghost, order);
    Field b(grid, ghost, order);
    a.assign(Field::Arr{2, 4, 6, 8, 10});
    b.assign(Field::Arr{1, 2, 3, 4, 5});
    for (St i = 0; i < a.size(); ++i) {
        const double x = double(i + 1);
        EXPECT_EQ((a + b)[i], 3*x);
        EXPECT_EQ((a - b)[i], x);
        EXPECT_EQ((a * b)[i], 2*x*x);
        EXPECT_EQ((a / b)[i], 2);
        EXPECT_EQ((b + 2)[i], x + 2);
        EXPECT_EQ((b - 2)[i], x - 2);
        EXPECT_EQ((b * 2)[i], x * 2);
        EXPECT_EQ((b / 2)[i], x / 2);
        EXPECT_EQ((2 + b)[i], 2 + x);
        EXPECT_EQ((2 - b)[i], 2 - x);
        EXPECT_EQ((2 * b)[i], 2 * x);
        EXPECT_EQ((2 / b)[i], 2 / x);
        EXPECT_EQ(a[i], 2*x);
        EXPECT_EQ(b[i], x);
    }
}

TEST_F(OFieldCenterTest, same_size_rebuild_invalidates_fields_and_their_copies) {
    Field field(grid, ghost, order);
    field.assign(7.0);
    grid->root_node(0, 0)->clear_children();
    grid->root_node(1, 0)->new_full_children();
    order->rebuild();
    ASSERT_EQ(field.size(), order->size());
    Field copy(field);
    EXPECT_THROW(field[0], std::logic_error);
    EXPECT_THROW(copy((*order)[0]), std::logic_error);
    field.reset();
    EXPECT_EQ(field((*order)[0]), 0.0);
    EXPECT_THROW(copy[0], std::logic_error);
}

TEST_F(OFieldCenterTest, rejects_foreign_orders_and_stale_storage) {
    Field a(grid, ghost, order);
    auto other = std::make_shared<Grid>(Grid::Point(0, 0), 2.0, 5, 1);
    auto other_ghost = std::make_shared<Ghost>(other);
    Field b(other, other_ghost, std::make_shared<Order>(other, other_ghost));
    ASSERT_EQ(a.size(), b.size());
    EXPECT_THROW(a + b, std::invalid_argument);
    grid->root_node(0, 0)->clear_children();
    order->rebuild();
    EXPECT_THROW(a[0], std::logic_error);
    EXPECT_THROW(a.assign(1.0), std::logic_error);
    EXPECT_THROW(a.to_array(), std::logic_error);
    EXPECT_THROW(2.0 * a, std::logic_error);
    Field current(grid, ghost, order);
    EXPECT_THROW(current + a, std::logic_error);
    a.reset();
    EXPECT_EQ((current + a).size(), 2u);
}

TEST(ofield_center, samples_three_dimensional_cells) {
    using Grid = UniformGrid3;
    using Ghost = RegularGhost<Grid>;
    using Order = OOrderMorton_<Grid, Ghost, CenterTag>;
    auto grid = std::make_shared<Grid>(Grid::Point(0, 0, 3), 2.0, 1, 1, 1);
    auto ghost = std::make_shared<Ghost>(grid);
    OFieldCenter_<3, double, Grid, Ghost, Order> field(
        grid, ghost, std::make_shared<Order>(grid, ghost));
    field.assign([](double x, double y, double z) { return x + y + z; });
    EXPECT_EQ(field[0], 6);
    EXPECT_EQ(field.new_volume()[0], 8);
    EXPECT_EQ(field.new_inverse_volume()[0], 0.125);
}

} // namespace
