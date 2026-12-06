#include <algorithm>
#include <array>
#include <concepts>
#include <cstddef>
#include <filesystem>
#include <initializer_list>
#include <iterator>
#include <ranges>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

#include "example_define.hpp"
#include "geometry/geometry.hpp"
#include "geometry/polygon-clip/clipping.hpp"

using namespace carpio;

namespace {

using Point = Point_<double, 2>;
using PointChain = PointChain_<double, 2>;

struct LabelledVertex {
    Point point;
    Point label_offset;
};

template<class Container>
concept LabelledVertexContainer = 
        std::ranges::input_range<const Container>
     && std::same_as<std::ranges::range_value_t<const Container>, 
                    LabelledVertex>;

auto MakeArrow(const Point& start, const Point& end,
               const std::string& style, 
               const std::string& color,
               double head_size = 0.010) {
    auto actor = ToGnuplotActorVector(Segment_<double, 2>(start, end));
    actor.style("with vectors head noborder size screen " + std::to_string(head_size)
                + ",20,125 " + style + " lc rgb '" + color + "'");
    return actor;
}

template<LabelledVertexContainer Container>
auto AddPolygon(Gnuplot& gnu, 
                const Container& vertices,
                char name, 
                int& next_label, 
                const std::string& line_style,
                const std::string& color, 
                int point_type, 
                double arrow_position,
                std::vector<GnuplotActor>& arrows) {
    const auto rgb = " rgb '" + color + "'";
    PointChain boundary;
    boundary.set_close();
    std::size_t vertex_number = 1;
    for (const auto& [point, offset] : vertices) {
        boundary.push_back(point);

        const auto label = std::string("{") + name + "}_{"
                         + std::to_string(vertex_number++) + "}";
        gnu.set_label(next_label++, label,
                      point.x() + offset.x(), point.y() + offset.y(),
                      "front center textcolor" + rgb);
    }

    auto edges = ToGnuplotActor(boundary);
    edges.style(line_style + " lc" + rgb);
    gnu.add(edges);

    if (boundary.size() > 1) {
        for (auto current = boundary.begin(); current != boundary.end(); ++current) {
            const auto next = std::next(current);
            const bool closing_edge = next == boundary.end();
            const Point& start = closing_edge ? boundary.front() : *current;
            const Point& end = closing_edge ? *current : *next;
            const Point direction = end - start;
            arrows.push_back(MakeArrow(start + direction * (arrow_position - 0.15),
                                      start + direction * arrow_position, "lw 2.5", color, 0.018));
        }
    }

    auto points = ToGnuplotActor(boundary);
    points.style("with points pt " + std::to_string(point_type) + " ps 2.2 lc" + rgb);
    return points;
}

struct EdgePair {
    Point p1, p2, q1, q2;
};

void AddPoint(Gnuplot& gnu, const Point& point, std::string_view shape,
              const std::string& color, double size) {
    auto actor = ToGnuplotActor(point);
    actor.style("with points pt " + std::to_string(Gnuplot::point_type(shape))
                + " ps " + std::to_string(size) + " lw 2 lc rgb '" + color + "'");
    gnu.add(actor);
}

void PlotEdgeIntersections(const std::string& filename,
                           std::initializer_list<EdgePair> cases) {
    constexpr double html_width_px = 560.0;
    constexpr double html_font_size_px = 16.0;
    constexpr double outer_margin = 0.01;
    constexpr double panel_gap = 0.01;
    const double aspect_ratio = FigureAspectRatio(cases.size(), outer_margin, panel_gap);
    const double panel_width = (1.0 - 2.0 * outer_margin) / aspect_ratio;
    const auto size = FigureSizeForHtml(html_width_px, aspect_ratio, 3.0, html_font_size_px);
    Gnuplot gnu;
    gnu.set_terminal_png("./fig/" + filename, size.width_px, size.height_px,
                         "Palatino", size.font_size_pt);
    gnu.set_equal_aspect_ratio();
    gnu.set_xrange(-2.0, 2.0);
    gnu.set_yrange(-2.0, 2.0);
    gnu.cmd("set bmargin at screen " + std::to_string(outer_margin));
    gnu.cmd("set tmargin at screen " + std::to_string(1.0 - outer_margin));
    gnu.cmd("unset tics");
    gnu.cmd("unset key");
    gnu.cmd("unset border");
    gnu.set_multiplot();

    double left = outer_margin;
    for (const auto& [p1, p2, q1, q2] : cases) {
        gnu.cmd("set lmargin at screen " + std::to_string(left));
        gnu.cmd("set rmargin at screen " + std::to_string(left + panel_width));
        int label_id = 1;
        const auto hit = IntersectClippingSegments(p1, p2, q1, q2);
        if (hit.type == IntersectionType::NO_INTERSECTION) {
            throw std::logic_error("Disjoint edges in " + filename);
        }
        const bool overlap = hit.type == IntersectionType::X_OVERLAP
                          || hit.type == IntersectionType::T_OVERLAP_P
                          || hit.type == IntersectionType::T_OVERLAP_Q
                          || hit.type == IntersectionType::V_OVERLAP;
        if (overlap) {
            const std::array endpoints{p1, p2, q1, q2};
            const Point direction = p2 - p1;
            const auto [first, last] = std::minmax_element(endpoints.begin(), endpoints.end(),
                [&](const Point& a, const Point& b) { return Dot(a, direction) < Dot(b, direction); });
            const Point extension = (*last - *first) * 0.18;
            auto guide = ToGnuplotActor(PointChain(*first - extension, *last + extension));
            guide.style("with lines lw 2 dt (7,5) lc rgb '#A0A0A0'");
            gnu.add(guide);
        }
        gnu.add(MakeArrow(p1, p2, overlap ? "lw 7" : "lw 3.5", "#00A4EF"));
        gnu.add(MakeArrow(q1, q2, overlap ? "lw 3" : "lw 4.5", "#81BC06"));
        const bool shared_start = hit.type == IntersectionType::V_INTERSECTION;
        const double start_label_offset = shared_start ? 0.0 : -0.38;
        const bool p1_left = shared_start || (hit.alpha == 0 ? p2.x() > 0 : p1.x() < 0);
        const bool p2_left = p2.x() < 0;
        const bool q1_left = !shared_start && (hit.beta == 0 ? q2.x() > 0 : q1.x() < 0);
        const bool q2_left = q2.x() < 0;
        constexpr double overlap_label_offset = 0.33;
        const double p_label_offset = overlap ? -overlap_label_offset : 0.0;
        const double q_label_offset = overlap ? overlap_label_offset : 0.0;

        AddPoint(gnu, p1, "filled_circle", "#00A4EF", 2.0);
        gnu.set_label(label_id++, "P_{1}", p1.x() + (overlap ? 0.0 : p1_left ? -0.16 : 0.16),
                      p1.y() + (!overlap && hit.alpha == 0 ? start_label_offset : p_label_offset),
                      overlap ? "front center textcolor rgb '#00A4EF'"
                      : p1_left ? "front right textcolor rgb '#00A4EF'"
                              : "front left textcolor rgb '#00A4EF'");
        AddPoint(gnu, p2, "open_circle", "#00A4EF", 2.0);
        gnu.set_label(label_id++, "P_{2}", p2.x() + (overlap ? 0.0 : p2_left ? -0.16 : 0.16),
                      p2.y() + p_label_offset,
                      overlap ? "front center textcolor rgb '#00A4EF'"
                      : p2_left ? "front right textcolor rgb '#00A4EF'"
                              : "front left textcolor rgb '#00A4EF'");
        AddPoint(gnu, q1, "filled_square", "#81BC06",
                 hit.type == IntersectionType::V_OVERLAP ? 0.8 : 2.0);
        gnu.set_label(label_id++, "Q_{1}", q1.x() + (overlap ? 0.0 : q1_left ? -0.16 : 0.16),
                      q1.y() + (!overlap && hit.beta == 0 ? start_label_offset : q_label_offset),
                      overlap ? "front center textcolor rgb '#81BC06'"
                      : q1_left ? "front right textcolor rgb '#81BC06'"
                              : "front left textcolor rgb '#81BC06'");
        AddPoint(gnu, q2, "open_square", "#81BC06", 2.0);
        gnu.set_label(label_id++, "Q_{2}", q2.x() + (overlap ? 0.0 : q2_left ? -0.16 : 0.16),
                      q2.y() + q_label_offset,
                      overlap ? "front center textcolor rgb '#81BC06'"
                      : q2_left ? "front right textcolor rgb '#81BC06'"
                              : "front left textcolor rgb '#81BC06'");
        if (!overlap) {
            const Point intersection = p1 + (p2 - p1) * static_cast<double>(hit.alpha);
            AddPoint(gnu, intersection, "cross", "#F35325", 1.55);
            const double label_dx = p1.x() == p2.x() || q1.x() == q2.x() ? 0.30 : 0.0;
            gnu.set_label(label_id++, "I", intersection.x() + label_dx, intersection.y() + 0.27,
                          "front center textcolor rgb '#F35325'");
        }
        gnu.plot();
        left += panel_width + panel_gap;
    }

    gnu.unset_multiplot();
    gnu.cmd("unset output");
}

template<LabelledVertexContainer PContainer, LabelledVertexContainer QContainer>
void PlotInputPolygons(const PContainer& polygon_p, const QContainer& polygon_q) {
    Gnuplot gnu;
    gnu.set_terminal_png("./fig/polygon_clipping_input", 1180, 740, "Palatino", 24);
    gnu.set_equal_aspect_ratio();
    gnu.set_xrange(-1.5, 16.5);
    gnu.set_yrange(-2.85, 8.9);
    gnu.cmd("unset border");
    gnu.cmd("unset tics");
    gnu.cmd("unset key");

    int next_label = 1;
    std::vector<GnuplotActor> arrows;
    auto p_points = AddPolygon(gnu, polygon_p, 'P', next_label, "with lines lw 3.5",
                               "#00A4EF", Gnuplot::point_type("filled_circle"), 0.64, arrows);
    auto q_points = AddPolygon(gnu, polygon_q, 'Q', next_label, "with lines lw 5.5 dt (13,7)",
                               "#81BC06", Gnuplot::point_type("filled_square"), 0.44, arrows);
    gnu.add(arrows);
    gnu.add(p_points);
    gnu.add(q_points);
    gnu.plot();
    gnu.cmd("unset output");
}

}  // namespace

