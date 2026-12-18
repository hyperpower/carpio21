#include "gtest/gtest.h"
#include "test_octree.h"
#include "domain/octree/grid/oface_iterator.hpp"

#include <algorithm>
#include <array>
#include <ranges>
#include <set>

using namespace carpio;
using namespace carpio::octree_test;

TEST(oface, axis_ranges_preserve_global_and_local_subfaces) {
    UniformGrid2 grid(UniformGrid2::Point(0, 0), 1.0, 2, 1);
    auto coarse = grid.root_node(0, 0);
    grid.root_node(1, 0)->new_full_children();
    grid.root_node(1, 0)->child[0]->new_full_children();

    auto check = [](auto all, auto selected, Axes axis) {
        auto it = selected.begin();
        for (const auto& face : all) {
            if (face.axis() != axis) continue;
            ASSERT_NE(it, selected.end());
            EXPECT_EQ(it->owner(), face.owner());
            EXPECT_EQ(it->neighbor(), face.neighbor());
            EXPECT_EQ(it->direction(), face.direction());
            ++it;
        }
        EXPECT_EQ(it, selected.end());
    };
    for (auto axis : {_X_, _Y_}) {
        check(grid.faces(), grid.faces(axis), axis);
        check(grid.faces(coarse), grid.faces(coarse, axis), axis);
    }
    EXPECT_EQ(std::ranges::distance(grid.faces(coarse, _X_)), 4);
    EXPECT_EQ(std::ranges::distance(grid.faces(coarse, _X_, _M_)), 1);
    EXPECT_EQ(std::ranges::distance(grid.faces(coarse, _X_, _P_)), 3);
    for (const auto& face : grid.faces(coarse, _X_, _P_)) {
        EXPECT_EQ(face.direction(), _XP_);
        EXPECT_TRUE(face.is_coarse_to_fine());
    }
    EXPECT_THROW(grid.faces(coarse, _X_, _C_), std::invalid_argument);
    EXPECT_THROW(grid.faces(coarse, _Z_, _M_), std::invalid_argument);
    EXPECT_THROW(grid.faces(_Z_), std::invalid_argument);
    EXPECT_THROW(grid.faces(coarse, _Z_), std::invalid_argument);
    EXPECT_THROW(grid.faces(nullptr, _X_), std::invalid_argument);
}

TEST(oface, only_missing_links_trigger_grid_lookup) {
    struct Grid : UniformGrid2 {
        using UniformGrid2::UniformGrid2;
        mutable St lookups = 0;

        const_pNode find_neighbor(const_pNode node, const DirectionCode& dir) const {
            ++lookups;
            return UniformGrid2::find_neighbor(node, dir);
        }
    };
    Grid grid(Grid::Point(0, 0), 1.0, 2, 1);
    auto owner = grid.root_node(0, 0);
    using Iterator = OFaceIterator_<Grid>;
    grid.connect_neighbors();
    EXPECT_EQ(std::ranges::distance(Iterator(grid, owner), Iterator()), 4);
    EXPECT_EQ(grid.lookups, 0u);

    owner->neighbor[FaceDirectionInOrder(_XP_)] = nullptr;
    EXPECT_EQ(std::ranges::distance(Iterator(grid, owner, _X_, _M_), Iterator()), 1);
    EXPECT_EQ(std::ranges::distance(Iterator(grid, owner, _Y_), Iterator()), 2);
    EXPECT_EQ(std::ranges::distance(Iterator(grid, _Y_), Iterator()), 4);
    EXPECT_EQ(grid.lookups, 0u);
    auto it = Iterator(grid, owner);
    for (; !it.at_end() && it->direction() != _XP_; ++it) {}
    ASSERT_FALSE(it.at_end());
    EXPECT_EQ(it->neighbor(), grid.root_node(1, 0));
    EXPECT_EQ(grid.lookups, 1u);
}

TEST(oface, grid_lookup_agrees_with_connected_nodes_and_tracks_coarsening) {
    auto grid = std::make_shared<UniformGrid2>(UniformGrid2::Point(0, 0), 1.0, 2, 1);
    RegularGhost<UniformGrid2> ghost(grid);
    auto left = grid->root_node(0, 0);
    auto right = grid->root_node(1, 0);
    left->new_full_children();
    right->new_full_children();
    auto owner = left->child[1];
    EXPECT_EQ(grid->find_neighbor(owner, _XP_), right->child[0]);
    EXPECT_TRUE(ghost.is_boundary(owner, _YM_));
    EXPECT_EQ(std::ranges::distance(grid->faces()), 22);

    grid->connect_neighbors();
    for (const auto& node : grid->nodes(ONodeIteratorType::LEAF)) {
        for (St i = 0; i < UniformGrid2::NumFaces; ++i) {
            const auto dir = FaceDirectionInOrder(i);
            EXPECT_EQ(grid->find_neighbor(&node, dir), node.get_neighbor(dir));
        }
    }
    EXPECT_EQ(std::ranges::distance(grid->faces()), 22);

    right->clear_children();
    EXPECT_EQ(grid->find_neighbor(owner, _XP_), right);
    // The previous cached link pointed into the deleted subtree.
    grid->connect_neighbors();
    EXPECT_EQ(owner->get_neighbor(_XP_), right);
    St count = 0;
    for (const auto& face : grid->faces(owner)) {
        if (face.direction() != _XP_) continue;
        ++count;
        EXPECT_EQ(face.neighbor(), right);
        EXPECT_TRUE(face.is_fine_to_coarse());
    }
    EXPECT_EQ(count, 1u);
}

