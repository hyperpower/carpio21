#ifndef _CLIPPING_IO_HPP_
#define _CLIPPING_IO_HPP_

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>
#include <iterator>
#include <string>
#include <unordered_map>
#include <vector>

#include "clipping_polygon.hpp"
#include "geometry/io/ggnuplot_actor_maker.hpp"

namespace carpio {

namespace detail {

template<class TYPE>
GnuplotActor MakePolygonGroupBoundaries(const std::vector<PointChain_<TYPE, 2>>& group,
                                       const std::string& color, const std::string& line_style) {
    auto boundaries = ToGnuplotActor(group);
    boundaries.style(line_style + " lc rgb '" + color + "'");
    return boundaries;
}

template<class TYPE>
GnuplotActor MakePolygonGroupMarkers(const std::vector<PointChain_<TYPE, 2>>& group,
                                    const std::string& color, int point_type,
                                    double point_size = 2.2) {
    auto markers = ToGnuplotActor(group);
    markers.style("with points pt " + std::to_string(point_type) + " ps "
                  + std::to_string(point_size) + " lc rgb '" + color + "'");
    return markers;
}

template<class TYPE>
void AddPolygonGroupLabels(Gnuplot& gnu, 
                           const std::vector<PointChain_<TYPE, 2>>& group,
                           char name, 
                           const std::string& color, 
                           double vertical_offset,
                           int& next_label) {
    const auto style = "front center textcolor rgb '" + color + "' offset char 0,"
                     + std::to_string(vertical_offset);
    std::size_t vertex_number = 1;
    for (const auto& boundary : group) {
        for (const auto& point : boundary) {
            const auto label = std::string(1, name) + "_{" + std::to_string(vertex_number++) + "}";
            gnu.set_label(next_label++, label, point.x(), point.y(), style);
        }
    }
}

template<class TYPE>
GnuplotActor MakePolygonGroupDirections(const std::vector<PointChain_<TYPE, 2>>& group,
                                        const std::string& color, double arrow_position) {
    GnuplotActor directions;
    for (const auto& boundary : group) {
        for (auto current = boundary.begin(); current != boundary.end(); ++current) {
            const auto next = std::next(current);
            const bool closing_edge = next == boundary.end();
            if (closing_edge && (!boundary.closed() || boundary.size() < 2)) continue;

            const auto& start = closing_edge ? boundary.front() : *current;
            const auto& end = closing_edge ? *current : *next;
            const auto direction = end - start;
            const Segment_<TYPE, 2> arrow(
                start + direction * static_cast<TYPE>(arrow_position - 0.15),
                start + direction * static_cast<TYPE>(arrow_position));
            MakeGnuplotActorVector(directions, arrow, SegmentTag{});
        }
    }
    directions.style("with vectors head noborder size screen 0.018,20,125 lw 2.5 lc rgb '" + color + "'");
    return directions;
}

template<class TYPE>
std::vector<PointChain_<TYPE, 2>> ToClippingComponents(
        const std::vector<ClippingPolygon_<TYPE>>& rings) {
    std::vector<PointChain_<TYPE, 2>> components;
    components.reserve(rings.size());
    for (const auto& ring : rings) {
        components.emplace_back(ring.polygon());
    }
    return components;
}

template<class TYPE>
struct ClippingNodeCard {
    using Node = ClippingNode_<TYPE>;

    static constexpr double width      = 4.0;
    static constexpr double row_height = 0.63;
    static constexpr std::size_t row_count = 7;
    static constexpr std::size_t links_row = 1;
    static constexpr double height = row_count * row_height;
    static constexpr int tags_per_card = 2 * row_count;

    const Node* node;
    std::string name;
    double x, y;
    bool first_ring;
    int first_tag;
    const ClippingNodeCard* prev = nullptr;
    const ClippingNodeCard* next = nullptr;
    const ClippingNodeCard* neighbour = nullptr;

    double top() const {
        return y + height;
    }

    double row_top(std::size_t row) const {
        return top() - row_height * static_cast<double>(row);
    }

    const char* color() const {
        return first_ring ? "#007DB8" : "#538100";
    }

    std::string name_of_prev() const {
        return prev ? prev->name : "null";
    }

    std::string name_of_next() const {
        return next ? next->name : "null";
    }

    std::string name_of_neighbour() const {
        if (neighbour) {
            return neighbour->name;
        }
        return node->neighbour ? "outside plot" : "null";
    }

    std::string source_label() const {
        return node->source ? "Original" : "New";
    }

    std::string intersection_label() const {
        return node->intersection ? "ISECT" : " ";
    }

