#include <array>
#include <cstddef>
#include <filesystem>
#include <iomanip>
#include <initializer_list>
#include <sstream>
#include <string>
#include <vector>

#include "edge_intersections_plot.hpp"
#include "geometry/geometry.hpp"
#include "geometry/polygon-clip/clipping.hpp"
#include "geometry/polygon-clip/clipping_io.hpp"

using namespace carpio;

namespace {

using Point = Point_<double, 2>;
using Rings = std::vector<Clipping_<double>::Polygon>;

struct ExampleClipping : Clipping_<double> {
    using Clipping_<double>::Candidates;
    using Clipping_<double>::computeIntersections;
    using Clipping_<double>::labelIntersections;
    using Clipping_<double>::markEntries;
};

// Label positions for the shared points in clip-ring traversal order.
const std::array<Point, 9> intersection_label_positions{{
    {0.55, 1.85},  {1.60, 4.35}, {6.85, 6.65}, {11.26, 6.52}, {12.43, 4.28},
    {12.43, 1.20}, {12.40, -1.0}, {5.25, -0.57}, {2.74, -0.48},
}};

Rings MakeInputRings(std::initializer_list<Point> vertices) {
    Rings rings(1);
    for (const auto& point : vertices) {
        rings.front().newVertex(point, true);
    }
    return rings;
}

void SetInputPolygonPlot(Gnuplot& gnu, const std::string& filename) {
    gnu.set_terminal_svg(filename, 1180, 740,
                         "Palatino", 32, "background '#FFFFFF'");
    gnu.set_xrange(-1.5, 16.5);
    gnu.set_yrange(-2.85, 8.9);
}

void PlotInputPolygons(const Rings& polygon_p, const Rings& polygon_q) {
    Gnuplot gnu;
    SetInputPolygonPlot(gnu, "./fig/polygon_clipping_input");
    PlotClippingPolygons(gnu, polygon_p, polygon_q, 0.55);
    gnu.cmd("unset output");
}

void ComputeIntersectionsWithPlots(Rings& polygon_p, Rings& polygon_q) {
    using Edge = ClippingEdge_<double>;
    const std::filesystem::path directory = "./fig/intersection_steps";
    std::filesystem::create_directories(directory);

    // Keep the same original boundaries and vertex labels throughout the sequence.
    const auto first  = detail::ToClippingComponents(polygon_p);
    const auto second = detail::ToClippingComponents(polygon_q);
    std::size_t caption_tag = 1;
    for (const auto& ring : first)  caption_tag += ring.size();
    for (const auto& ring : second) caption_tag += ring.size();
    const auto intersection_style = "front point pt " + std::to_string(Gnuplot::point_type("cross"))
                                  + " ps 1.5 lw 2 lc rgb '#D62728'";

    Gnuplot gnu;
    std::size_t step = 0;
    const auto highlight = [&](int tag, const Edge& edge, const std::string& style) {
        const auto& from = edge.one->p;
        const auto& to = edge.two->p;
        gnu.cmd("set arrow " + std::to_string(tag) + " from " + ToString(from.x(), from.y(), ",")
                + " to " + ToString(to.x(), to.y(), ",") + " front nohead " + style);
    };
    ExampleClipping::computeIntersections(
        polygon_p, 
        polygon_q, 
        [](auto*, auto*) {},
        [&](const Edge& edge_p, const Edge& edge_q, const ClippingSegmentIntersection& hit) {
            std::ostringstream filename;
            filename << "edge_pair_" << std::setw(3) << std::setfill('0') << ++step;
            SetInputPolygonPlot(gnu, (directory / filename.str()).generic_string());
            highlight(1, edge_p, "lw 6 lc rgb '#00A4EF'");
            highlight(2, edge_q, "lw 6 dt (13,7) lc rgb '#81BC06'");
            gnu.cmd("set label " + std::to_string(caption_tag) + " '" + ToString(hit.type)
                    + "' at screen 0.045,0.94 left front noenhanced font ',24' textcolor rgb '#444444'");
            PlotClippingPolygons(gnu, first, second, 0.55, "#767676", "#767676");
            int intersection_tag = static_cast<int>(caption_tag) + 1;
            for (const auto& ring : polygon_p) {
                for (const auto* vertex : ring.vertices(IteratorType::INTERSECTION)) {
                    gnu.set_label(intersection_tag++, "", vertex->p.x(), vertex->p.y(),
                                  intersection_style);
                }
            }
            gnu.cmd("unset output");
        });
}

void PlotLabelIntersections(Rings& polygon_p,
                            const Clipping_<double>::Components& first,
                            const Clipping_<double>::Components& second) {
    ExampleClipping::labelIntersections(polygon_p);

    constexpr std::array label_names{"NONE", "C", "B", "LEFT_ON", "RIGHT_ON",
                                     "ON_ON", "ON_LEFT", "ON_RIGHT", "DC", "DB"};
    Gnuplot gnu;
    SetInputPolygonPlot(gnu, "./fig/intersection_labels");
    int tag = 1;
    for (const auto& ring : first)  tag += static_cast<int>(ring.size());
    for (const auto& ring : second) tag += static_cast<int>(ring.size());
    const std::string legend_style = "left front noenhanced textcolor rgb '#444444'";
    gnu.set_label(tag++, "B  = Bouncing", -1.5, -2.55, legend_style);
    gnu.set_label(tag++, "C  = Crossing", 6.1,  -2.55, legend_style);
    gnu.set_label(tag++, "DB = Delayed bouncing", -1.5, -3.20, legend_style);
    gnu.set_label(tag++, "DC = Delayed crossing",  6.1, -3.20, legend_style);

    const auto marker = "front point pt " + std::to_string(Gnuplot::point_type("cross"))
                      + " ps 1.5 lw 2 lc rgb '#D62728'";
    std::size_t index = 0;
    for (const auto& ring : polygon_p) {
        for (const auto* vertex : ring.vertices(IteratorType::INTERSECTION)) {
            const auto& p = vertex->p;
            const auto& anchor = intersection_label_positions.at(index++);
            const std::string alignment = anchor.x() < p.x() ? "right" : "left";
            gnu.set_label(tag++, "", p.x(), p.y(), marker);
            gnu.set_label(tag++, label_names.at(vertex->label), anchor.x(), anchor.y(),
                          alignment + " front noenhanced textcolor rgb '#444444'");
        }
    }
    PlotClippingPolygons(gnu, first, second, 0.55);
    gnu.cmd("unset output");
}

void PlotMarkEntriesExits(Rings& polygon_p, Rings& polygon_q,
                          const Clipping_<double>::Components& first,
                          const Clipping_<double>::Components& second) {
    const auto first_candidates  = ExampleClipping::markEntries(polygon_p, polygon_q, false);
    const auto second_candidates = ExampleClipping::markEntries(polygon_q, polygon_p, false);

    const auto plot = [&](const std::string& filename, char polygon,
                          const ExampleClipping::Candidates& candidates,
                          const std::string& candidate_name) {
        Gnuplot gnu;
        SetInputPolygonPlot(gnu, filename);
        int tag = 1;
        for (const auto& ring : first)  tag += static_cast<int>(ring.size());
        for (const auto& ring : second) tag += static_cast<int>(ring.size());

        const std::string legend_style = "left front noenhanced textcolor rgb '#444444'";
        gnu.set_label(tag++, "E = Entry", 0.0, -1.75, legend_style);
        gnu.set_label(tag++, "X = Exit",  0.0, -2.40, legend_style);
        gnu.set_label(tag++, "N = Neither", 0.0, -3.05, legend_style);
        const bool empty = candidates.split.empty() && candidates.crossing.empty();
        gnu.set_label(tag++, candidate_name + (empty ? ": empty" : ": S = Split, C = Crossing"),
                      3.85, -2.20, legend_style);

        constexpr std::array status_names{"X", "E", "N"};
        const auto marker = "front point pt " + std::to_string(Gnuplot::point_type("cross"))
                          + " ps 1.5 lw 2 lc rgb '#D62728'";
        std::size_t index = 0;
        for (const auto& ring : polygon_p) {
            for (auto shared : ring.vertices(IteratorType::INTERSECTION)) {
                const auto vertex = polygon == 'P' ? shared : shared->neighbour;
                const auto& p = vertex->p;
                const auto& anchor = intersection_label_positions.at(index++);
                const std::string alignment = anchor.x() < p.x() ? "right" : "left";
                std::string label = status_names.at(vertex->enex);
                if (candidates.split.contains(vertex)) label += " / S";
                if (candidates.crossing.contains(vertex)) label += " / C";
                gnu.set_label(tag++, "", p.x(), p.y(), marker);
                gnu.set_label(tag++, label, anchor.x(), anchor.y(),
                              alignment + " front noenhanced textcolor rgb '#444444'");
            }
        }
        PlotClippingPolygons(gnu, first, second, 0.55);
        gnu.cmd("unset output");
    };
    plot("./fig/intersection_entries_p", 'P', first_candidates, "firstCandidates");
    plot("./fig/intersection_entries_q", 'Q', second_candidates, "secondCandidates");
}

void PlotTracedBoundaries(const Clipping_<double>::Components& first,
                          const Clipping_<double>::Components& second) {
    const Clipping_<double> clipping(first, second);
    const auto plot = [&](BoolOp operation, const std::string& filename) {
        Gnuplot gnu;
        SetInputPolygonPlot(gnu, filename);
        for (const auto& ring : clipping.output(operation)) {
            auto previous = ring.back();
            for (const auto& point : ring) {
                gnu.cmd("set arrow from " + ToString(previous.x(), previous.y(), ",")
                        + " to " + ToString(point.x(), point.y(), ",")
                        + " nohead front lw 7 lc rgb '#FFBA08'");
                previous = point;
            }
        }
        PlotClippingPolygons(gnu, first, second, 0.55);
        gnu.cmd("unset output");
    };
    plot(BoolOp::Intersection, "./fig/tracing_intersection");
    plot(BoolOp::Union, "./fig/tracing_union");
}

void PlotClippingNodeCardGuide() {
    using Card = detail::ClippingNodeCard<double>;
    Card::Node node(Point{2.0, 0.0}, 0.4);
    node.label = IntersectionLabel::CROSSING;
    node.enex = EntryExitLabel::ENTRY;

    const Card previous{.name = "P2"};
    const Card next{.name = "P3"};
    const Card neighbour{.name = "I_01"};
    const Card card{&node, "I_01", 6.8, 1.65, true, 1, &previous, &next, &neighbour};

    Gnuplot gnu;
    gnu.set_terminal_svg("./fig/clipping_node_card", 1500, 680,
                         "Palatino Linotype", 20, "background '#FFFFFF'");
    gnu.set_xrange(0, 18);
    gnu.set_yrange(0, 7.6);
    gnu.set_equal_aspect_ratio();
    gnu.cmd("unset border");
    gnu.cmd("unset tics");
    gnu.cmd("unset key");

    card.draw(gnu);

    int tag = card.first_tag + Card::tags_per_card;
    const auto explain = [&](std::size_t row, bool left, double y, const std::string& title,
                             std::initializer_list<const char*> details) {
        const double edge_x = left ? card.x : card.x + Card::width;
        const double arrow_x = edge_x + (left ? -0.95 : 0.95);
        const double text_x = arrow_x + (left ? -0.25 : 0.25);
        const double cell_y = card.row_top(row) - Card::row_height / 2;
        const std::string alignment = left ? "right" : "left";
        gnu.cmd("set arrow from " + ToString(arrow_x, y - 0.08, ",")
                + " to " + ToString(edge_x, cell_y, ",")
                + " front head filled size screen 0.005,25,90 lw 1.4 lc rgb '#597286'");
        gnu.set_label(tag++, title, text_x, y,
                      alignment + " front noenhanced font 'Palatino Linotype,22' textcolor rgb '#243447'");
        for (const auto* text : details) {
            y -= 0.28;
            gnu.set_label(tag++, text, text_x, y,
                          alignment + " front noenhanced font 'Palatino Linotype,18' textcolor rgb '#43596B'");
        }
    };

    explain(0, true, 6.55, "Node ID", {
        "P# or Q# identifies an input vertex.",
        "I_# identifies an inserted node.",
    });
    explain(Card::links_row, true, 5.45, "Previous node (prev)", {
        "Previous node pointer, or null.",
    });
    explain(Card::links_row, false, 6.10, "Next node (next)", {
        "Next node pointer, or null.",
    });
    explain(2, true, 4.46, "Source", {
        "Original = input vertex. New = inserted node.",
    });
    explain(2, false, 5.08, "Intersection flag", {
        "ISECT marks an intersection.",
        "Blank otherwise.",
    });
    explain(3, true, 3.40, "Position on the original edge", {
        "A fraction in (0, 1), called alpha on P and beta on Q.",
        "Blank when there is no stored edge position.",
    });
    explain(4, false, 3.82, "Intersection classification (label)", {
        "NONE = no classification.",
        "Isolated intersections use CROSSING or BOUNCING.",
        "Shared edges use LEFT_ON, RIGHT_ON, ON_ON,",
        "ON_LEFT, ON_RIGHT (ON = shared edge).",
        "Overlap endpoints use DELAYED_CROSSING",
        "or DELAYED_BOUNCING.",
    });
    explain(5, true, 1.97, "Entry / exit (enex)", {
        "ENTRY enters and EXIT leaves the other polygon.",
        "NEITHER = no entry or exit mark.",
    });
    explain(6, false, 1.57, "Paired node (neighbour)", {
        "Node ID on the other boundary, or null.",
        "outside plot = linked node is outside the diagram.",
    });

    gnu.cmd("plot 0 notitle with lines lc rgb '#FFFFFF'");
    gnu.cmd("unset output");
}

}  // namespace

int main() {
    Rings polygon_p = MakeInputRings({
        {0, 0}, {2, 4}, {2, 8}, {7, 6}, {10, 8},
        {12, 4}, {12, 1}, {15, -2}, {9, 0},
    });
    Rings polygon_q = MakeInputRings({
        {12, 6}, {3, 6}, {1, 2}, {4, -1}, {8, 3}, {12, -1},
    });

    PlotInputPolygons(polygon_p, polygon_q);
    PlotClippingNodeCardGuide();
    PlotClippingNodesDiagram("./fig/clipping_nodes_input", polygon_p, polygon_q);
    const auto first = detail::ToClippingComponents(polygon_p);
    const auto second = detail::ToClippingComponents(polygon_q);
    ComputeIntersectionsWithPlots(polygon_p, polygon_q);
    PlotClippingNodesDiagram("./fig/clipping_nodes", polygon_p, polygon_q);
    PlotLabelIntersections(polygon_p, first, second);
    PlotMarkEntriesExits(polygon_p, polygon_q, first, second);
    PlotTracedBoundaries(first, second);

    PlotEdgeIntersectionExamples();
    PlotIntersectionVertexExamples();
    return 0;
}
