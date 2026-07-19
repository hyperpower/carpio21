#include "geometry/geometry.hpp"
#include "geometry/polygon-clip/polygon_boolean.hpp"
#include "gtest/gtest.h"

#include <list>
#include <string>
#include <vector>

using namespace carpio;

namespace {

typedef GGnuplotActor_<double, 2> GA;
typedef GFile_<double, 2> GF;

struct BooleanResultExpectation {
	std::vector<unsigned int> inter_sizes;
	double inter_area;
	std::vector<unsigned int> union_sizes;
	double union_area;
	std::vector<unsigned int> sub_sizes;
	double sub_area;
};

inline double total_area(const std::vector<PointChain_<double, 2>>& polygons) {
	double area = 0.0;
	for (const auto& polygon : polygons) {
		area += AreaPointChain(polygon);
	}
	return area;
}

inline void assert_polygon_sizes(
		const std::vector<PointChain_<double, 2>>& polygons,
		const std::vector<unsigned int>& sizes) {
	ASSERT_EQ(polygons.size(), sizes.size());
	for (std::size_t i = 0; i < sizes.size(); ++i) {
		EXPECT_EQ(polygons[i].size(), sizes[i]);
	}
}

inline void assert_boolean_result(
		const PointChain_<double, 2>& pcc,
		const PointChain_<double, 2>& pco,
		const BooleanResultExpectation& expected) {
	PolygonBoolean_<double> pb(pcc, pco);

	auto inter = pb.output(BoolOp::Intersection);
	auto uni   = pb.output(BoolOp::Union);
	auto sub   = pb.output(BoolOp::Difference);

	assert_polygon_sizes(inter, expected.inter_sizes);
	assert_polygon_sizes(uni,   expected.union_sizes);
	assert_polygon_sizes(sub,   expected.sub_sizes);

	EXPECT_NEAR(total_area(inter), expected.inter_area, 1e-5);
	EXPECT_NEAR(total_area(uni),   expected.union_area, 1e-5);
	EXPECT_NEAR(total_area(sub),   expected.sub_area, 1e-5);
}

inline void two_pointchains(
		const std::string& aname,
		const PointChain_<double, 2>& pcc,
		const PointChain_<double, 2>& pco){

	PolygonBoolean_<double> pb(pcc, pco);

	auto inter = pb.output(BoolOp::Intersection);
	auto uni   = pb.output(BoolOp::Union);
	auto sub   = pb.output(BoolOp::Difference);
	pb.show_table();

	MakeDir("./fig/");

	Gnuplot gnu;
	gnu.set_terminal_png("./fig/" + aname, 1200, 1200);
	gnu.set("multiplot layout 2, 2 title \"\" font \",11\"");
	gnu.set_xrange(-2, 4);
	gnu.set_yrange(-2, 4);
	gnu.set_title(aname + "Oringal");
	gnu.add(pb.actor_clip(gnu));
	gnu.add(pb.actor_object(gnu));
	gnu.plot();

	gnu.set_title(aname + "Intersection");
//	gnu.add(pb.actor_clip(gnu));
//	gnu.add(pb.actor_object(gnu));
	for (auto& pc : inter) {
		gnu.add(GA::LinesPoints(pc, 7));
	}
	gnu.add(pb.actor_label(gnu));
	gnu.plot();
	//
	gnu.set_title(aname + "Union");
//	gnu.add(pb.actor_clip(gnu));
//	gnu.add(pb.actor_object(gnu));
	for (auto& pc : uni) {
		gnu.add(GA::LinesPoints(pc, 7));
	}
	gnu.plot();
	//
//	gnu.add(pb.actor_clip(gnu));
//	gnu.add(pb.actor_object(gnu));
	gnu.set_title(aname + "subtract");
	for (auto& pc : sub) {
		gnu.add(GA::LinesPoints(pc, 7));
	}
	gnu.plot();
}

} // namespace