    std::string alpha_label() const {
        std::string n = first_ring ? "alpha" : "beta";
        return node->alpha < 0 ? "" : n + " = " + ToString(node->alpha, "%.3g");
    }

    void draw(Gnuplot& gnu) const {
        constexpr std::array labels{"NONE", "CROSSING", "BOUNCING", "LEFT_ON", "RIGHT_ON",
                                    "ON_ON", "ON_LEFT", "ON_RIGHT", "DELAYED_CROSSING", "DELAYED_BOUNCING"};
        constexpr std::array entry_exit{"EXIT", "ENTRY", "NEITHER"};
        const char* title_fill = first_ring ? "#D9F1FF" : "#E9F6CC";
        const char* intersection_fill = node->intersection ? "#FFF0E8" : "#FFFFFF";

        draw_row(gnu, 0, name, title_fill, color());
        draw_row_left(gnu, links_row, "prev:" + name_of_prev(), "#FFFFFF");
        draw_row_right(gnu, links_row, "next:" + name_of_next(), "#FFFFFF");
        draw_row_left(gnu, 2, source_label(), "#FFFFFF");
        draw_row_right(gnu, 2, intersection_label(), intersection_fill);
        draw_row(gnu, 3, alpha_label(), intersection_fill);
        draw_row(gnu, 4, std::string("label ") + labels.at(node->label), intersection_fill);
        draw_row(gnu, 5, std::string("enex ") + entry_exit.at(node->enex), intersection_fill);
        draw_row(gnu, 6, "neighbour " + name_of_neighbour(), intersection_fill);
    }

    void draw_row(Gnuplot& gnu, std::size_t row, const std::string& text,
                  const std::string& fill, const std::string& text_color = "#243447") const {
        draw_row_box(gnu, row, 0, x, x + width, text, fill, text_color);
    }

    void draw_row_left(Gnuplot& gnu, std::size_t row, const std::string& text,
                       const std::string& fill, const std::string& text_color = "#243447") const {
        draw_row_box(gnu, row, 0, x, x + width / 2, text, fill, text_color);
    }

    void draw_row_right(Gnuplot& gnu, std::size_t row, const std::string& text,
                        const std::string& fill, const std::string& text_color = "#243447") const {
        draw_row_box(gnu, row, 1, x + width / 2, x + width, text, fill, text_color);
    }

    void draw_row_box(Gnuplot& gnu, std::size_t row, int cell, double left, double right,
                      const std::string& text, const std::string& fill,
                      const std::string& text_color) const {
        const int tag = first_tag + 2 * static_cast<int>(row) + cell;
        const double top = row_top(row);
        gnu.set_object_rectangle(tag, left, top - row_height, right, top,
                                 "front fc rgb '" + fill + "' fs solid 1.0 border lc rgb '#A3B1BE'");
        gnu.set_label(tag, text, left + (right - left) / 2, top - row_height / 2,
                      "center front noenhanced textcolor rgb '" + text_color + "'");
    }
};

/// Lays out nodes borrowed from existing clipping rings.
template<class TYPE>
class ClippingNodeDiagram {
    using Rings = std::vector<ClippingPolygon_<TYPE>>;
    using Node = ClippingNode_<TYPE>;
    using Card = ClippingNodeCard<TYPE>;

    static constexpr double default_x_max = 32.5;
    static constexpr double horizontal_margin = 2.0;
    static constexpr double column_spacing = 4.9;
    static constexpr double upper_card_y = 10.5;
    static constexpr double lower_card_y = 1.5;

    std::vector<Card> _cards;
    double _x_max = default_x_max;

public:
    ClippingNodeDiagram(const Rings& first, const Rings& second) {
        std::unordered_map<const Node*, std::size_t> indices;
        for (const bool first_ring : {true, false}) {
            const auto& rings = first_ring ? first : second;
            const char prefix = first_ring ? 'P' : 'Q';
            std::size_t source_number = 0;
            std::size_t column = 0;
            for (const auto& ring : rings) {
                for (const auto* node : ring.vertices()) {
                    const double x = horizontal_margin + column_spacing * static_cast<double>(column);
                    indices.emplace(node, _cards.size());
                    const int first_tag = 1 + static_cast<int>(_cards.size()) * Card::tags_per_card;
                    const auto name = node->source ? prefix + std::to_string(++source_number)
                                                   : std::string{};
                    _cards.push_back({node, name, x, first_ring ? upper_card_y : lower_card_y,
                                      first_ring, first_tag});
                    _x_max = std::max(_x_max, x + Card::width + horizontal_margin);
                    ++column;
                }
            }
        }

        // Link cards after the vector has reached its final size.
        const auto find_card = [&](const Node* node) -> Card* {
            const auto position = indices.find(node);
            return position == indices.end() ? nullptr : &_cards[position->second];
        };
        std::size_t next_intersection = 1;
        for (auto& card : _cards) {
            const auto& node = *card.node;
            card.prev = find_card(node.prev);
            card.next = find_card(node.next);
            auto* neighbour = find_card(node.neighbour);
            card.neighbour = neighbour;
            if (card.name.empty()) {
                const auto number = std::to_string(next_intersection++);
                card.name = (number.size() < 2 ? "I_0" : "I_") + number;
                if (neighbour && neighbour->name.empty()) {
                    neighbour->name = card.name;
                }
            }
        }
    }

