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
    using Clipping_<double>::computeIntersections;
};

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

    std::filesystem::create_directories("fig");

    PlotInputPolygons(polygon_p, polygon_q);
    PlotClippingNodeCardGuide();
    PlotClippingNodesDiagram("./fig/clipping_nodes_input", polygon_p, polygon_q);
    ComputeIntersectionsWithPlots(polygon_p, polygon_q);
    PlotClippingNodesDiagram("./fig/clipping_nodes", polygon_p, polygon_q);

    PlotEdgeIntersectionExamples();
    PlotIntersectionVertexExamples();
    return 0;
}
