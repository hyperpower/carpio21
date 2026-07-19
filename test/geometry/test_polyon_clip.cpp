#include "geometry/polygon-clip/polygon_clip.hpp"
#include "gtest/gtest.h"

using namespace carpio;

TEST(PolygonClip, ConstructScaffold) {
    typedef PointChain_<double, 2> PointChain;
    typedef Point_<double, 2> Point;

    PointChain clip;
    clip.push_back(Point{0.0, 0.0});
    clip.push_back(Point{1.0, 0.0});
    clip.push_back(Point{0.0, 1.0});

    PointChain object;
    object.push_back(Point{0.0, 0.0});
    object.push_back(Point{2.0, 0.0});
    object.push_back(Point{0.0, 2.0});

    PolygonClip_<double> polygon_clip(clip, object);

    EXPECT_EQ(polygon_clip.clip().size(), 3);
    EXPECT_EQ(polygon_clip.object().size(), 3);
    ASSERT_NE(polygon_clip.clip().start(), nullptr);
    ASSERT_NE(polygon_clip.object().start(), nullptr);
    EXPECT_EQ(polygon_clip.clip().start()->type,
              static_cast<int>(PointsNode_<double>::Type::ClipPoint));
    EXPECT_EQ(polygon_clip.object().start()->type,
              static_cast<int>(PointsNode_<double>::Type::ObjectPoint));
    EXPECT_TRUE(polygon_clip.output(BoolOp::Intersection).empty());
}

TEST(PointsLink, ConstructNodeWithPointPointer) {
    typedef Point_<double, 2> Point;
    typedef PointsNode_<double> Node;

    Point point{1.0, 2.0};
    Node node(&point, Node::Type::ClipPoint);

    EXPECT_EQ(node.type, static_cast<int>(Node::Type::ClipPoint));
    EXPECT_EQ(node.point, &point);
    EXPECT_EQ(node.prev, nullptr);
    EXPECT_EQ(node.next, nullptr);
    EXPECT_EQ(node.pair, nullptr);
}

TEST(PointsLink, BuildsRoleTypedSingleChain) {
    typedef Point_<double, 2> Point;
    typedef PointChain_<double, 2> PointChain;
    typedef PointsLink_<double, ClipTag> ClipLink;

    PointChain points;
    points.push_back(Point{0.0, 0.0});
    points.push_back(Point{1.0, 0.0});
    points.push_back(Point{1.0, 1.0});

    ClipLink link(points);

    ASSERT_EQ(link.size(), 3);
    ASSERT_NE(link.start(), nullptr);
    ASSERT_NE(link.last(), nullptr);
    EXPECT_EQ(link.start()->type,
              static_cast<int>(PointsNode_<double>::Type::ClipPoint));
    EXPECT_EQ(link.start()->next->point, &(points.get(1)));
    EXPECT_EQ(link.last()->point, &(points.get(2)));
    EXPECT_EQ(link.next_loop(link.last()), link.start());
    EXPECT_EQ(link.prev_loop(link.start()), link.last());

    int edge_count = 0;
    link.for_each_edge([&edge_count](ClipLink::pNode, ClipLink::pNode) {
        ++edge_count;
    });
    EXPECT_EQ(edge_count, 3);
}

TEST(PointsLink, PairsIntersectionNodes) {
    typedef Point_<double, 2> Point;
    typedef PointsLink_<double, ClipTag> ClipLink;
    typedef PointsLink_<double, ObjectTag> ObjectLink;

    Point point{0.5, 0.5};
    ClipLink clip;
    ObjectLink object;

    auto clip_node = clip.append(&point, PointsNode_<double>::Type::NewPoint);
    auto object_node = object.append(&point, PointsNode_<double>::Type::NewPoint);
    clip_node->pair = object_node;
    object_node->pair = clip_node;

    EXPECT_EQ(clip_node->pair, object_node);
    EXPECT_EQ(object_node->pair, clip_node);
}