TEST(boolean_polygon, test1) {
	typedef Point_<double, 2> Point;
	typedef PointChain_<double, 2> PC;

	std::list<Point> lc;
	lc.push_back(Point(0, 0));
	lc.push_back(Point(2, 0));
	lc.push_back(Point(2, 2));
	lc.push_back(Point(0, 2));
	PC pclip(lc);

	std::list<Point> lo;
	lo.push_back(Point(0.5, 0.5));
	lo.push_back(Point(2.6, 0.5));
	lo.push_back(Point(0.8, 2.5));
	PC pobject(lo);

	assert_boolean_result(pclip, pobject, {{5}, 1.76875, {10}, 4.33125, {3, 6}, 2.23125});

	two_pointchains("test1", pclip, pobject);
}

TEST(boolean_polygon, test2) {
	typedef Point_<double, 2> Point;
	typedef PointChain_<double, 2> PC;

	std::list<Point> lc;
	lc.push_back(Point(0, 0));
	lc.push_back(Point(2, 0));
	lc.push_back(Point(2, 2));
	lc.push_back(Point(0, 2));
	PC pclip(lc);

	std::list<Point> lo;
	lo.push_back(Point(0.5, 0.5));
	lo.push_back(Point(2  , 0.8));
	lo.push_back(Point(0.8, 2.5));
	PC pobject(lo);

	assert_boolean_result(pclip, pobject, {{4}, 1.34801, {8}, 4.10699, {9}, 2.65199});

	two_pointchains("test2", pclip, pobject);
}

TEST(boolean_polygon, test3) {
	typedef Point_<double, 2> Point;
	typedef PointChain_<double, 2> PC;

	std::list<Point> lc;
	lc.push_back(Point(0, 0));
	lc.push_back(Point(2, 0));
	lc.push_back(Point(2, 2));
	lc.push_back(Point(0, 2));
	PC pclip(lc);

	std::list<Point> lo;
	lo.push_back(Point(0.5, 0.5));
	lo.push_back(Point(2.0, 2.0));
	lo.push_back(Point(0.8, 2.5));
	PC pobject(lo);

	assert_boolean_result(pclip, pobject, {{3}, 0.95625, {6}, 4.31875, {6}, 3.04375});

	two_pointchains("test3", pclip, pobject);
}

TEST(boolean_polygon, test4) {
	typedef Point_<double, 2> Point;
	typedef PointChain_<double, 2> PC;

	std::list<Point> lc;
	lc.push_back(Point(0, 0));
	lc.push_back(Point(2, 0));
	lc.push_back(Point(2, 2));
	lc.push_back(Point(0, 2));
	PC pclip(lc);

	std::list<Point> lo;
	lo.push_back(Point( 0.5, 0.5));
	lo.push_back(Point( 2.0, 2.0));
	lo.push_back(Point(-0.8, 2.0));

	PC pobject(lo);

	assert_boolean_result(pclip, pobject, {{4}, 1.73077, {6}, 4.36923, {5}, 2.26923});

	two_pointchains("test4", pclip, pobject);
}

TEST(boolean_polygon, test5) {
	typedef Point_<double, 2> Point;
	typedef PointChain_<double, 2> PC;

	std::list<Point> lc;
	lc.push_back(Point(0, 0));
	lc.push_back(Point(2, 0));
	lc.push_back(Point(2, 2));
	lc.push_back(Point(0, 2));
	PC pclip(lc);

	std::list<Point> lo;
	lo.push_back(Point( 0.5, 0.5));
	lo.push_back(Point( 2.0, 2.0));
	lo.push_back(Point( 1.5, 2.5));
	lo.push_back(Point( 0.8, 1.5));
	lo.push_back(Point( 0.2, 2.5));

	PC pobject(lo);

	assert_boolean_result(pclip, pobject, {{6}, 1.13125, {9}, 4.26875, {3, 6}, 2.86875});

	two_pointchains("test5", pclip, pobject);
}

TEST(boolean_polygon, test6) {
	typedef Point_<double, 2> Point;
	typedef PointChain_<double, 2> PC;

	std::list<Point> lc;
	lc.push_back(Point(0, 0));
	lc.push_back(Point(2, 0));
	lc.push_back(Point(2, 2));
	lc.push_back(Point(0, 2));
	PC pclip(lc);

	std::list<Point> lo;
	lo.push_back(Point( 1.0, 1.0));
	lo.push_back(Point( 3.0, 1.0));
	lo.push_back(Point( 1.0, 3.0));
	lo.push_back(Point( 0.5, 1.5));

	PC pobject(lo);

	assert_boolean_result(pclip, pobject, {{5}, 1.33333, {8}, 5.16667, {7}, 2.66667});

	two_pointchains("test6", pclip, pobject);
}

