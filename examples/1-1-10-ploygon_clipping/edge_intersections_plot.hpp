#ifndef CARPIO_EXAMPLE_EDGE_INTERSECTIONS_PLOT_HPP
#define CARPIO_EXAMPLE_EDGE_INTERSECTIONS_PLOT_HPP

#include <algorithm>
#include <array>
#include <cstddef>
#include <initializer_list>
#include <stdexcept>
#include <string>
#include <string_view>

#include "example_define.hpp"
#include "geometry/io/ggnuplot_actor_maker.hpp"
#include "geometry/polygon-clip/clipping.hpp"

namespace carpio {

inline auto MakeArrow(const Point_<double, 2>& start, const Point_<double, 2>& end,
               const std::string& style,
               const std::string& color,
               double head_size = 0.010) {
    auto actor = ToGnuplotActorVector(Segment_<double, 2>(start, end));
    actor.style("with vectors head noborder size screen " + std::to_string(head_size)
                + ",20,125 " + style + " lc rgb '" + color + "'");
    return actor;
}

struct EdgePair {
    Point_<double, 2> p1, p2, q1, q2;
};

inline void AddPoint(Gnuplot& gnu, const Point_<double, 2>& point, std::string_view shape,
              const std::string& color, double size) {
    auto actor = ToGnuplotActor(point);
    actor.style("with points pt " + std::to_string(Gnuplot::point_type(shape))
                + " ps " + std::to_string(size) + " lw 2 lc rgb '" + color + "'");
    gnu.add(actor);
}

inline const std::string intersection_p_color = "#00A4EF";
inline const std::string intersection_q_color = "#81BC06";
inline const std::string intersection_cross_color = "#F35325";

inline std::string IntersectionLabelStyle(const std::string& color) {
    return "front textcolor rgb '" + color + "'";
}

inline void AddIntersectionCross(Gnuplot& gnu, const Point_<double, 2>& intersection,
                                 double half_size = 0.05) {
    using Point = Point_<double, 2>;
    for (const Point offset : {Point(half_size, half_size), Point(half_size, -half_size)}) {
        auto stroke = ToGnuplotActor(Segment_<double, 2>(intersection - offset, intersection + offset));
        stroke.style("with lines lw 2.5 lc rgb '" + intersection_cross_color + "'");
        gnu.add(stroke);
    }
}

template<std::size_t N>
inline void AddPositiveSideBackground(Gnuplot& gnu, const std::array<Point_<double, 2>, N>& p,
                                      const Point_<double, 2>& lower, const Point_<double, 2>& upper) {
    static_assert(N >= 2);
    using Point = Point_<double, 2>;
    constexpr double inset = 0.08;
    const double left = lower.x() + inset;
    const double right = upper.x() - inset;
    const double bottom = lower.y() + inset;
    const double top = upper.y() - inset;
    const auto y_on_line = [](const Point& from, const Point& to, double x) {
        return from.y() + (x - from.x()) * (to.y() - from.y()) / (to.x() - from.x());
    };

    // The examples traverse P from left to right, so its positive side is above the path.
    std::array<Point, N + 2> positive_region;
    positive_region.front() = Point{left, y_on_line(p[0], p[1], left)};
    std::copy(p.begin() + 1, p.end() - 1, positive_region.begin() + 1);
    positive_region[N - 1] = Point{right, y_on_line(p[N - 2], p.back(), right)};
    positive_region[N] = Point{right, top};
    positive_region[N + 1] = Point{left, top};
    gnu.set_object_rectangle(1, left, bottom, right, top, "back fc rgb '#E8E8E8' fs solid 1.0 noborder");
    gnu.set_object2d(2, positive_region, "back fc rgb '#C7C7C7' fs solid 1.0 noborder");
}

template<std::size_t N, std::size_t M>
inline void AddIntersectionPaths(Gnuplot& gnu, const std::array<Point_<double, 2>, N>& p,
                                 const std::array<Point_<double, 2>, M>& q) {
    auto p_path = ToGnuplotActor(PointChain_<double, 2>(p, /*close=*/false));
    p_path.style("with lines lw 3.5 lc rgb '" + intersection_p_color + "'");
    gnu.add(p_path);
    auto q_path = ToGnuplotActor(PointChain_<double, 2>(q, /*close=*/false));
    q_path.style("with lines lw 4.5 dt (10,7) lc rgb '" + intersection_q_color + "'");
    gnu.add(q_path);

    for (std::size_t i = 1; i < p.size(); ++i) {
        const auto& from = p[i - 1];
        const auto direction = p[i] - from;
        gnu.add(MakeArrow(from + direction * 0.42, from + direction * 0.60,
                          "lw 3.5", intersection_p_color, 0.018));
    }
}

inline void DrawIntersectionVertexNeighbours(Gnuplot& gnu, const EdgePair& neighbours,
                                             const Point_<double, 2>& lower,
                                             const Point_<double, 2>& upper) {
    const Point_<double, 2> intersection{0.0, 0.0};
    const auto& [p_before, p_after, q_before, q_after] = neighbours;
    constexpr double endpoint_size = 0.4;
    const std::array p{p_before, intersection, p_after};
    const std::array q{q_before, intersection, q_after};
    AddPositiveSideBackground(gnu, p, lower, upper);
    AddIntersectionPaths(gnu, p, q);

    const bool q_before_shared = q_before == p_before || q_before == p_after;
    const bool q_after_shared = q_after == p_before || q_after == p_after;
    constexpr double shared_square_size = 0.23;
    AddPoint(gnu, p_before, "filled_circle", intersection_p_color, endpoint_size);
    AddPoint(gnu, p_after,  "filled_circle", intersection_p_color, endpoint_size);
    AddPoint(gnu, q_before, "filled_square", intersection_q_color,
             q_before_shared ? shared_square_size : endpoint_size);
    AddPoint(gnu, q_after,  "filled_square", intersection_q_color,
             q_after_shared ? shared_square_size : endpoint_size);
    AddIntersectionCross(gnu, intersection, 0.10);

    const auto p_label_style = IntersectionLabelStyle(intersection_p_color);
    const auto q_label_style = IntersectionLabelStyle(intersection_q_color);
    gnu.set_label(1, "P_{-}", p_before.x() - 0.23, p_before.y(), p_label_style + " right");
    gnu.set_label(2, "P_{+}", p_after.x()  + 0.23, p_after.y(),  p_label_style + " left");
    const auto label_q_neighbour = [&](int tag, const std::string& label,
                                      const Point_<double, 2>& point, bool shared) {
        const bool left_of_vertex = point.x() < intersection.x();
        const double dx = left_of_vertex ? -0.23 : 0.23;
        const double dy = shared ? 0.32 : 0.0;
        gnu.set_label(tag, label, point.x() + dx, point.y() + dy,
                      q_label_style + (left_of_vertex ? " right" : " left"));
    };
    label_q_neighbour(3, "Q_{-}", q_before, q_before_shared);
    label_q_neighbour(4, "Q_{+}", q_after, q_after_shared);
    gnu.set_label(5, "I", intersection.x(), intersection.y() - 0.43,
                  IntersectionLabelStyle(intersection_cross_color) + " center");

    gnu.plot();
}

namespace intersection_plot_detail {

struct PanelLayout {
    double svg_width;
    double svg_height;
    double font_size;
    // Margins, panel width, and gap use fractions of the canvas.
    double left_margin;
    double vertical_margin;
    double panel_width;
    double panel_gap;
    bool multiplot;
};

template<class Case, class Draw>
inline void PlotPanels(const std::string& filename, std::initializer_list<Case> cases,
                       const Point_<double, 2>& lower, const Point_<double, 2>& upper,
                       const PanelLayout& layout, Draw draw) {
    Gnuplot gnu;
    gnu.set_terminal_svg("./fig/" + filename, layout.svg_width, layout.svg_height,
                         "Palatino", layout.font_size, "background '#FFFFFF'");
    gnu.set_equal_aspect_ratio();
    gnu.set_xrange(lower.x(), upper.x());
    gnu.set_yrange(lower.y(), upper.y());
    if (layout.vertical_margin == 0.0) {
        gnu.cmd("set margins 0,0,0,0");
    } else {
        gnu.cmd("set bmargin at screen " + std::to_string(layout.vertical_margin));
        gnu.cmd("set tmargin at screen " + std::to_string(1.0 - layout.vertical_margin));
    }
    gnu.cmd("unset border");
    gnu.cmd("unset tics");
    gnu.cmd("unset key");
    if (layout.multiplot) {
        gnu.set_multiplot();
    }

    double panel_left = layout.left_margin;
    for (const auto& example : cases) {
        if (layout.multiplot) {
            gnu.cmd("set lmargin at screen " + std::to_string(panel_left));
            gnu.cmd("set rmargin at screen " + std::to_string(panel_left + layout.panel_width));
        }
        draw(gnu, example);
        panel_left += layout.panel_width + layout.panel_gap;
    }

    if (layout.multiplot) {
        gnu.unset_multiplot();
    }
    gnu.cmd("unset output");
}

} // namespace intersection_plot_detail

template<class Case, class Draw>
inline void PlotIntersectionPanels(const std::string& filename, std::initializer_list<Case> cases,
                                    const Point_<double, 2>& lower, const Point_<double, 2>& upper,
                                    Draw draw) {
    constexpr double panel_height = 540;
    constexpr double panel_gap = 12;
    const auto panel_count = static_cast<double>(cases.size());
    const bool multiple_panels = cases.size() > 1;
    const double panel_width = multiple_panels
        ? panel_height * (upper.x() - lower.x()) / (upper.y() - lower.y())
        : 1040;
    const double outer_margin = multiple_panels ? panel_gap : 0.0;
    const double width = panel_count * panel_width + (panel_count - 1) * panel_gap + 2 * outer_margin;
    const intersection_plot_detail::PanelLayout layout{
        .svg_width = width,
        .svg_height = panel_height,
        .font_size = 42,
        .left_margin = outer_margin / width,
        .vertical_margin = 0.0,
        .panel_width = panel_width / width,
        .panel_gap = panel_gap / width,
        .multiplot = multiple_panels,
    };
    intersection_plot_detail::PlotPanels(filename, cases, lower, upper, layout,
        [&](Gnuplot& gnu, const Case& example) { draw(gnu, example, lower, upper); });
}

inline void PlotIntersectionVertexNeighbours(const std::string& filename,
                                             std::initializer_list<EdgePair> cases) {
    PlotIntersectionPanels(filename, cases, {-3.25, -2.14}, {3.65, 2.0}, DrawIntersectionVertexNeighbours);
}

inline void PlotSharedIntersectionChains() {
    using Point = Point_<double, 2>;
    const std::array p{
        Point{-3.0, -1.08}, Point{-1.6, -0.30}, Point{0.0, 0.04}, Point{1.55, 0.30}, Point{3.0, 0.10},
    };
    constexpr std::array p_indices{"i-1", "i", "i+1", "i+2", "i+3"};
    constexpr std::array q_indices{"j-1", "j", "j+1", "j+2", "j+3"};
    const auto draw_chain = [&](Gnuplot& gnu, bool crossing, const Point& lower, const Point& upper) {
        const std::array q{Point{-2.7, -1.72}, p[1], p[2], p[3], Point{2.74, crossing ? 1.47 : -1.27}};
        AddPositiveSideBackground(gnu, p, lower, upper);
        AddIntersectionPaths(gnu, p, q);

        constexpr double endpoint_size = 0.4;
        constexpr double shared_square_size = 0.23;
        const auto p_label_style = IntersectionLabelStyle(intersection_p_color);
        const auto q_label_style = IntersectionLabelStyle(intersection_q_color);
        int label_tag = 1;
        for (std::size_t i = 0; i < p.size(); ++i) {
            const bool first = i == 0;
            const bool last = i == p.size() - 1;
            const bool shared = !first && !last;
            const double dx = first ? -0.20 : last ? 0.20 : 0.0;
            const std::string alignment = first ? " right" : last ? " left" : " center";
            AddPoint(gnu, p[i], "filled_circle", intersection_p_color, endpoint_size);
            AddPoint(gnu, q[i], "filled_square", intersection_q_color,
                     shared ? shared_square_size : endpoint_size);
            if (shared) AddIntersectionCross(gnu, p[i], 0.10);
            gnu.set_label(label_tag++, std::string("{/Palatino:Italic P}_{") + p_indices[i] + "}",
                          p[i].x() + dx, p[i].y() - (shared ? 0.29 : 0.0), p_label_style + alignment);
            gnu.set_label(label_tag++, std::string("{/Palatino:Italic Q}_{") + q_indices[i] + "}",
                          q[i].x() + dx, q[i].y() + (shared ? 0.29 : 0.0), q_label_style + alignment);
        }
        const std::array labels{"LEFT_ON", "ON_ON", crossing ? "ON_RIGHT" : "ON_LEFT"};
        for (std::size_t i = 0; i < labels.size(); ++i) {
            const auto& vertex = p[i + 1];
            gnu.set_label(label_tag++, labels[i], vertex.x(), vertex.y() + 0.69,
                          "front center noenhanced font ',28' textcolor rgb '#444444'");
        }
        gnu.plot();
    };
    PlotIntersectionPanels("intersection_shared_chain", {true, false},
                           {-3.85, -2.30}, {3.90, 2.10}, draw_chain);
}

inline void PlotIntersectionVertexExamples() {
    using Point = Point_<double, 2>;
    const Point p_before{-2.3, -1.45};
    const Point p_after{2.8, 0.75};
    const Point q_left{-0.8, 1.5};
    const Point q_right{2.05, -1.45};

    PlotIntersectionVertexNeighbours("intersection_vertex_neighbours", {{p_before, p_after, q_left, q_right}});
    PlotIntersectionVertexNeighbours("intersection_vertex_bouncing", {
        {p_before, p_after, q_left, {2.05, 1.5}},
        {p_before, p_after, {-0.95, -1.6}, q_right},
    });
    PlotIntersectionVertexNeighbours("intersection_vertex_left_on", {{p_before, p_after, q_right, p_after}});
    PlotIntersectionVertexNeighbours("intersection_vertex_right_on", {{p_before, p_after, q_left, p_after}});
    PlotIntersectionVertexNeighbours("intersection_vertex_on_on", {{p_before, p_after, p_before, p_after}});
    PlotIntersectionVertexNeighbours("intersection_vertex_on_left", {{p_before, p_after, p_before, q_right}});
    PlotIntersectionVertexNeighbours("intersection_vertex_on_right", {{p_before, p_after, p_before, q_left}});
    PlotSharedIntersectionChains();
}

inline void DrawEdgeIntersection(Gnuplot& gnu, const EdgePair& edges, const std::string& filename) {
    using Point = Point_<double, 2>;
    constexpr double endpoint_size = 0.4;
    constexpr double endpoint_center_size = 0.27;
    const auto& [p1, p2, q1, q2] = edges;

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
        auto guide = ToGnuplotActor(PointChain_<double, 2>(*first - extension, *last + extension));
        guide.style("with lines lw 2 dt (7,5) lc rgb '#A0A0A0'");
        gnu.add(guide);
    }
    gnu.add(MakeArrow(p1, p2, overlap ? "lw 7" : "lw 3.5", intersection_p_color));
    gnu.add(MakeArrow(q1, q2, overlap ? "lw 3" : "lw 4.5", intersection_q_color));
    const bool shared_start = hit.type == IntersectionType::V_INTERSECTION;
    const double start_label_offset = shared_start ? 0.0 : -0.38;
    const bool p1_left = shared_start || (hit.alpha == 0 ? p2.x() > 0 : p1.x() < 0);
    const bool p2_left = p2.x() < 0;
    const bool q1_left = !shared_start && (hit.beta == 0 ? q2.x() > 0 : q1.x() < 0);
    const bool q2_left = q2.x() < 0;
    constexpr double overlap_label_offset = 0.33;
    const double p_label_offset = overlap ? -overlap_label_offset : 0.0;
    const double q_label_offset = overlap ? overlap_label_offset : 0.0;

