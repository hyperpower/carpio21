#include <iostream>
#include <algorithm>
#include <array>
#include <string>
#include <thread>
#include <sstream>
#include <chrono>
#include <stdexcept>
#include <vector>
#ifdef OPENMP
#include <omp.h>
#endif
#include "algebra/algebra.hpp"
#include "io/gnuplot.hpp"

using namespace carpio;


int ThreadPrint(int nt){
    omp_set_num_threads(nt);
    std::cout << "Set " << nt << " Thread" << std::endl;
    #pragma omp parallel
    {
      std::stringstream ss;
      ss << std::this_thread::get_id();
      int tid = omp_get_thread_num();
      std::cout << "std::this_thread::get_id() = " << ss.str() << std::endl;
      std::cout << "omp_get_thread_num()       = " << tid << std::endl;
    }
    return 0;
}

double ArrayOp(int nt, St na){
    const ArrayListV_<double> a(na, 2.0), b(na, 1.0);
    ArrayListV_<double> c(na, 0.0), tmp(na, 0.0);
    std::array<double, 3> samples{};
    // Warm up once, then time only the five BLAS operations and their parallel region.
    for (int run = -1; run < static_cast<int>(samples.size()); ++run) {
        int actual_threads = 0;
        const auto start = std::chrono::steady_clock::now();
#pragma omp parallel num_threads(nt)
        {
#pragma omp master
            {
                actual_threads = omp_get_num_threads();
            }
            Add(na, a.data(), b.data(), c.data());
            Multiply(na, a.data(), b.data(), tmp.data());
            MinusEqual(na, c.data(), tmp.data());
            Multiply(na, a.data(), 5.0, tmp.data());
            AddEqual(na, c.data(), tmp.data());
        }
        const auto elapsed = std::chrono::steady_clock::now() - start;
        if (actual_threads != nt) {
            throw std::runtime_error("Unexpected OpenMP thread count");
        }
        if (run >= 0) {
            samples[run] = std::chrono::duration<double, std::milli>(elapsed).count();
        }
    }
    for (St i = 0; i < na; ++i) {
        if (c[i] != 11.0) {
            throw std::runtime_error("Incorrect array result at index " + std::to_string(i));
        }
    }
    std::cout << "Num of threads = " << nt;
    std::cout << " Size = " << na;
    std::sort(samples.begin(), samples.end());
    const double elapsed_ms = samples[samples.size() / 2];
    if (elapsed_ms <= 0.0) {
        throw std::runtime_error("Array timing below clock resolution");
    }
    std::cout << " Median time = " << elapsed_ms << "ms" << std::endl;
    return elapsed_ms;
}

void ArrayOpPlot(){
    const std::vector<St> sizes = {
        10'000, 100'000, 500'000, 1'000'000, 2'000'000,
        3'000'000, 4'000'000, 5'000'000, 10'000'000, 50'000'000
    };
    Gnuplot time_plot, speedup_plot;
    time_plot.set_terminal_png("./fig/arrayop_time");
    speedup_plot.set_terminal_png("./fig/arrayop_speedup");
    for (auto* plot : {&time_plot, &speedup_plot}) {
        plot->set_grid();
        plot->set("key inside left top vertical");
        plot->set_xlabel("Array Size (-)");
        plot->set_xlogscale();
        plot->set("xtics ('10k' 10000, '100k' 100000, '500k' 500000, '1M' 1000000, "
                  "'2M' 2000000, '3M' 3000000, '' 4000000, '5M' 5000000, '10M' 10000000, '50M' 50000000)");
        plot->set_xrange(8000, 65'000'000);
    }
    time_plot.set_ylabel("Wall Time (ms)");
    time_plot.set_ylogscale();
    speedup_plot.set_ylabel("Speedup (-)");
    speedup_plot.set("yrange [0:*]");

    omp_set_dynamic(0);
    std::vector<double> baseline(sizes.size());
    for (int nt : {1, 2, 4, 6, 8}) {
        std::vector<double> times(sizes.size()), speedups(sizes.size());
        for (St i = 0; i < sizes.size(); ++i) {
            times[i] = ArrayOp(nt, sizes[i]);
            if (nt == 1) {
                baseline[i] = times[i];
            }
            speedups[i] = baseline[i] / times[i];
        }
        const auto title = "using 1:2 title '" + std::to_string(nt)
                         + (nt == 1 ? " thread'" : " threads'");
        const auto style = "with linespoints ps 1.5 lw 2";
        time_plot.add(ToGnuplotActor(sizes, times, title, style));
        speedup_plot.add(ToGnuplotActor(sizes, speedups, title, style));
    }
    time_plot.plot();
    speedup_plot.plot();
}

