#include <algorithm>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <memory> 
#include <string>
// #include "utility/clock.hpp"
#ifdef OPENMP
#include <omp.h>
#endif 
#include "algebra/algebra.hpp"
// #include "algebra/io/gnuplot_actor_a.hpp"
#include "io/gnuplot.hpp"
#include "io/text_file.hpp"
#include "utility/tinyformat.hpp"
#include <memory>

using namespace carpio;
typedef MatrixV_<Vt>    Mat;
typedef MatrixSCR_<Vt>  MatSCR;
typedef MatrixSCO_<Vt>  MatSCO;
typedef ArrayListV_<Vt> Arr;
typedef Jacobi_<Vt>     Solver;

const std::string matrix_names[] = {"685_bus.mtx"};

St MissingDiagonalCount(const MatSCR& mat) {
    St missing = 0;
    for (St i = 0; i < mat.size_i(); ++i) {
        St j = mat.row_ptr(i);
        const St end = mat.row_ptr(i + 1);
        while (j < end && mat.col_ind(j) != i) {
            ++j;
        }
        if (j == end || mat.val(j) == 0) {
            ++missing;
        }
    }
    return missing;
}

void plot_residual(const std::string& fn, const Solver& s){
    Gnuplot gnu;
    gnu.set_terminal_png(fn);
    gnu.set_grid();
    gnu.set_ylogscale();
    // gnu.set_xlogscale();
    gnu.set_yformat("%L");
    gnu.set_xlabel("Iterations (-)");
    gnu.set_ylabel("Residual (-)");
    auto rl = ToGnuplotActor(s.get_residual_array());
    rl.line_color_black();
    gnu.add(rl);
    gnu.plot();
}

void WriteMatrixInfo(const std::string& name, const MatSCO& mat){
    TextFile f("res.py");
    f.add_line("RES = {");
    f.add_line(tfm::format("    \"mat_name\" : \"%s\",", name));
    f.add_line(tfm::format("    \"num_row\" : %d,", mat.size_i()));
    f.add_line(tfm::format("    \"num_col\" : %d,", mat.size_j()));
    f.add_line(tfm::format("    \"num_nonezero\": %d", mat.non_zeros()));
    f.add_line("}");
    f.write();
}

constexpr int max_iterations = 20000;
constexpr double tolerance = 1e-7;

void SolverTest(const MatSCR& mat){
    auto start = std::chrono::steady_clock::now();

    Arr    x(mat.size_i());
    x.assign(0.0);

    Arr    b(mat.size_i());
    b.assign(1.0);
    Solver solver(max_iterations, tolerance);
    solver.solve(mat, x, b);
    auto end = std::chrono::steady_clock::now();
    plot_residual("./fig/residual", solver);
    const double dt = std::chrono::duration<double, std::milli>(end - start).count();
    std::cout << "D Time = " << dt << "ms" << std::endl;
}

double SolverTimeTest(const MatSCR& mat, int nt, int samples = 1){
    const char* mode = "Serial";
#ifdef OPENMP
    mode = "OpenMP";
    omp_set_dynamic(0);
    omp_set_num_threads(nt);
#pragma omp parallel
    {
#pragma omp single
        nt = omp_get_num_threads();
    }
#endif
    std::vector<double> times;
    const Arr b(mat.size_i(), 1.0);
    // Warm up before collecting repeated measurements.
    for (int i = samples > 1 ? -1 : 0; i < samples; ++i) {
        Arr x(mat.size_i(), 0.0);
        Solver solver(max_iterations, tolerance);
        const auto start = std::chrono::steady_clock::now();
        const int status = solver.solve(mat, x, b);
        const auto elapsed = std::chrono::steady_clock::now() - start;
        if (i >= 0) {
            times.push_back(std::chrono::duration<double, std::milli>(elapsed).count());
        }
        if (i == samples - 1) {
            std::cout << mode << " threads=" << nt
                      << " iterations=" << solver.num_iter() << " residual="
                      << std::setprecision(12) << solver.residual()
                      << " status=" << status;
        }
    }
    std::sort(times.begin(), times.end());
    const double median = times[times.size() / 2];
    std::cout << " median_ms=" << median << std::endl;
    return median;
}



void TimeTestPlot(const MatSCR& mat){
    Gnuplot gnu;
    gnu.set_terminal_png("./fig/timetest");
    gnu.set_grid();
    // gnu.set_xlogscale();
    gnu.set("key left top");
    // gnu.set_yrange(80, 300.0);
    gnu.set_xlabel("Number of Threads (-)");
    gnu.set_ylabel("Parallel Wall Time (ms)");
    std::vector<int> vnt = {1, 2, 4, 8, 16};
    gnu.set_xrange(vnt.front(), vnt.back());
    std::vector<double> vdt;
    for(auto& nt: vnt){
        std::cout << "Run by " << nt << " Threads" << std::endl;
        auto dt = SolverTimeTest(mat, nt);
        vdt.push_back(dt);
    }
    auto a = ToGnuplotActor(vnt, vdt);
    a.command("using 1:2 title \"Wall time\"");
    a.style("with linespoints ps 2");
    a.line_color_black();
    a.line_width(2);
    a.point_type(7);
    gnu.add(a);
    gnu.plot();
}

int main(int argc, char** argv) {
    const bool benchmark = argc == 2 && std::string(argv[1]) == "--benchmark";
    std::cout << "===== Example Jacobi Solver =====" << std::endl;
    for (const auto& name : matrix_names) {
        MatSCO input;
        mm_read_mtx_sparse("./data/" + name, input);
        const MatSCR mat(input);
        std::cout << name << " (" << mat.size_i() << " x " << mat.size_j()
                  << ", nnz=" << input.non_zeros() << ")" << std::endl;
        const auto missing = MissingDiagonalCount(mat);
        if (missing != 0) {
            std::cout << "Skipping Jacobi for " << name << ": " << missing
                      << " missing or zero diagonal entries." << std::endl;
            continue;
        }
        if (benchmark) {
#ifdef OPENMP
            for (int threads : {1, 2, 4, 8, 16, 32}) {
                SolverTimeTest(mat, threads, 7);
            }
#else
            SolverTimeTest(mat, 1, 7);
#endif
        } else {
            WriteMatrixInfo(name, input);
            SolverTest(mat);
#ifdef OPENMP
            TimeTestPlot(mat);
#endif
        }
    }
}