    const auto endpoint_label_style = [overlap](const std::string& color, bool left) {
        return IntersectionLabelStyle(color) + (overlap ? " center" : left ? " right" : " left");
    };

    AddPoint(gnu, p1, "filled_circle", intersection_p_color, endpoint_size);
    gnu.set_label(label_id++, "P_{1}", p1.x() + (overlap ? 0.0 : p1_left ? -0.16 : 0.16),
                  p1.y() + (!overlap && hit.alpha == 0 ? start_label_offset : p_label_offset),
                  endpoint_label_style(intersection_p_color, p1_left));
    AddPoint(gnu, p2, "filled_circle", intersection_p_color, endpoint_size);
    AddPoint(gnu, p2, "filled_circle", "#FFFFFF", endpoint_center_size);
    gnu.set_label(label_id++, "P_{2}", p2.x() + (overlap ? 0.0 : p2_left ? -0.16 : 0.16),
                  p2.y() + p_label_offset,
                  endpoint_label_style(intersection_p_color, p2_left));
    AddPoint(gnu, q1, "filled_square", intersection_q_color,
             hit.type == IntersectionType::V_OVERLAP ? 0.16 : endpoint_size);
    gnu.set_label(label_id++, "Q_{1}", q1.x() + (overlap ? 0.0 : q1_left ? -0.16 : 0.16),
                  q1.y() + (!overlap && hit.beta == 0 ? start_label_offset : q_label_offset),
                  endpoint_label_style(intersection_q_color, q1_left));
    AddPoint(gnu, q2, "filled_square", intersection_q_color, endpoint_size);
    AddPoint(gnu, q2, "filled_square", "#FFFFFF", endpoint_center_size);
    gnu.set_label(label_id++, "Q_{2}", q2.x() + (overlap ? 0.0 : q2_left ? -0.16 : 0.16),
                  q2.y() + q_label_offset,
                  endpoint_label_style(intersection_q_color, q2_left));
    if (!overlap) {
        const Point intersection = p1 + (p2 - p1) * static_cast<double>(hit.alpha);
        AddIntersectionCross(gnu, intersection);
        const double label_dx = p1.x() == p2.x() || q1.x() == q2.x() ? 0.30 : 0.0;
        gnu.set_label(label_id++, "I", intersection.x() + label_dx, intersection.y() + 0.27,
                      IntersectionLabelStyle(intersection_cross_color) + " center");
    }
    gnu.plot();
}

