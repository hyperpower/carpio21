#include "gtest/gtest.h"
#include "test_octree.h"
#include "domain/octree/field/ofield_center.hpp"
#include "domain/octree/order/oorder.hpp"
#include "domain/octree/order/oorder_morton.hpp"

#include <algorithm>
#include <memory>
#include <type_traits>
#include <vector>

using namespace carpio;
using namespace carpio::octree_test;

namespace {

typedef OGrid_<double, OCellUniform_<double, 2>, 2> MortonOrderGrid2;
typedef OGhostRegular_<MortonOrderGrid2> MortonOrderGhost2;
typedef OOrderMorton_<MortonOrderGrid2, MortonOrderGhost2, CenterTag> MortonOrder2;

template<class GRID, class GHOST>
class TestOrder : public OOrder_<GRID, GHOST, CenterTag> {
public:
    typedef OOrder_<GRID, GHOST, CenterTag> Base;
    typedef typename Base::spGrid spGrid;
    typedef typename Base::spGhost spGhost;

    TestOrder(spGrid spgrid, spGhost spghost) :
        Base(spgrid, spghost) {
    }
};

std::vector<MortonOrderGrid2::Indices> RootIndicesInOrder(const MortonOrder2& order) {
    std::vector<MortonOrderGrid2::Indices> res;
    for (auto node : order) {
        const auto& root = node->find_root();
        res.push_back(order.grid().storage_1d_idx_to_indices(root.root_xyz_idx()));
    }
    return res;
}

}

TEST(oorder, aliases_instantiate_for_octree_grid_and_ghost) {
    typedef TestOrder<UniformGrid2, RegularGhost<UniformGrid2>> Order;

    static_assert(Order::Dim == 2);
    static_assert(std::is_same<typename Order::Grid, UniformGrid2>::value);
    static_assert(std::is_same<typename Order::Ghost, RegularGhost<UniformGrid2>>::value);
    static_assert(std::is_same<typename Order::Tag, OOrderTag>::value);
    static_assert(std::is_same<typename Order::LocationTag, CenterTag>::value);
    static_assert(std::is_same<typename Order::Indices, UniformGrid2::Indices>::value);
    static_assert(std::is_same<typename Order::Node, UniformGrid2::Node>::value);
    static_assert(std::is_same<typename Order::pNode, UniformGrid2::pNode>::value);
    static_assert(std::is_same<typename Order::const_pNode, UniformGrid2::const_pNode>::value);
    static_assert(std::is_same<typename Order::OrderVector, std::vector<UniformGrid2::const_pNode>>::value);

    SUCCEED();
}

TEST(oorder, stores_grid_and_ghost_shared_pointers) {
    auto grid = std::make_shared<UniformGrid2>(UniformGrid2::Point(0.0, 0.0), 1.0, 3, 4);
    auto ghost = std::make_shared<RegularGhost<UniformGrid2>>(grid);
    TestOrder<UniformGrid2, RegularGhost<UniformGrid2>> order(grid, ghost);

    EXPECT_EQ(order.spgrid(), grid);
    EXPECT_EQ(order.spghost(), ghost);
    EXPECT_EQ(&order.grid(), grid.get());
    EXPECT_EQ(&order.ghost(), ghost.get());
}

TEST(oorder_morton, orders_root_leaf_nodes_by_grid_morton_code) {
    auto grid = std::make_shared<MortonOrderGrid2>(4, 6);
    auto ghost = std::make_shared<MortonOrderGhost2>(grid);
    MortonOrder2 order(grid, ghost);

    std::vector<MortonOrderGrid2::Indices> expected;
    for (auto it = grid->cbegin(); it != grid->cend(); ++it) {
        expected.push_back(it.indices());
    }
    std::sort(expected.begin(), expected.end(), [](const auto& lhs, const auto& rhs) {
        const auto lhs_code = EncodeGridMortonCode<2>(St(lhs.i()), St(lhs.j()), 0);
        const auto rhs_code = EncodeGridMortonCode<2>(St(rhs.i()), St(rhs.j()), 0);
        if (lhs_code != rhs_code) {
            return lhs_code < rhs_code;
        }
        if (lhs.j() != rhs.j()) {
            return lhs.j() < rhs.j();
        }
        return lhs.i() < rhs.i();
    });

    EXPECT_EQ(order.size(), grid->size());
    EXPECT_EQ(RootIndicesInOrder(order), expected);
}

