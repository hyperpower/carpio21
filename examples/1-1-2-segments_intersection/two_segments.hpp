#ifndef _TWO_SEGMENTS_HPP_
#define _TWO_SEGMENTS_HPP_

#include <algorithm>
#include <iostream>
#include <sstream>
#include <string>
#include <variant>
#include <vector>
#include "geometry/boolean/intersection_2_segments.hpp"
#include "geometry/geometry.hpp"
#include "segment_with_name.hpp"

using namespace carpio;

typedef Point_<double, 2>   Point;
typedef SegmentWithName_<double, 2> Segment;

int plot_a_case(const std::string& case_name,
                const Segment& seg1,
                const Segment& seg2,
                const std::vector<Point>& intersection){
    // terminald pngcairo add dpi
	float dpi    = 300;       // dpi (variable)
	float width  = 5.98;    // inch (variable)
	float height = 4.485;  // inch (variable)

	// 1 inch = 72 pt
	float pt2in = 0.013888; // mm (fixed)

	float ptscale = std::round(pt2in*dpi);
	// round(x) = x - floor(x) < 0.5 ? floor(x) : ceil(x);
	float wpx = std::round(width * dpi);
	float hpx = std::round(height * dpi);
 	std::stringstream sst_add;
    sst_add << "fontscale " << ptscale << " linewidth "
                << ptscale << " pointscale " << ptscale;
    // Plot

    Gnuplot gnu;
    gnu.set_terminal_png("./fig/" + case_name,
            wpx, hpx, "Palatino", 10, sst_add.str() );
    gnu.set_xrange(-5, 5);
    gnu.set_yrange(-5, 5);
    auto title = case_name;
    std::replace(title.begin(), title.end(), '_', ' ');
    gnu.set_label(3, title, -4.5, 4);

    const auto add_segment = [&](const Segment& segment, int label_id,
                                 const std::string& color) {
        const bool degenerate = segment.ps() == segment.pe();
        const auto offset = degenerate
            ? Point(0.25, label_id == 1 ? 0.25 : -0.25)
            : segment.normal_unit_vector() * 0.2;
        std::ostringstream label_style;
        label_style << "front textcolor rgb \"#" << color
                    << "\" offset first " << offset.x() << ", " << offset.y();
        const auto center = segment.pc();
        gnu.set_label(label_id, segment.get_name(), center.x(), center.y(),
                      label_style.str());

        if (degenerate) {
            auto point = ToGnuplotActor(segment.ps());
            point.title("Point " + segment.get_name());
            const std::string size = label_id == 1 ? "2.5" : "1.7";
            point.style("with points pointtype 7 pointsize " + size
                        + " lc rgb \"#" + color + "\"");
            gnu.add(point);
            return;
        }

        auto endpoints = ToGnuplotActor(segment);
        endpoints.style("with points pointtype 7 pointsize 2 lw 2 lc rgb \"#"
                        + color + "\"");
        gnu.add(endpoints);

        auto arrow = ToGnuplotActorVector(segment);
        arrow.title("Segment " + segment.get_name());
        arrow.style("with vector head filled size screen 0.03,15,135 lw 2 lc rgb \"#"
                    + color + "\"");
        gnu.add(arrow);
    };

    gnu.set_grid();
    add_segment(seg1, 1, "00A4EF");
    add_segment(seg2, 2, "F25022");
    if (intersection.size() == 1) {
        auto point = ToGnuplotActor(intersection.front());
        point.style("with points pointtype 1 pointsize 2 lw 2 lc black");
        point.title("Intersection point");
        gnu.add(point);
    } else if (intersection.size() == 2) {
        auto overlap = ToGnuplotActor(Segment_<double, 2>(
            intersection.front(), intersection.back()));
        overlap.style("with linespoints pointtype 1 pointsize 2 lw 3 lc black");
        overlap.title("Overlap");
        gnu.add(overlap);
    }

    gnu.plot();
    return 0;
}

int a_case(const std::string& figure_name,
           const Point& p1,
           const Point& p2,
           const Point& p3,
           const Point& p4){
    Segment seg1;
    seg1.ps() = p1;
    seg1.pe() = p2;
    seg1.set_name("P");
    Segment seg2;
    seg2.ps() = p3;
    seg2.pe() = p4;
    seg2.set_name("Q");

    const auto result = ClassifySegmentIntersection2(p1, p2, p3, p4);
    std::cout << ToString(result) << '\n';

    std::vector<Point> intersection;
    const auto add_hit = [&](const auto& event) {
        const auto hit = EvaluateSegmentIntersection2(event, p1, p2, p3, p4);
        intersection.push_back(hit.point);
        std::cout << "  Point " << hit.point << "  alpha=" << hit.alpha
                  << "  beta=" << hit.beta << '\n';
    };
    if (const auto* crossing = std::get_if<SegmentCrossing>(&result)) {
        add_hit(*crossing);
    } else if (const auto* contact = std::get_if<SegmentPointContact>(&result)) {
        add_hit(contact->hit);
    } else if (const auto* overlap = std::get_if<SegmentOverlap>(&result)) {
        add_hit(overlap->first);
        add_hit(overlap->last);
    }

    plot_a_case(figure_name, seg1, seg2, intersection);
    return 0;
}

void two_segments_test(){
    Point p1(  -3,  0.2);
    Point p2(   3,  0.5);
    Point p3( 2.1,  3.0);
    Point p4(-0.8, -1.5);
    // Figure names match the image references in report.rst.
    a_case("INTERSECT", p1, p2, p3, p4);
    a_case("NO", Point( -1,   0), Point(3,    0.5),
           Point(0.8, 2.0), Point(-0.3, 1.0));
    a_case("CONNECT", Point( -1,   0), Point(3,    0.5),
           Point( -1,   0), Point(-0.3, 1.0));
    a_case("TOUCH", Point( -1,   0), Point(3,    0.0),
           Point(  2,   0), Point(-0.5, 1.0));
    a_case("COLLINEAR_CONTACT", Point(-3, 0), Point(1, 0),
           Point(1, 0), Point(3, 0));
    a_case("POINT_AT_ENDPOINT", Point(2, 0), Point(2, 0),
           Point(-2, 0), Point(2, 0));
    a_case("POINT_IN_INTERIOR", Point(-2, 0), Point(2, 0),
           Point(1, 0), Point(1, 0));
    a_case("COINCIDENT_POINTS", Point(1, 1), Point(1, 1),
           Point(1, 1), Point(1, 1));
    a_case("OVERLAP", Point(  0, -1), Point( 4,   3),
           Point( -1, -2), Point( 2,   1));
    a_case("SAME", Point( -1, -1), Point( 2,   2),
           Point( -1, -1), Point( 2,   2));
}


void intersection_on_segment(){
    typedef Rational_<int> Cvt;
    // typedef float Cvt;
    typedef Point_<Cvt, 2> Poi;
    typedef SegmentWithName_<Cvt, 2> Seg;

    Poi p1(  -30, -30);
    Poi p2(   30,  30);

    int dx = 1;
    Poi p3(-25 + dx , -25);
    Poi p4( 25 - dx,   25);
    std::cout << p3 << std::endl;

    Seg seg1(p1, p2, "a");
    Seg seg2(p3, p4, "b");

}

#endif