inline void PlotEdgeIntersections(const std::string& filename,
                                  std::initializer_list<EdgePair> cases) {
    constexpr double html_width_px = 560.0;
    constexpr double html_font_size_px = 16.0;
    constexpr double outer_margin = 0.01;
    constexpr double panel_gap = 0.01;
    const double aspect_ratio = FigureAspectRatio(cases.size(), outer_margin, panel_gap);
    const auto size = FigureSizeForHtml(html_width_px, aspect_ratio, 3.0, html_font_size_px);
    const intersection_plot_detail::PanelLayout layout{
        .svg_width = static_cast<double>(size.width_px),
        .svg_height = static_cast<double>(size.height_px),
        .font_size = html_font_size_px * size.width_px / html_width_px,
        .left_margin = outer_margin,
        .vertical_margin = outer_margin,
        .panel_width = (1.0 - 2.0 * outer_margin) / aspect_ratio,
        .panel_gap = panel_gap,
        .multiplot = true,
    };
    intersection_plot_detail::PlotPanels(filename, cases, {-2.0, -2.0}, {2.0, 2.0}, layout,
        [&](Gnuplot& gnu, const EdgePair& example) { DrawEdgeIntersection(gnu, example, filename); });
}

inline void PlotEdgeIntersectionExamples() {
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
}

} // namespace carpio

#endif