TEST(oface, missing_child_does_not_expose_an_unrelated_subface) {
    UniformGrid2 grid(UniformGrid2::Point(0, 0), 1.0, 2, 1);
    auto left = grid.root_node(0, 0);
    auto right = grid.root_node(1, 0);
    left->new_full_children();
    right->new_child(2);
    EXPECT_EQ(grid.find_neighbor(left->child[1], _XP_), right);
    for (const auto& face : grid.faces(left->child[1])) {
        EXPECT_NE(face.direction(), _XP_);
    }
    EXPECT_EQ(grid.find_neighbor(left->child[3], _XP_), right->child[2]);
}

TEST(oface, same_level_faces_are_unique_and_boundaries_keep_ghost_neighbors) {
    auto grid = std::make_shared<UniformGrid2>(UniformGrid2::Point(0, 0), 1.0, 3, 2);
    grid->connect_neighbors();
    RegularGhost<UniformGrid2> ghost(grid);
    St interior = 0, boundary = 0;
    std::set<std::pair<St, DirectionCode>> seen;
    for (const auto& face : grid->faces()) {
        ASSERT_TRUE(face.owner()->is_leaf());
        ASSERT_TRUE(face.neighbor()->is_leaf());
        EXPECT_FALSE(ghost.is_ghost(face.owner()));
        EXPECT_EQ(face.neighbor(), face.owner()->find_neighbor(face.direction()));
        EXPECT_EQ(face.is_boundary(), ghost.is_boundary(face.owner(), face.direction()));
        EXPECT_TRUE(seen.emplace(face.owner()->root_xyz_idx(), face.direction()).second);
        EXPECT_EQ(face.area(), 1.0);
        if (face.is_boundary()) {
            ++boundary;
            EXPECT_TRUE(ghost.is_ghost(face.neighbor()));
            EXPECT_FALSE(face.is_same_level());
        } else {
            ++interior;
            EXPECT_TRUE(face.is_same_level());
            EXPECT_EQ(face.orientation(), _M_);
        }
    }
    EXPECT_EQ(interior, 7u);
    EXPECT_EQ(boundary, 10u);
}

TEST(oface, coarse_side_splits_recursively_and_fine_side_reverses_normal) {
    UniformGrid2 grid(UniformGrid2::Point(0, 0), 1.0, 2, 1);
    auto coarse = grid.root_node(0, 0);
    auto refined = grid.root_node(1, 0);
    refined->new_full_children();
    refined->child[0]->new_full_children();
    refined->child[1]->new_full_children(); // Does not touch the coarse side.
    St count = 0;
    double length = 0;
    std::set<double> centers;
    for (const auto& face : grid.faces(coarse)) {
        if (face.direction() != _XP_) continue;
        ++count;
        EXPECT_TRUE(face.is_coarse_to_fine());
        ASSERT_TRUE(face.neighbor()->is_leaf());
        EXPECT_EQ(face.center()(_X_), 1.0);
        centers.insert(face.center()(_Y_));
        length += face.area();
        St reverse = 0;
        for (const auto& back : grid.faces(face.neighbor())) {
            if (back.direction() != _XM_) continue;
            ++reverse;
            EXPECT_TRUE(back.is_fine_to_coarse());
            EXPECT_EQ(back.neighbor(), coarse);
            EXPECT_EQ(back.area(), face.area());
            EXPECT_EQ(back.center()(_Y_), face.center()(_Y_));
        }
        EXPECT_EQ(reverse, 1u);
    }
    EXPECT_EQ(count, 3u);
    EXPECT_EQ(length, 1.0);
    EXPECT_EQ(centers, (std::set<double>{0.125, 0.375, 0.75}));
    EXPECT_EQ(std::ranges::distance(grid.faces(coarse)), 6);
    refined->clear_children();
    EXPECT_EQ(std::ranges::distance(grid.faces()), 7);
}

