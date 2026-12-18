#pragma once

#include "example_define.hpp"
#include "domain/octree/ghost/oregular.hpp"
#include "domain/octree/grid/ogrid_uniform.hpp"
#include "domain/octree/io/ognuplot_actor_field.hpp"
#include "domain/octree/io/ognuplot_actor_wire_frame.hpp"
#include "domain/octree/operator/ointerpolate.hpp"
#include "domain/octree/operator/onorm.hpp"

#include <cmath>
#include <fstream>
#include <iostream>
#include <list>
#include <memory>
#include <numbers>
#include <string>
#include <vector>

#include "convergence_analysis.hpp"

namespace octree_example {

using namespace carpio;
using Grid = OGridUniform_<double, 2>;
using Ghost = OGhostRegular_<Grid>;
using Order = OOrderMorton_<Grid, Ghost, CenterTag>;
using Field = OFieldCenter_<2, double, Grid, Ghost, Order>;

inline constexpr int Refinements = 4;

inline constexpr int Resolution2D(int level) {
    return 4 << level; // Reciprocal of the largest leaf width.
}

inline void PlotGrid2D(const Grid& grid, const Ghost& ghost) {
    Gnuplot gnu;
    gnu.set_terminal_svg(FIG_PATH + "center_to_face", 680, 650, "Arial", 16, "background '#FFFFFF'");
    gnu.set_equal_aspect_ratio();
    gnu.set_xrange(-0.58, 1.58);
    gnu.set_yrange(-0.58, 1.58);
    gnu.set_xlabel("x");
    gnu.set_ylabel("y");
    gnu.cmd("unset key; set border 3; set tics out nomirror; set xtics 0.25; set ytics 0.25");
    auto edges = ToGnuplotActorWireFrame(grid);
    edges.style("with lines lw 1.8 lc rgb '#173B65'");
    auto ghost_edges = ToGnuplotActorWireFrame(ghost);
    ghost_edges.style("with lines lw 2 lc rgb '#C0C5CA'");
    gnu.add(ghost_edges);
    gnu.add(edges);
    gnu.plot();
}

inline void PlotContour2D(const Field& field, const std::string& name, double max_value) {
    Gnuplot contour;
    contour.set_terminal_svg(FIG_PATH + "center_field_" + name, 760, 650, "Arial", 16, "background '#FFFFFF'");
    contour.set_equal_aspect_ratio();
    contour.set_xrange(0.0, 1.0);
    contour.set_yrange(0.0, 1.0);
    contour.set_xlabel("x");
    contour.set_ylabel("y");
    contour.set_cblabel("u");
    contour.set_cbrange(0.0, max_value);
    contour.set_palette_blues();
    contour.cmd("unset key; set tics out nomirror; set xtics 0.25; set ytics 0.25");
    contour.add(ToGnuplotActorContour(field));
    contour.plot();
}

template<class Fun>
inline Field MakeCenterField2D(int refine_level, const Fun& exact) {
    auto grid = std::make_shared<Grid>(Grid::Point(0.0, 0.0), 0.5, 2, 2);
    for (auto& root : *grid) root.new_full_children();
    grid->root_node(1, 1)->child[0]->new_full_children();
    grid->root_node(0, 0)->child[3]->new_full_children();
    grid->root_node(1, 0)->child[2]->new_full_children();
    grid->root_node(0, 1)->child[2]->new_full_children();
    grid->root_node(1, 1)->child[3]->new_full_children();
    grid->root_node(1, 0)->child[1]->new_full_children();

    for (int level = 0; level < refine_level; ++level) {
        // Snapshot the leaves so new children are only refined on the next pass.
        std::vector<Grid::pNode> leaves;
        for (auto& node : grid->nodes(Grid::NodeType::LEAF)) {
            leaves.push_back(&node);
        }
        for (auto node : leaves) node->new_full_children();
    }

    auto ghost = std::make_shared<Ghost>(grid);
    ghost->sync_boundary();
    auto order = std::make_shared<Order>(grid, ghost);
    Field field(grid, ghost, order);
    field.assign(exact);
    return field;
}

template<class Fun>
inline BoundaryIndex MakeBoundaryIndex2D(const Fun& exact) {
    BoundaryIndex bi;
    for (int id = 0; id < 4; ++id) {
        bi.insert(id, std::make_shared<BoundaryConditionFunXYZ>(BoundaryCondition::_BC1_, exact));
    }
    return bi;
}

struct ErrorHistory {
    std::list<double> l1, l2, linf;

    void append(const NormResult_<Field::ValueType>& e) {
        l1.push_back(e.l1);
        l2.push_back(e.l2);
        linf.push_back(e.linf);
    }

    void output(const std::vector<int>& n, const std::string& name, const std::string& axis) const {
        std::cout << name << " interpolation, " << axis << "-axis\n";
        const auto stem = "error_" + name + "_" + axis;
        OutputError(DATA_PATH + stem + ".csv", n, l1, l2, linf);
        // Keep the original plot names for the sine case.
        const auto plot = name == "nonlinear" ? "error_" + axis : stem;
        PlotError(FIG_PATH + plot, 2, n, l1, l2, linf);
    }
};

template<class Fun>
inline void ConvergenceAnalysis2D(const Fun& exact, const std::string& name,
                                  double max_value, bool plot_grid) {
    const auto bi = MakeBoundaryIndex2D(exact);
    std::vector<int> n;
    ErrorHistory x, y;
    for (int level = 0; level <= Refinements; ++level) {
        const auto field = MakeCenterField2D(level, exact);
        if (level == 0) {
            if (plot_grid) PlotGrid2D(field.grid(), field.ghost());
            PlotContour2D(field, name, max_value);
        }
        n.push_back(Resolution2D(level));
        const auto fx = InterpolateCenterToFace(field, bi, _X_);
        const auto fy = InterpolateCenterToFace(field, bi, _Y_);
        x.append(Norms(fx, exact, FaceSelection::Interior));
        y.append(Norms(fy, exact, FaceSelection::Interior));
    }
    x.output(n, name, "x");
    y.output(n, name, "y");
}

inline void CaseQuadratic2D() {
    const auto exact = [](double x, double y, double) {
        return x * x + 2.0 * y * y;
    };
    ConvergenceAnalysis2D(exact, "quadratic", 3.0, true);
}

inline void CaseNonlinear2D() {
    const auto exact = [](double x, double y, double) {
        return std::sin(std::numbers::pi * x) * std::sin(std::numbers::pi * y);
    };
    ConvergenceAnalysis2D(exact, "nonlinear", 1.0, false);
}

} // namespace octree_example