    ClippingNodeDiagram(const ClippingNodeDiagram&) = delete;
    ClippingNodeDiagram& operator=(const ClippingNodeDiagram&) = delete;

    double svg_width() const {
        return 1920 * _x_max / default_x_max;
    }

    void plot(Gnuplot& gnu) const {
        gnu.set_xrange(0, _x_max);
        gnu.set_yrange(0, 16.5);
        gnu.set_equal_aspect_ratio();
        gnu.cmd("unset border");
        gnu.cmd("unset tics");
        gnu.cmd("unset key");

        const auto cross_column_count = std::count_if(_cards.begin(), _cards.end(), [](const auto& card) {
            return card.first_ring && card.neighbour && card.x != card.neighbour->x;
        });
        constexpr double lower_card_top = lower_card_y + Card::height;
        const double lane_spacing = (upper_card_y - lower_card_top) /
                                    static_cast<double>(cross_column_count + 1);
        const double corner_radius = std::min(0.35, 0.6 * lane_spacing);
        const double head_length = std::min(0.20, 0.4 * lane_spacing);
        const std::string neighbour_color = "#F35325";
        const std::string neighbour_head = " noborder size first " + std::to_string(head_length)
                                           + ",25,90";
        std::size_t lane = 0;

        int object_id = 1 + static_cast<int>(_cards.size()) * Card::tags_per_card;
        const auto draw_corner = [&](double x, double y, double radius, int begin_angle) {
            gnu.set_object(object_id++, "circle at " + coordinate(x, y)
                           + " size first " + std::to_string(radius)
                           + " arc [" + std::to_string(begin_angle) + ":"
                           + std::to_string(begin_angle + 90) + "] nowedge front lw 2"
                           + " fs empty border lc rgb '" + neighbour_color + "'");
        };
        for (const auto& card : _cards) {
            card.draw(gnu);

            draw_ring_links(gnu, card);
            if (card.first_ring && card.neighbour) {
                const auto& target = *card.neighbour;
                const double from_x = card.x + Card::width / 2;
                const double to_x = target.x + Card::width / 2;
                if (from_x == to_x) {
                    draw_arrow(gnu, from_x, card.y, to_x, target.top(), neighbour_color, "heads" + neighbour_head);
                    continue;
                }

                const double turn_y = lower_card_top + lane_spacing * static_cast<double>(++lane);
                const bool rightward = from_x < to_x;
                const double radius = std::min(corner_radius, std::abs(to_x - from_x) / 3);
                const double offset_x = rightward ? radius : -radius;
                const double start_x = from_x + offset_x;
                const double end_x = to_x - offset_x;

                draw_arrow(gnu, from_x, turn_y + radius, from_x, card.y, neighbour_color, "head" + neighbour_head);
                draw_corner(start_x, turn_y + radius, radius, rightward ? 180 : 270);
                draw_arrow(gnu, start_x, turn_y, end_x, turn_y, neighbour_color, "nohead");
                draw_corner(end_x, turn_y - radius, radius, rightward ? 0 : 90);
                draw_arrow(gnu, to_x, turn_y - radius, to_x, target.top(), neighbour_color, "head" + neighbour_head);
            }
        }

        gnu.cmd("plot 0 notitle with lines lc rgb '#FFFFFF'");
    }

private:
    static std::string coordinate(double x, double y) {
        return ToString(x, y, ",");
    }

    static void draw_arrow(Gnuplot& gnu, double x1, double y1, double x2, double y2,
                           const std::string& color, const std::string& style) {
        gnu.cmd("set arrow from " + coordinate(x1, y1) + " to " + coordinate(x2, y2)
                + " front " + style + " lw 2 lc rgb '" + color + "'");
    }