TEST(oorder_morton, stores_only_leaf_nodes_in_each_root_morton_order) {
    auto grid = std::make_shared<MortonOrderGrid2>(2, 2);
    auto ghost = std::make_shared<MortonOrderGhost2>(grid);
    auto root = grid->root_node(0, 0);
    root->cell = MortonOrderGrid2::Cell(0.5, 0.5, 0.5);
    root->new_full_children();

    MortonOrder2 order(grid, ghost);

    ASSERT_EQ(order.size(), 7u);
    auto it = order.begin();
    for (St idx = 0; idx < MortonOrderGrid2::Node::NumChildren; ++idx, ++it) {
        ASSERT_NE(it, order.end());
        EXPECT_TRUE((*it)->is_leaf());
        EXPECT_EQ((*it)->find_root().root_xyz_idx(), root->root_xyz_idx());
        EXPECT_EQ((*it)->idx(), idx);
    }
    for (; it != order.end(); ++it) {
        EXPECT_TRUE((*it)->is_leaf());
        EXPECT_FALSE(ghost->is_ghost(*it));
    }
}

TEST(oorder_morton, rebuilds_live_leaves_after_refinement_and_coarsening) {
    auto grid = std::make_shared<MortonOrderGrid2>(2, 2);
    auto ghost = std::make_shared<MortonOrderGhost2>(grid);
    auto root = grid->root_node(1, 0);
    root->cell = MortonOrderGrid2::Cell(1.5, 0.5, 0.5);
    root->data = 42.0;
    auto padded = grid->root_node(-1, 0);
    padded->set_order_idx(0);
    MortonOrder2 order(grid, ghost);
    EXPECT_FALSE(padded->has_order_idx());
    EXPECT_EQ(order.get_order(root), 1u);
    const auto xyz = root->root_xyz_idx();

    root->new_full_children();
    root->child[1]->new_full_children();
    order.rebuild();
    ASSERT_EQ(order.size(), 10u);
    EXPECT_FALSE(root->has_order_idx());
    EXPECT_FALSE(root->child[1]->has_order_idx());
    EXPECT_EQ(order[2], root->child[1]->child[0]);
    EXPECT_EQ(order[2]->idx(), 0u);
    EXPECT_EQ(order[2]->root_xyz_idx(), xyz);
    EXPECT_EQ(order[2]->data, 42.0);
    St i = 0;
    for (auto node : order) {
        EXPECT_EQ(order[i], node);
        EXPECT_EQ(order.get_order(node), i);
        EXPECT_EQ(node->order_idx(), i);
        ++i;
    }

    root->clear_children();
    order.rebuild();
    EXPECT_EQ(order.size(), 4u);
    EXPECT_EQ(order.get_order(root), 1u);
    EXPECT_EQ(order[1], root);
}

TEST(oorder_morton, rejects_invalid_indices_and_foreign_nodes) {
    auto grid = std::make_shared<MortonOrderGrid2>(2, 2);
    auto ghost = std::make_shared<MortonOrderGhost2>(grid);
    MortonOrder2 order(grid, ghost);
    auto other = std::make_shared<MortonOrderGrid2>(2, 2);
    MortonOrder2 foreign(other, std::make_shared<MortonOrderGhost2>(other));
    EXPECT_THROW(order.get_order(nullptr), std::invalid_argument);
    EXPECT_THROW(order.get_order(grid->root_node(-1, 0)), std::invalid_argument);
    EXPECT_THROW(order.get_order(foreign[0]), std::out_of_range);
    EXPECT_THROW(order[order.size()], std::out_of_range);
    auto node = grid->root_node(0, 0);
    node->set_order_idx(1);
    EXPECT_THROW(order.get_order(node), std::out_of_range);
    node->set_order_idx(order.size());
    EXPECT_THROW(order.get_order(node), std::out_of_range);
    node->reset_order_idx();
    EXPECT_THROW(order.get_order(node), std::invalid_argument);
}