int main() {
    const std::array<LabelledVertex, 9> polygon_p{{
        {{ 0,  0}, {-0.72,  0.00}},  // P1
        {{ 2,  4}, {-0.70,  0.35}},  // P2
        {{ 2,  8}, {-0.70,  0.00}},  // P3
        {{ 7,  6}, {-0.08,  0.65}},  // P4
        {{10,  8}, { 0.72,  0.00}},  // P5
        {{12,  4}, { 0.65, -0.04}},  // P6
        {{12,  1}, { 0.65,  0.27}},  // P7
        {{15, -2}, { 0.65, -0.03}},  // P8
        {{ 9,  0}, { 0.00, -0.67}},  // P9
    }};
    const std::array<LabelledVertex, 6> polygon_q{{
        {{12,  6}, { 0.72,  0.00}},  // Q1
        {{ 3,  6}, { 0.47, -0.58}},  // Q2
        {{ 1,  2}, {-0.78,  0.15}},  // Q3
        {{ 4, -1}, { 0.00, -0.67}},  // Q4
        {{ 8,  3}, { 0.50,  0.61}},  // Q5
        {{12, -1}, { 0.00, -0.67}},  // Q6
    }};

    std::filesystem::create_directories("fig");

    PlotInputPolygons(polygon_p, polygon_q);

    PlotEdgeIntersections("x_intersections", {
        {{-1.15, 0.45}, {1.15, -0.45}, {-0.65, -1.0}, {0.65, 1.0}},
        {{-1.10, -0.75}, {1.10, 0.75}, {-0.85, 0.95}, {0.85, -0.95}},
        {{-1.15, 0.2}, {1.15, 0.2}, {0.50, -1.15}, {-0.40, 1.05}},
        {{1.05, 1.0}, {-1.10, -0.9}, {-1.15, 0.55}, {1.15, -0.35}},
    });
    PlotEdgeIntersections("t_intersections", {
        {{-1.15, 0.25}, {1.15, 0.25}, {0.0, 0.25}, {-0.75, -1.05}},
        {{0.0, 0.0}, {0.85, -1.05}, {-1.1, -0.28}, {1.1, 0.28}},
        {{-0.25, -1.15}, {-0.25, 1.15}, {-0.25, 0.35}, {1.0, 0.95}},
        {{0.35, -0.25}, {-1.05, -0.95}, {0.35, 1.05}, {0.35, -1.05}},
    });
    PlotEdgeIntersections("v_intersections", {
        {{0.0, -0.25}, {-1.15, 0.8}, {0.0, -0.25}, {1.15, 0.8}},
        {{0.0, 0.0}, {-1.15, 1.0}, {0.0, 0.0}, {1.05, -1.0}},
        {{0.0, -0.20}, {0.85, 1.1}, {0.0, -0.20}, {-1.15, 0.65}},
        {{0.0, 0.1}, {-0.90, -1.0}, {0.0, 0.1}, {1.15, 0.85}},
    });
    PlotEdgeIntersections("x_overlaps", {
        {{-0.45, 0.1125}, {1.25, -0.3125}, {0.45, -0.1125}, {-1.25, 0.3125}},
        {{0.45, 0.3375}, {-1.25, -0.9375}, {-0.45, -0.3375}, {1.25, 0.9375}},
        {{0.45, 0.0}, {-1.30, 0.0}, {-0.45, 0.0}, {1.30, 0.0}},
        {{0.45, -0.45}, {-1.15, 1.15}, {-0.45, 0.45}, {1.15, -1.15}},
    });
    PlotEdgeIntersections("t_overlaps", {
        {{-0.4,  0.0},  {1.25, 0.0},    {-1.25, 0.0},   {0.4, 0.0}},
        {{-0.4,  0.0},  { 0.8, 0.0},     {-1.0, 0.0},   {1.5, 0.0}},
        {{ 0.8,  0.0},  {-0.4,  0.0},     {-1.0, 0.0},  {1.5, 0.0}},
    });
    PlotEdgeIntersections("t_overlaps2", {
        {{-1.25,  0.0},  {0.4, 0.0},   {-0.4, 0.0},   {1.2, 0.0}},
        {{ 0.4,   0.0},  {1.5, 0.0},   {-0.4, 0.0},   {1.2, 0.0}},
        {{ 1.2,   0.0},  {-1.2,0.0},   {-0.4, 0.0},   {1.0, 0.0}},
    });
    PlotEdgeIntersections("v_overlaps", {
        {{0.0, 0.0}, {1.25, -0.4}, {0.0, 0.0}, {-1.25, 0.4}},
        {{-1.25, 0.4}, {1.25, -0.4}, {-1.25, 0.4}, {0.0, 0.0}},
        {{-1.25, 0.4}, {0.0, 0.0}, {-1.25, 0.4}, {1.25, -0.4}},
    });
    return 0;
}