TEST(boolean_polygon, test7) {
	typedef Point_<double, 2> Point;
	typedef PointChain_<double, 2> PC;

	std::list<Point> lc;
	lc.push_back(Point(0, 0));
	lc.push_back(Point(2, 0));
	lc.push_back(Point(2, 2));
	lc.push_back(Point(0, 2));
	PC pclip(lc);

	std::list<Point> lo;
	lo.push_back(Point( 0.0, -1.0));
	lo.push_back(Point( 2.0, -1.0));
	lo.push_back(Point( 2.0,  3.0));
	lo.push_back(Point( 0.0,  3.0));

	PC pobject(lo);

	assert_boolean_result(pclip, pobject, {{4}, 4.0, {8}, 8.0, {0, 0}, 0.0});

	two_pointchains("test7", pclip, pobject);
}
TEST(boolean_polygon, test8) {
	typedef Point_<double, 2> Point;
	typedef PointChain_<double, 2> PC;

	std::list<Point> lc;
	lc.push_back(Point(0, 0));
	lc.push_back(Point(2, 0));
	lc.push_back(Point(2, 2));
	lc.push_back(Point(0, 2));
	PC pclip(lc);

	std::list<Point> lo;
	lo.push_back(Point( 0.0, 0.5));
	lo.push_back(Point( 2.0, 0.5));
	lo.push_back(Point( 2.0, 1.5));
	lo.push_back(Point( 0.0, 1.5));

	PC pobject(lo);

	assert_boolean_result(pclip, pobject, {{4}, 2.0, {8}, 4.0, {4, 4}, 2.0});

	two_pointchains("test8", pclip, pobject);
}

TEST(boolean_polygon, test9) {
	typedef Point_<double, 2> Point;
	typedef PointChain_<double, 2> PC;

	std::list<Point> lc;
	lc.push_back(Point(0, 0));
	lc.push_back(Point(2, 0));
	lc.push_back(Point(2, 2));
	lc.push_back(Point(0, 2));
	PC pclip(lc);

	std::list<Point> lo;
	lo.push_back(Point(0, 0));
	lo.push_back(Point(2, 0));
	lo.push_back(Point(2, 2));
	lo.push_back(Point(0, 2));

	PC pobject(lo);

	assert_boolean_result(pclip, pobject, {{}, 0.0, {}, 0.0, {}, 0.0});

	two_pointchains("test9", pclip, pobject);
}
//
TEST(boolean_polygon, test10) {
	typedef Point_<double, 2> Point;
	typedef PointChain_<double, 2> PC;

	std::list<Point> lc;
	lc.push_back(Point(0, 0));
	lc.push_back(Point(2, 0));
	lc.push_back(Point(2, 2));
	lc.push_back(Point(0, 2));
	PC pclip(lc);

	std::list<Point> lo;
	lo.push_back(Point(0.0, 0));
	lo.push_back(Point(1.5, 0));
	lo.push_back(Point(0.5, 2));

	PC pobject(lo);

	assert_boolean_result(pclip, pobject, {{3}, 1.5, {6}, 4.0, {7}, 2.5});

	two_pointchains("test10", pclip, pobject);
}

TEST(boolean_polygon, test11) {
	typedef Point_<double, 2> Point;
	typedef PointChain_<double, 2> PC;

	std::list<Point> lc;
	lc.push_back(Point(0, 0));
	lc.push_back(Point(2, 0));
	lc.push_back(Point(2, 2));
	lc.push_back(Point(0, 2));
	PC pclip(lc);

	std::list<Point> lo;
	lo.push_back(Point(1.5, -1.5));
	lo.push_back(Point(2.5, 0.5));
	lo.push_back(Point(1.5, 1.0));
	PC pobject(lo);

	assert_boolean_result(pclip, pobject, {{4}, 0.4375, {7}, 4.8125, {6}, 3.5625});

	two_pointchains("test11", pclip, pobject);
}

