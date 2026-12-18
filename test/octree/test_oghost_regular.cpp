#include "gtest/gtest.h"
#include "test_define.hpp"
#include "test_octree.h"
#include "domain/octree/io/ognuplot_actor_wire_frame.hpp"

#include <algorithm>
#include <memory>
#include <vector>

using namespace carpio;
using namespace carpio::octree_test;

TEST(oghost_regular, constructs_with_grid) {

    auto grid = std::make_shared<OctreeGrid2>(3, 4);
    RegularGhost<OctreeGrid2> ghost(grid);

    EXPECT_TRUE(ghost.has_grid());
    EXPECT_EQ(ghost.ghost_layer(), 1);
    EXPECT_EQ(&ghost.grid(), grid.get());
    EXPECT_EQ(ghost.type(), "OGhostRegular");
}

TEST(oghost_regular, classifies_root_and_descendant_ghost_nodes_2d) {

    auto grid = std::make_shared<UniformGrid2>(UniformGrid2::Point(0.0, 0.0), 1.0, 3, 4);
    RegularGhost<UniformGrid2> ghost(grid);

    EXPECT_TRUE(ghost.is_ghost(grid->root_node(-1, 0)));
    EXPECT_TRUE(ghost.is_ghost(grid->root_node(3, 2)));
    EXPECT_TRUE(ghost.is_ghost(grid->root_node(1, -1)));
    EXPECT_TRUE(ghost.is_ghost(grid->root_node(1, 4)));

    EXPECT_FALSE(ghost.is_ghost(grid->root_node(0, 0)));
    EXPECT_FALSE(ghost.is_ghost(grid->root_node(2, 3)));
    EXPECT_FALSE(ghost.is_ghost(nullptr));

    UniformGrid2::Node standalone;
    EXPECT_FALSE(ghost.is_ghost(&standalone));

    auto ghost_root = grid->root_node(-1, 0);
    ghost_root->new_child(UniformGrid2::Node::Idx::_PP_);
    ASSERT_NE(ghost_root->child[UniformGrid2::Node::Idx::_PP_], nullptr);
    EXPECT_TRUE(ghost.is_ghost(ghost_root->child[UniformGrid2::Node::Idx::_PP_]));

    auto normal_root = grid->root_node(1, 1);
    normal_root->new_child(UniformGrid2::Node::Idx::_MM_);
    ASSERT_NE(normal_root->child[UniformGrid2::Node::Idx::_MM_], nullptr);
    EXPECT_FALSE(ghost.is_ghost(normal_root->child[UniformGrid2::Node::Idx::_MM_]));
}

TEST(oghost_regular, foreach_root_visits_all_ghost_roots_2d) {

    auto grid = std::make_shared<OctreeGrid2>(3, 4);
    RegularGhost<OctreeGrid2> ghost(grid);

    std::vector<OctreeGrid2::Indices> visited;
    ghost.for_each_root([&visited, &grid](OctreeGrid2::ref_Node node) {
        visited.push_back(grid->storage_1d_idx_to_indices(node.root_xyz_idx()));
    });

    EXPECT_EQ(visited.size(), 18);
    EXPECT_NE(std::find(visited.begin(), visited.end(), OctreeGrid2::Indices(-1, -1)), visited.end());
    EXPECT_NE(std::find(visited.begin(), visited.end(), OctreeGrid2::Indices(-1, 2)), visited.end());
    EXPECT_NE(std::find(visited.begin(), visited.end(), OctreeGrid2::Indices(1, -1)), visited.end());
    EXPECT_NE(std::find(visited.begin(), visited.end(), OctreeGrid2::Indices(3, 1)), visited.end());
    EXPECT_NE(std::find(visited.begin(), visited.end(), OctreeGrid2::Indices(2, 4)), visited.end());
    EXPECT_EQ(std::find(visited.begin(), visited.end(), OctreeGrid2::Indices(1, 1)), visited.end());

    const RegularGhost<OctreeGrid2>& const_ghost = ghost;
    St const_count = 0;
    const_ghost.for_each_root([&const_count](OctreeGrid2::const_ref_Node) {
        ++const_count;
    });
    EXPECT_EQ(const_count, 18);
}

TEST(oghost_regular, detects_normal_root_boundaries_with_connected_neighbors_2d) {

    auto grid = std::make_shared<OctreeGrid2>(3, 4);
    grid->connect_neighbors();
    RegularGhost<OctreeGrid2> ghost(grid);

    EXPECT_TRUE(ghost.is_boundary(grid->root_node(0, 2), _XM_));
    EXPECT_TRUE(ghost.is_boundary(grid->root_node(2, 1), _XP_));
    EXPECT_TRUE(ghost.is_boundary(grid->root_node(1, 0), _YM_));
    EXPECT_TRUE(ghost.is_boundary(grid->root_node(1, 3), _YP_));

    EXPECT_FALSE(ghost.is_boundary(grid->root_node(1, 1), _XM_));
    EXPECT_FALSE(ghost.is_boundary(grid->root_node(1, 1), _XP_));
    EXPECT_FALSE(ghost.is_boundary(grid->root_node(-1, 1), _XP_));
    EXPECT_FALSE(ghost.is_boundary(nullptr, _XM_));
    EXPECT_FALSE(ghost.is_boundary(grid->root_node(1, 1), _ZP_));
}