TEST(oface, nonuniform_3d_interface_has_four_subfaces_and_conserves_area) {
    NonUniformGrid3::ArrCellSize lengths;
    lengths[_X_] = {2.0};
    lengths[_Y_] = {3.0};
    lengths[_Z_] = {1.0, 4.0};
    NonUniformGrid3 grid(NonUniformGrid3::Point(0, 0, 0), lengths);
    grid.root_node(0, 0, 0)->new_full_children();
    auto coarse = grid.root_node(0, 0, 1);
    St same = 0, interface_count = 0, boundary = 0;
    double area = 0, exterior = 0;
    for (const auto& face : grid.faces()) {
        if (face.is_boundary()) {
            ++boundary;
            exterior += face.area();
        } else if (face.is_same_level()) {
            ++same;
        } else {
            ++interface_count;
            EXPECT_TRUE(face.is_fine_to_coarse());
            EXPECT_EQ(face.neighbor(), coarse);
            EXPECT_EQ(face.direction(), _ZP_);
            EXPECT_EQ(face.center()(_Z_), 1.0);
            EXPECT_EQ(face.area(), 1.5);
            area += face.area();
        }
    }
    EXPECT_EQ(same, 12u);
    EXPECT_EQ(interface_count, 4u);
    EXPECT_EQ(boundary, 25u);
    EXPECT_EQ(area, 6.0);
    EXPECT_EQ(exterior, 62.0);
    EXPECT_EQ(std::ranges::distance(grid.faces(coarse)), 9);
    EXPECT_EQ(std::ranges::distance(grid.faces(coarse, _Z_)), 5);
    EXPECT_EQ(std::ranges::distance(grid.faces(_Z_)), 13);
}

TEST(oface, one_dimensional_iterator_and_invalid_owners) {
    UniformGrid1 grid(UniformGrid1::Point(0), 2.0, 2);
    auto root = grid.root_node(0);
    root->new_full_children();
    using Iterator = OFaceIterator_<UniformGrid1>;
    static_assert(std::input_iterator<Iterator>);
    Iterator it(grid);
    auto first = it++;
    EXPECT_EQ(first->direction(), _XM_);
    EXPECT_EQ(first->center()(_X_), 0);
    EXPECT_EQ(first->area(), 1);
    EXPECT_TRUE(first->is_boundary());
    EXPECT_NE(first, it);
    EXPECT_EQ(std::ranges::distance(it, Iterator()), 3);
    EXPECT_THROW(grid.faces(root), std::invalid_argument);
    EXPECT_THROW(grid.faces(nullptr), std::invalid_argument);
    EXPECT_THROW(grid.faces(grid.root_node(-1)), std::invalid_argument);
    UniformNode1 foreign;
    EXPECT_THROW(grid.faces(&foreign), std::invalid_argument);
}

TEST(oface, adaptive_leaf_sides_are_covered_once_without_gaps) {
    auto grid = MakeRandomUniformOctree2(0.0, 0.0, 0.25, 4, 5);
    St local_interior = 0, local_boundary = 0;
    for (const auto& leaf : grid->nodes(ONodeIteratorType::LEAF)) {
        std::array<double, 4> lengths{};
        for (const auto& face : grid->faces(&leaf)) {
            EXPECT_EQ(face.owner(), &leaf);
            ASSERT_TRUE(face.neighbor()->is_leaf());
            const auto& a = leaf.cell;
            const auto& b = face.neighbor()->cell;
            const auto axis = face.axis();
            const auto tangent = axis == _X_ ? _Y_ : _X_;
            EXPECT_EQ(a.get(face.orientation(), axis), b.get(Opposite(face.orientation()), axis));
            const auto low = std::max(a.get(_M_, tangent), b.get(_M_, tangent));
            const auto high = std::min(a.get(_P_, tangent), b.get(_P_, tangent));
            EXPECT_GT(high, low);
            EXPECT_EQ(face.area(), high - low);
            EXPECT_EQ(face.center()(tangent), (low + high) / 2);
            lengths[FaceDirectionInOrder(face.direction())] += face.area();
            if (face.is_boundary()) ++local_boundary;
            else ++local_interior;
        }
        for (auto length : lengths) EXPECT_EQ(length, leaf.cell.get_d(_X_));
    }
    St interior = 0, boundary = 0;
    double perimeter = 0;
    for (OFace_<UniformGrid2> face : grid->faces()) {
        if (face.is_boundary()) {
            ++boundary;
            perimeter += face.area();
        } else {
            ++interior;
            if (face.is_same_level()) {
                EXPECT_EQ(face.orientation(), _M_);
            } else {
                EXPECT_TRUE(face.is_fine_to_coarse());
            }
        }
    }
    EXPECT_EQ(perimeter, 4.5);
    EXPECT_EQ(local_interior, 2 * interior);
    EXPECT_EQ(local_boundary, boundary);
}