TEST(boolean_polygon, test12) {
	typedef Point_<double, 2> Point;
	typedef PointChain_<double, 2> PC;

	std::list<Point> lc;
	lc.push_back(Point(0, 0));
	lc.push_back(Point(2, 0));
	lc.push_back(Point(2, 2));
	lc.push_back(Point(0, 2));
	PC pclip(lc);

	std::list<Point> lo;
	lo.push_back(Point(0.5, -0.5));
	lo.push_back(Point(2.5, -0.5));
	lo.push_back(Point(2.5, 0.5));
	lo.push_back(Point(2.0, 0.5));
	lo.push_back(Point(2.0, 1.5));
	lo.push_back(Point(1.0, 1.0));
	PC pobject(lo);

	assert_boolean_result(pclip, pobject, {{5}, 1.41667, {9}, 5.20833, {6}, 2.58333});

	two_pointchains("test12", pclip, pobject);
}


TEST(boolean_polygon, test13) {
	typedef Point_<double, 2> Point;
	typedef PointChain_<double, 2> PC;

	std::list<Point> lc;
	lc.push_back(Point(0,   0));
	lc.push_back(Point(2,   0));
	lc.push_back(Point(2,   0.5));
	lc.push_back(Point(1.0, 1.0));
	lc.push_back(Point(2,   1.5));
	lc.push_back(Point(2,   2));
	lc.push_back(Point(0,   2));
	PC pclip(lc);

	std::list<Point> lo;
	lo.push_back(Point(0.5, -0.5));
	lo.push_back(Point(2.5, -0.5));
	lo.push_back(Point(2.5, 0.5));
	lo.push_back(Point(2.0, 0.5));
	lo.push_back(Point(2.0, 1.5));
	lo.push_back(Point(1.0, 1.0));
	PC pobject(lo);


//	GF::WritePointChain("test13_clip", pclip);

	assert_boolean_result(pclip, pobject, {{4}, 0.916667, {9}, 5.20833, {6}, 2.58333});

	two_pointchains("test13", pclip, pobject);
}

TEST(boolean_polygon, test14) {
	typedef Point_<double, 2> Point;
	typedef PointChain_<double, 2> PC;

	std::list<Point> lc;
	lc.push_back(Point(0,   0));
	lc.push_back(Point(2,   0));
	lc.push_back(Point(2,   2));
	lc.push_back(Point(0,   2));
	PC pclip(lc);

	std::list<Point> lo;
	lo.push_back(Point(-0.8, -0.5));
	lo.push_back(Point(2.5, -0.5));
	lo.push_back(Point(2.5, 0.5));
	lo.push_back(Point(-0.3, 0.5));
	lo.push_back(Point(-0.3, 1.5));
	lo.push_back(Point(2.3, 1.5));
	lo.push_back(Point(2.3, 1.8));
	lo.push_back(Point(-0.8, 1.8));
	PC pobject(lo);

//	GF::WritePointChain("test14_clip", pclip);

	assert_boolean_result(pclip, pobject, {{4, 4}, 1.6, {12, 4}, 7.73, {4, 4}, 2.4});

	two_pointchains("test14", pclip, pobject);
}


TEST(boolean_polygon, test15) {
	// box seperate
	typedef Point_<double, 2> Point;
	typedef PointChain_<double, 2> PC;

	std::list<Point> lc;
	lc.push_back(Point(0,   0));
	lc.push_back(Point(2,   0));
	lc.push_back(Point(2,   2));
	lc.push_back(Point(0,   2));
	PC pclip(lc);

	std::list<Point> lo;
	lo.push_back(Point(2.1, 2.1));
	lo.push_back(Point(2.5, 2.1));
	lo.push_back(Point(3.5, 3.5));
	lo.push_back(Point(2.1,   3.5));
	PC pobject(lo);

	GF::WritePointChain("test15_clip", pclip);

	assert_boolean_result(pclip, pobject, {{}, 0.0, {4, 4}, 5.26, {4}, 4.0});

	two_pointchains("test15", pclip, pobject);
}

