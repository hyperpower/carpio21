#ifndef _EXAMPLE_LINE_RECONTRUCT_H_
#define _EXAMPLE_LINE_RECONTRUCT_H_

#include "domain/boundary/boundary_index.hpp"
#include "domain/structure/boundary/sbc_ghost_center.hpp"
#include "domain/structure/field/sfield_center.hpp"
#include "domain/structure/grid/uniform.hpp"
#include "domain/structure/ghost/regular.hpp"
#include "domain/structure/io/sgnuplot_actor.hpp"
#include "domain/structure/operator/scommon.hpp"
#include "domain/structure/operator/snorm.hpp"
#include "domain/structure/operator/svof_plic.hpp"
#include "domain/structure/order/xyz.hpp"
#include "geometry/boolean/line_box.hpp"
#include "geometry/fraction/piecewise_linear.hpp"
#include "geometry/io/ggnuplot_actor_maker.hpp"
#include "geometry/objects/analytic/line.hpp"
#include "geometry/objects/basic/box.hpp"

#include "convergence_analysis.hpp"

#include <filesystem>
#include <iostream>
#include <list>
#include <memory>
#include <string>
#include <vector>

using namespace carpio;

namespace line_recontruct {

const std::size_t dim = 2;
const std::string OUTPUTPATH = "./fig/";
const int fig_width = 1200;
const int fig_height = 900;
const double domain_min = 0.0;
const double domain_max = 1.0;

typedef SGridUniform_<dim> Grid;
typedef std::shared_ptr<Grid> spGrid;

typedef SGhostRegular_<dim, Grid> Ghost;
typedef std::shared_ptr<Ghost> spGhost;

typedef SOrderXYZ_<dim, Grid, Ghost, CenterTag> Order;
typedef std::shared_ptr<Order> spOrder;

typedef Point_<double, dim> Point;
typedef SFieldCenter_<dim, double, Grid, Ghost, Order> Field;
typedef Line_<double> Line;
typedef Box_<double, dim> Box;

inline Line MakePresetLine() {
    return Line(1.0, 1.0, 0.78);
}

inline spGrid MakeGrid(int n) {
    Point pmin(domain_min, domain_min);
    return spGrid(new Grid(
            pmin, {n, n}, (domain_max - domain_min) / double(n), 2));
}

inline double CellFraction(const Line& line, const Grid& grid, const Grid::Index& idx) {
    const Box box(grid.v(0, idx), grid.v(3, idx));
    return IntersectionAreaNegative(line, box) / box.area();
}

inline Field MakeFractionField(spGrid grid, spGhost ghost, spOrder order) {
    Field fraction(grid, ghost, order);
    const auto line = MakePresetLine();
    for (const auto& idx : fraction.order()) {
        fraction(idx) = CellFraction(line, *grid, idx);
    }
    return fraction;
}

template<class FIELD_INTERFACE>
inline GnuplotActor ToGnuplotActorReconstructedInterface(
        const FIELD_INTERFACE& interfaces) {
    GnuplotActor actor;
    actor.command("using 1:2:(0.0) title \"reconstructed\" ");
    actor.style("with lines lc rgb \"#FFBA08\" lw 3");

    const auto& grid = interfaces.grid();
    for(auto& idx : interfaces.order()) {
        auto line = interfaces(idx);
        if(line == nullptr) {
            continue;
        }

        auto pbox_min = grid.v(0, idx);
        auto pbox_max = grid.v(3, idx);
        Point local_min(0.0, 0.0);
        Point local_max(pbox_max.x() - pbox_min.x(),
                        pbox_max.y() - pbox_min.y());
        auto points = IntersectLineBox(
                local_min, local_max,
                line->a(), line->b(), line->alpha());
        if(points.size() < 2) {
            continue;
        }

        for(auto& p : points) {
            actor.data().push_back(
                    ToString(p.x() + pbox_min.x(),
                             p.y() + pbox_min.y(), " "));
        }
        actor.data().push_back("");
    }
    return actor;
}

template<class FIELD_INTERFACE>
inline void PlotReconstructedInterface(
        const std::string& method, int n,
        const Field& fraction,
        const FIELD_INTERFACE& interfaces) {
    std::filesystem::create_directories(OUTPUTPATH);

    Gnuplot gnu;
    gnu.set_xrange(domain_min, domain_max);
    gnu.set_yrange(domain_min, domain_max);
    gnu.set_equal_aspect_ratio();
    gnu.set_palette_blues();
    gnu.set_ticslevel(0.1);
    gnu.set_view(55, 25, 1.2, 1.0);

    auto agrid = ToGnuplotActorWireFrame(fraction.grid());
    agrid.command("using 1:2:(0.0) title \"Domain\" ");
    agrid.line_color_grey().line_width(1);

    auto line  = MakePresetLine();
    auto aline = ToGnuplotActor(
            line, std::vector<double>{domain_min - 0.3, domain_max});
    aline.command("using 1:2:(0.0) title \"line\" ");
    aline.line_color_red().line_width(3);

    gnu.add(ToGnuplotActorContour(fraction));
    gnu.add(agrid);
    gnu.add(aline);
    gnu.add(ToGnuplotActorReconstructedInterface(interfaces));
    gnu.set_terminal_png(
            OUTPUTPATH + "reconstruct_" + method + "_n" + ToString(n),
            fig_width, fig_height);
    gnu.plot();
}

inline void ReconstructSolver(const std::string& method, int n,
                              std::list<double>& l1,
                              std::list<double>& l2,
                              std::list<double>& li) {
    std::cout << "[  PLIC  ] Reconstruct line" << std::endl;
    std::cout << "[  INFO  ] Method = " << method << std::endl;
    std::cout << "[  INFO  ] n      = " << n << std::endl;

    auto grid = MakeGrid(n);
    auto ghost = std::make_shared<Ghost>(grid);
    auto order = std::make_shared<Order>(grid, ghost);
    auto fraction = MakeFractionField(grid, ghost, order);

    BoundaryIndex bi;
    auto bc = std::make_shared<SBoundaryConditionGhostCenter_<dim, Ghost>>(ghost);
    bc->assign([line = MakePresetLine()](const Grid& grid, const Grid::Index& idx) {
        return CellFraction(line, grid, idx);
    });
    for (St id = 0; id < Grid::NumFace; ++id) {
        bi.insert(id, bc);
    }
    auto interfaces = ReconstructInterfacePLIC(fraction, bi, method);
    PlotReconstructedInterface(method, n, fraction, interfaces);

    Field reconstructed_fraction(grid, ghost, order);
    const double tol = 1e-16;
    for(auto& idx : fraction.order()) {
        const auto value = fraction(idx);

        if(value <= tol || value >= 1.0 - tol) {
            reconstructed_fraction(idx) = value;
            continue;
        }

        if(interfaces(idx) == nullptr) {
            reconstructed_fraction(idx) = 0.0;
            continue;
        }

        const auto dx = grid->s_(_X_, idx);
        const auto dy = grid->s_(_Y_, idx);
        const auto area = FractionVolume(
                interfaces(idx)->a(), interfaces(idx)->b(),
                interfaces(idx)->alpha(), dx, dy);
        reconstructed_fraction(idx) = area / (dx * dy);
    }

    auto error_fraction = reconstructed_fraction - fraction;
    auto n1 = Norm1(error_fraction);
    auto n2 = Norm2(error_fraction);
    auto ni = NormInf(error_fraction);

    std::cout << "Norm1   = " << n1 << std::endl;
    std::cout << "Norm2   = " << n2 << std::endl;
    std::cout << "NormInf = " << ni << std::endl;

    l1.push_back(n1);
    l2.push_back(n2);
    li.push_back(ni);
}

inline void RunMethod(const std::string& method) {
    std::filesystem::create_directories(OUTPUTPATH);

    std::vector<int> vn = {8, 16, 32};
    std::list<double> l1, l2, li;
    for(auto& n : vn) {
        ReconstructSolver(method, n, l1, l2, li);
    }

    OutputError(OUTPUTPATH + method + "_error_table.txt", vn, l1, l2, li);
    PlotError(OUTPUTPATH + method + "_error", 1, vn, l1, l2, li);
}

inline void RunAll() {
    RunMethod("ccs");
    RunMethod("youngs");
    RunMethod("elvira");
}

}

#endif