TEST(oghost_regular, detects_z_boundaries_with_connected_neighbors_3d) {

    auto grid = std::make_shared<OctreeGrid3>(2, 2, 2);
    grid->connect_neighbors();
    RegularGhost<OctreeGrid3> ghost(grid);

    EXPECT_TRUE(ghost.is_boundary(grid->root_node(0, 0, 0), _ZM_));
    EXPECT_TRUE(ghost.is_boundary(grid->root_node(1, 1, 1), _ZP_));
    EXPECT_FALSE(ghost.is_boundary(grid->root_node(0, 0, -1), _ZP_));
}

TEST(oghost_regular, detects_refined_child_boundaries_with_connected_neighbors) {

    auto grid = std::make_shared<UniformGrid2>(UniformGrid2::Point(0.0, 0.0), 1.0, 2, 2);
    grid->connect_neighbors();
    RegularGhost<UniformGrid2> ghost(grid);

    auto normal_root = grid->root_node(0, 0);
    auto ghost_root = grid->root_node(-1, 0);
    normal_root->new_full_children();
    ghost_root->new_child(UniformGrid2::Node::Idx::_MP_);

    auto normal_child = normal_root->child[UniformGrid2::Node::Idx::_MM_];
    ASSERT_NE(normal_child, nullptr);

    EXPECT_TRUE(ghost.is_boundary(normal_child, _XM_));
    EXPECT_FALSE(ghost.is_boundary(normal_child, _XP_));
}

TEST(oghost_regular, sync_mirrors_boundary_leaves_and_reconnects_after_coarsening) {
    auto grid = std::make_shared<UniformGrid2>(UniformGrid2::Point(0, 0), 1.0, 1, 1);
    RegularGhost<UniformGrid2> ghost(grid);
    auto root = grid->root_node(0, 0);
    auto right = grid->root_node(1, 0);
    auto corner = grid->root_node(1, 1);
    root->new_full_children();
    root->child[1]->new_full_children();
    corner->new_child(0);
    grid->connect_neighbors();
    ghost.sync_boundary();

    St count = 0;
    for (const auto& face : grid->faces()) {
        if (!face.is_boundary()) continue;
        ++count;
        const auto c = face.owner();
        const auto g = face.neighbor();
        EXPECT_TRUE(ghost.is_ghost(g));
        EXPECT_TRUE(g->is_leaf());
        EXPECT_EQ(c->level(), g->level());
        EXPECT_EQ(c->get_neighbor(face.direction()), g);
        EXPECT_EQ(g->get_neighbor(Opposite(face.direction())), c);
        const auto tangent = OrthogonalAxis2D(face.axis());
        EXPECT_EQ(c->cell.center(tangent), g->cell.center(tangent));
        EXPECT_EQ(c->cell.get_d(tangent), g->cell.get_d(tangent));
    }
    EXPECT_EQ(count, 10);
    ASSERT_TRUE(right->has_child(0));
    auto mirrored = right->child[0];
    ASSERT_TRUE(mirrored->has_child(2));
    auto fine = mirrored->child[2];
    EXPECT_EQ(root->child[1]->child[3]->get_neighbor(_XP_), fine);
    ghost.sync_boundary();
    EXPECT_EQ(right->child[0]->child[2], fine);

    root->child[1]->clear_children();
    ghost.sync_boundary();
    EXPECT_EQ(root->child[1]->get_neighbor(_XP_), mirrored);
    EXPECT_TRUE(mirrored->is_leaf());
    root->clear_children();
    ghost.sync_boundary();
    EXPECT_TRUE(right->is_leaf());
    EXPECT_EQ(root->get_neighbor(_XP_), right);
    EXPECT_TRUE(corner->is_leaf());
}

TEST(oghost_regular, sync_mirrors_only_the_touching_branch_at_each_corner_2d) {
    auto grid = std::make_shared<UniformGrid2>(UniformGrid2::Point(0, 0), 1.0, 2, 2);
    RegularGhost<UniformGrid2> ghost(grid);
    for (St i = 0; i < 4; ++i) {
        auto root = grid->root_node_1d_index(i);
        root->new_full_children();
        root->child[i]->new_full_children();
    }
    ghost.sync_boundary();
    for (St i = 0; i < 4; ++i) {
        const auto dir = CornerDirectionInOrderXY(i);
        auto corner = grid->root_node((i & 1) ? 2 : -1, (i & 2) ? 2 : -1);
        auto root = grid->root_node_1d_index(i);
        const St mirror = 3 - i;
        for (St j = 0; j < 4; ++j) {
            ASSERT_TRUE(corner->has_child(j));
            EXPECT_EQ(corner->child[j]->has_child(), j == mirror);
        }
        auto leaf = root->child[i]->child[i];
        auto diagonal = corner->child[mirror]->child[mirror];
        ASSERT_NE(diagonal, nullptr);
        EXPECT_EQ(leaf->get_neighbor(dir), diagonal);
        EXPECT_EQ(diagonal->get_neighbor(Opposite(dir)), leaf);
        root->child[i]->clear_children();
    }
    ghost.sync_boundary();
    for (St i = 0; i < 4; ++i) {
        auto leaf = grid->root_node_1d_index(i)->child[i];
        auto diagonal = leaf->get_neighbor(CornerDirectionInOrderXY(i));
        ASSERT_NE(diagonal, nullptr);
        EXPECT_TRUE(diagonal->is_leaf());
        EXPECT_EQ(diagonal->level(), leaf->level());
    }
}