TEST(ofield_center, shares_order_and_resets_storage_after_rebuild) {
    using Field = OFieldCenter_<2, double, MortonOrderGrid2, MortonOrderGhost2, MortonOrder2>;
    auto grid = std::make_shared<MortonOrderGrid2>(2, 2);
    auto ghost = std::make_shared<MortonOrderGhost2>(grid);
    auto order = std::make_shared<MortonOrder2>(grid, ghost);
    auto other = std::make_shared<MortonOrder2>(grid, ghost);
    Field a(grid, ghost, order);
    Field b(grid, ghost, order);
    EXPECT_EQ(&a.order(), &b.order());
    EXPECT_THROW(Field(grid, ghost, other), std::invalid_argument);
    EXPECT_THROW(other->rebuild(), std::invalid_argument);
    for (auto node : *order) {
        a(node) = order->get_order(node) + 1.0;
    }
    const Field& view = a;
    for (St i = 0; i < order->size(); ++i) {
        EXPECT_EQ(view((*order)[i]), i + 1.0);
        EXPECT_EQ(b((*order)[i]), 0.0);
    }
    auto root = grid->root_node(0, 0);
    root->set_order_idx(1);
    EXPECT_THROW(a(root), std::out_of_range);
    root->cell = MortonOrderGrid2::Cell(0.5, 0.5, 0.5);
    root->new_full_children();
    order->rebuild();
    EXPECT_THROW(a(root->child[0]), std::logic_error);
    a.reset();
    EXPECT_EQ(a.size(), 7u);
    EXPECT_EQ(a(root->child[0]), 0.0);
    EXPECT_THROW(b(root->child[0]), std::logic_error);
}

TEST(oorder_morton, rebuild_excludes_newly_masked_interior_leaves) {
    struct MaskedGhost : MortonOrderGhost2 {
        using MortonOrderGhost2::MortonOrderGhost2;
        const_pNode masked = nullptr;

        bool is_ghost(const_pNode node) const override {
            return node == masked || MortonOrderGhost2::is_ghost(node);
        }
    };
    auto grid = std::make_shared<MortonOrderGrid2>(2, 2);
    auto ghost = std::make_shared<MaskedGhost>(grid);
    MortonOrder2 order(grid, ghost);
    ghost->masked = order[0];
    order.rebuild();
    ASSERT_EQ(order.size(), 3u);
    EXPECT_FALSE(ghost->masked->has_order_idx());
    EXPECT_EQ(order.get_order(grid->root_node(1, 0)), 0u);
}

TEST(oorder_morton, numbers_octants_after_an_unrefined_root) {
    using Ghost = RegularGhost<UniformGrid3>;
    auto grid = std::make_shared<UniformGrid3>(UniformGrid3::Point(0, 0, 0), 1.0, 2, 1, 1);
    auto root = grid->root_node(1, 0, 0);
    root->new_full_children();
    OOrderMorton_<UniformGrid3, Ghost, CenterTag> order(grid, std::make_shared<Ghost>(grid));
    ASSERT_EQ(order.size(), 9u);
    for (St i = 0; i < 8; ++i) {
        EXPECT_EQ(order[i + 1], root->child[i]);
        EXPECT_EQ(order.get_order(root->child[i]), i + 1);
        EXPECT_EQ(root->child[i]->idx(), i);
    }
}