void ArrayBlockPlot() {
    constexpr St n = 10'000'000;
    constexpr int threads = 8;
    constexpr St per_thread = n / threads;
    static_assert(n % threads == 0);
    omp_set_dynamic(0);
    const double baseline = ArrayOp(threads, n);
    const ArrayListV_<double> a(n, 2.0), b(n, 1.0);
    ArrayListV_<double> c(n, 0.0), tmp(n, 0.0);
    std::vector<St> blocks;
    std::vector<double> times;
    for (St block = 4096; block <= 1'048'576; block *= 2) {
        std::fill_n(c.data(), n, 0.0);
        std::array<double, 3> samples{};
        for (int run = -1; run < static_cast<int>(samples.size()); ++run) {
            int actual_threads = 0;
            const auto start = std::chrono::steady_clock::now();
#pragma omp parallel num_threads(threads)
            {
                const St first = omp_get_thread_num() * per_thread;
                const St last = first + per_thread;
#pragma omp master
                {
                    actual_threads = omp_get_num_threads();
                }
                // Each thread completes all five passes on its own block.
                for (St begin = first; begin < last; begin += block) {
                    const St end = std::min(begin + block, last);
                    for (St i = begin; i < end; ++i) c[i] = a[i] + b[i];
                    for (St i = begin; i < end; ++i) tmp[i] = a[i] * b[i];
                    for (St i = begin; i < end; ++i) c[i] -= tmp[i];
                    for (St i = begin; i < end; ++i) tmp[i] = 5.0 * a[i];
                    for (St i = begin; i < end; ++i) c[i] += tmp[i];
                }
            }
            const auto elapsed = std::chrono::steady_clock::now() - start;
            if (actual_threads != threads) {
                throw std::runtime_error("Unexpected OpenMP thread count");
            }
            if (run >= 0) {
                samples[run] = std::chrono::duration<double, std::milli>(elapsed).count();
            }
        }
        for (St i = 0; i < n; ++i) {
            if (c[i] != 11.0) {
                throw std::runtime_error("Incorrect blocked result at index " + std::to_string(i));
            }
        }
        std::sort(samples.begin(), samples.end());
        blocks.push_back(block);
        times.push_back(samples[samples.size() / 2]);
        std::cout << "Block size = " << block << " Median time = "
                  << times.back() << "ms" << std::endl;
    }

    Gnuplot plot;
    plot.set_terminal_png("./fig/arrayop_block");
    plot.set_grid();
    plot.set("key inside left top vertical");
    plot.set_xlabel("Block Size (elements)");
    plot.set_ylabel("Wall Time (ms)");
    plot.set_xlogscale(2);
    plot.set_xrange(3500, 1'250'000);
    plot.set("xtics ('4K' 4096, '8K' 8192, '16K' 16384, '32K' 32768, '64K' 65536, "
             "'128K' 131072, '256K' 262144, '512K' 524288, '1024K' 1048576)");
    plot.set_yrange(0, 1.3 * std::max(baseline, *std::max_element(times.begin(), times.end())));
    plot.add(ToGnuplotActor(blocks, times, "using 1:2 title 'Blocked (8 threads)'",
                            "with linespoints pt 7 ps 1.3 lw 2"));
    plot.add(ToGnuplotActor(blocks, std::vector<double>(blocks.size(), baseline),
                            "using 1:2 title 'Unblocked BLAS (8 threads)'",
                            "with lines dt 2 lw 2"));
    plot.plot();
}

int main(int argc, char** argv) {
    if (argc == 2 && std::string(argv[1]) == "--blocking") {
        ArrayBlockPlot();
        return 0;
    }
    ThreadPrint(3);
    ArrayOpPlot();
    ArrayBlockPlot();
}