TEST(oghost_regular, sync_completes_partial_ghost_and_prunes_missing_branches) {
    auto grid = std::make_shared<UniformGrid2>(UniformGrid2::Point(0, 0), 1.0, 2, 2);
    RegularGhost<UniformGrid2> ghost(grid);
    auto root = grid->root_node(0, 0);
    root->new_child(0);
    root->child[0]->new_full_children();
    auto left = grid->root_node(-1, 0);
    left->new_child(3);
    left->child[3]->new_full_children();
    ghost.sync_boundary();
    for (St i = 0; i < UniformGrid2::Node::NumChildren; ++i) {
        ASSERT_TRUE(left->has_child(i));
        EXPECT_EQ(left->child[i]->has_child(), i == 1);
        EXPECT_EQ(root->has_child(i), i == 0);
    }
}

TEST(oghost_regular, sync_only_follows_boundary_branches_1d) {
    auto grid = std::make_shared<UniformGrid1>(UniformGrid1::Point(0.0), 1.0, 1);
    RegularGhost<UniformGrid1> ghost(grid);
    auto root = grid->root_node(0);
    root->new_full_children();
    root->child[0]->new_full_children();
    ghost.sync_boundary();
    auto left = grid->root_node(-1);
    ASSERT_TRUE(left->has_child(1));
    EXPECT_TRUE(left->child[1]->has_child(1));
    EXPECT_EQ(root->child[0]->child[0]->get_neighbor(_XM_), left->child[1]->child[1]);
    EXPECT_TRUE(grid->root_node(1)->child[0]->is_leaf());
}

TEST(oghost_regular, sync_mirrors_faces_and_vertices_and_skips_edges_3d) {
    auto grid = std::make_shared<UniformGrid3>(UniformGrid3::Point(0, 0, 0), 1.0, 1, 1, 1);
    RegularGhost<UniformGrid3> ghost(grid);
    auto root = grid->root_node(0, 0, 0);
    root->new_full_children();
    root->child[7]->new_full_children();
    ghost.sync_boundary();
    auto leaf = root->child[7]->child[7];
    for (auto dir : {_XP_, _YP_, _ZP_}) {
        auto neighbor = leaf->get_neighbor(dir);
        ASSERT_NE(neighbor, nullptr);
        EXPECT_TRUE(ghost.is_ghost(neighbor));
        EXPECT_EQ(neighbor->level(), leaf->level());
        EXPECT_EQ(neighbor->get_neighbor(Opposite(dir)), leaf);
    }
    EXPECT_TRUE(grid->root_node(1, 1, 0)->is_leaf());
    auto corner = grid->root_node(1, 1, 1);
    ASSERT_TRUE(corner->has_child(0));
    ASSERT_TRUE(corner->child[0]->has_child(0));
    EXPECT_EQ(leaf->get_neighbor(VertexDirectionInOrder(7)), corner->child[0]->child[0]);
    EXPECT_EQ(corner->child[0]->child[0]->get_neighbor(VertexDirectionInOrder(0)), leaf);
}

TEST(oghost_regular, gnuplot_ghost_roots_2d) {

    auto grid = std::make_shared<UniformGrid2>(UniformGrid2::Point(0.0, 0.0), 0.25, 3, 4);
    auto left_ghost = grid->root_node(-1, 1);
    auto bottom_ghost = grid->root_node(1, -1);
    auto corner_ghost = grid->root_node(-1, -1);

    left_ghost->new_full_children();
    ASSERT_NE(left_ghost->child[UniformGrid2::Node::Idx::_PP_], nullptr);
    left_ghost->child[UniformGrid2::Node::Idx::_PP_]->new_full_children();

    bottom_ghost->new_child(UniformGrid2::Node::Idx::_PM_);
    corner_ghost->new_child(UniformGrid2::Node::Idx::_PP_);

    RegularGhost<UniformGrid2> ghost(grid);

    Gnuplot gnu;
    gnu.set_xrange(-0.35, 1.05);
    gnu.set_yrange(-0.35, 1.30);
    gnu.set_equal_aspect_ratio();

    auto agrid = ToGnuplotActorWireFrame(*grid);
    agrid.line_width(1);
    agrid.line_color("black");

    auto aghost = ToGnuplotActorWireFrame(ghost);
    aghost.title("ghost");
    aghost.line_width(2);
    aghost.line_color("blue");

    gnu.add(agrid);
    gnu.add(aghost);
    gnu.set_terminal_png(FIG_PATH + "OctreeOGhostRegular2D", fig_width, fig_height);
    gnu.plot();
}