    static void draw_ring_links(Gnuplot& gnu, const Card& card) {
        const std::string color = card.color();
        for (const bool forward : {true, false}) {
            const auto* target = forward ? card.next : card.prev;
            if (!target) {
                continue;
            }
            const double y = card.row_top(Card::links_row) - (forward ? 0.25 : 0.75) * Card::row_height;
            const double from = card.x + (forward ? Card::width : 0.0);
            const double to = target->x + (forward ? 0.0 : Card::width);
            if ((forward && target->x > card.x) || (!forward && target->x < card.x)) {
                draw_arrow(gnu, from, y, to, y, color, "head filled size screen 0.004,25,90");
            } else {
                const double turn_y = card.first_ring ? card.top() + (forward ? 0.95 : 0.45)
                                                       : card.y - (forward ? 1.05 : 0.55);
                const double outer_from = from + (forward ? 0.95 : -0.60);
                const double outer_to = to + (forward ? -0.95 : 0.60);
                draw_arrow(gnu, from, y, outer_from, y, color, "nohead");
                draw_arrow(gnu, outer_from, y, outer_from, turn_y, color, "nohead");
                draw_arrow(gnu, outer_from, turn_y, outer_to, turn_y, color, "nohead");
                draw_arrow(gnu, outer_to, turn_y, outer_to, y, color, "nohead");
                draw_arrow(gnu, outer_to, y, to, y, color, "head filled size screen 0.004,25,90");
            }
        }
    }
};

}  // namespace detail

/// Plots two Clipping_ component groups using the caller's terminal and ranges.
template<class TYPE>
void PlotClippingPolygons(Gnuplot& gnu, 
                          const std::vector<PointChain_<TYPE, 2>>& first,
                          const std::vector<PointChain_<TYPE, 2>>& second,
                          double point_size = 2.2,
                          const std::string& first_color  = "#00A4EF",
                          const std::string& second_color = "#81BC06") {
    gnu.set_equal_aspect_ratio();
    gnu.cmd("unset border");
    gnu.cmd("unset tics");
    gnu.cmd("unset key");

    gnu.add(detail::MakePolygonGroupBoundaries(first,  first_color, "with lines lw 3.5"));
    gnu.add(detail::MakePolygonGroupBoundaries(second, second_color, "with lines lw 5.5 dt (13,7)"));
    gnu.add(detail::MakePolygonGroupDirections(first,  first_color, 0.64));
    gnu.add(detail::MakePolygonGroupDirections(second, second_color, 0.44));
    gnu.add(detail::MakePolygonGroupMarkers(first, first_color,
                                           Gnuplot::point_type("filled_circle"), point_size));
    gnu.add(detail::MakePolygonGroupMarkers(second, second_color,
                                           Gnuplot::point_type("filled_square"), point_size));

    int next_label = 1;
    detail::AddPolygonGroupLabels(gnu, first,  'P', first_color, -0.9, next_label);
    detail::AddPolygonGroupLabels(gnu, second, 'Q', second_color, 0.9, next_label);
    gnu.plot();
}

/// Plots two Clipping_ ring groups, including any vertices inserted during clipping.
template<class TYPE>
void PlotClippingPolygons(Gnuplot& gnu, 
                          const std::vector<ClippingPolygon_<TYPE>>& first,
                          const std::vector<ClippingPolygon_<TYPE>>& second,
                          double point_size = 2.2,
                          const std::string& first_color  = "#00A4EF",
                          const std::string& second_color = "#81BC06") {
    PlotClippingPolygons(gnu, detail::ToClippingComponents(first), detail::ToClippingComponents(second),
                         point_size, first_color, second_color);
}

/// Plots the current nodes and links of two clipping ring groups in a fresh Gnuplot session.
template<class TYPE>
void PlotClippingNodes(Gnuplot& gnu,
                       const std::vector<ClippingPolygon_<TYPE>>& first,
                       const std::vector<ClippingPolygon_<TYPE>>& second) {
    detail::ClippingNodeDiagram<TYPE>(first, second).plot(gnu);
}

/// Writes the current nodes of two clipping ring groups to filename + ".svg".
template<class TYPE>
void PlotClippingNodesDiagram(const std::string& filename,
                              const std::vector<ClippingPolygon_<TYPE>>& first,
                              const std::vector<ClippingPolygon_<TYPE>>& second) {
    const detail::ClippingNodeDiagram<TYPE> diagram(first, second);
    Gnuplot gnu;
    gnu.set_terminal_svg(filename, diagram.svg_width(), 1000,
                         "Palatino", 19, "background '#FFFFFF'");
    diagram.plot(gnu);
    gnu.cmd("unset output");
}

}

#endif