TEST(boolean_polygon, test16) {
	typedef Point_<double, 2> Point;
	typedef PointChain_<double, 2> PC;

	std::list<Point> lc;
	lc.push_back(Point(0, 0));
	lc.push_back(Point(2, 0));
	lc.push_back(Point(2, 2));
	lc.push_back(Point(0, 2));
	PC pclip(lc);

	std::list<Point> lo;
	lo.push_back(Point(1.5, 0.5));
	lo.push_back(Point(1.5, 1.0));
	lo.push_back(Point(1.0, 1.0));
	lo.push_back(Point(0.3, 0.5));
	PC pobject(lo);

	assert_boolean_result(pclip, pobject, {{4}, 0.425, {4}, 4.0, {4, 4}, 4.425});

	two_pointchains("test16", pclip, pobject);
}
TEST(boolean_polygon, test17) {
	typedef Point_<double, 2> Point;
	typedef PointChain_<double, 2> PC;

	std::list<Point> lc;
	lc.push_back(Point(0, 0));
	lc.push_back(Point(2, 0));
	lc.push_back(Point(2, 2));
	lc.push_back(Point(0, 2));
	PC pclip(lc);

	std::list<Point> lo;
	lo.push_back(Point(2.0, 0.5));
	lo.push_back(Point(2.0, 1.0));
	lo.push_back(Point(2.5, 1.3));
	lo.push_back(Point(2.3, 0.5));
	PC pobject(lo);

	assert_boolean_result(pclip, pobject, {{}, 0.0, {6, 4}, 4.245, {6}, 4.0});

	two_pointchains("test17", pclip, pobject);
}
TEST(boolean_polygon, test18) {
	typedef Point_<double, 2> Point;
	typedef PointChain_<double, 2> PC;

	std::list<Point> lc;
	lc.push_back(Point(0, 0));
	lc.push_back(Point(2, 0));
	lc.push_back(Point(2, 2));
	lc.push_back(Point(0, 2));
	PC pclip(lc);

	std::list<Point> lo;
	lo.push_back(Point(0.5, 0.0));
	lo.push_back(Point(2.0, 0.0));
	lo.push_back(Point(2.0, 1.3));
	lo.push_back(Point(1.0, 1.0));
	PC pobject(lo);

	assert_boolean_result(pclip, pobject, {{4}, 1.4, {6}, 4.0, {6}, 2.6});

	two_pointchains("test18", pclip, pobject);
}

TEST(boolean_polygon, test19) {
	typedef Point_<double, 2> Point;
	typedef PointChain_<double, 2> PC;

	std::list<Point> lc;
	lc.push_back(Point(0, 0));
	lc.push_back(Point(2, 0));
	lc.push_back(Point(2, 2));
	lc.push_back(Point(0, 2));
	PC pclip(lc);

	std::list<Point> lo;
	lo.push_back(Point(0.5, 0.5));
	lo.push_back(Point(1.5, 0.4));
	lo.push_back(Point(0.8, 2));

	PC pobject(lo);

	assert_boolean_result(pclip, pobject, {{}, 0.0, {}, 0.0, {}, 0.0});

	two_pointchains("test19", pclip, pobject);
}
TEST(boolean_polygon, test20) {
	typedef Point_<double, 2> Point;
	typedef PointChain_<double, 2> PC;

	std::list<Point> lc;
	lc.push_back(Point(0, 0));
	lc.push_back(Point(2, 0));
	lc.push_back(Point(2, 2));
	lc.push_back(Point(0, 2));
	PC pclip(lc);

	std::list<Point> lo;
	lo.push_back(Point(0, 0));
	lo.push_back(Point(1, -0.5));
	lo.push_back(Point(2, 0));
	lo.push_back(Point(2, 2));
	lo.push_back(Point(1, 2.5));
	lo.push_back(Point(0, 2));

	PC pobject(lo);

	assert_boolean_result(pclip, pobject, {{4}, 4.0, {6}, 5.0, {0, 0}, 0.0});

	two_pointchains("test20", pclip, pobject);
}
