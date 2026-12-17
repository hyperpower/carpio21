#include "algebra/solver/sor.hpp"
#include "gtest/gtest.h"

namespace {
using namespace carpio;
using Arr = ArrayListV_<double>;
using Indices = ArrayListV_<St>;

TEST(SOR, NaturalOrderWithUnsortedColumns) {
    const MatrixSCR_<double> A(3, 3, 8, Arr{1, 4, -1, 5, 2, 1, -1, 6},
                               Indices{0, 2, 5, 8}, Indices{1, 0, 2, 1, 0, 1, 0, 2});
    const Arr b{6, 9, 19};
    Arr x{2, -1, 1};
    SOR_<double> solver(1, 1e-12, 1.25);
    EXPECT_EQ(solver.solve(A, x, b), 1);
    const double x0 = -0.25 * 2 + 1.25 * (6 + 1) / 4;
    const double x1 = 0.25 + 1.25 * (9 - 2 * x0 + 1) / 5;
    const double x2 = -0.25 + 1.25 * (19 - x1 + x0) / 6;
    EXPECT_DOUBLE_EQ(x[0], x0);
    EXPECT_DOUBLE_EQ(x[1], x1);
    EXPECT_DOUBLE_EQ(x[2], x2);
    EXPECT_EQ(solver.num_iter(), 1);
    ASSERT_EQ(solver.get_residual_array().size(), 1u);
    EXPECT_NEAR(solver.residual(), Nrm2(b - A * x) / Nrm2(b), 1e-13);

    SOR_<double> converging(100, 1e-12, 1.25);
    ASSERT_EQ(converging.solve(A, x, b), 0);
    EXPECT_NEAR(x[0], 1, 1e-10);
    EXPECT_NEAR(x[1], 2, 1e-10);
    EXPECT_NEAR(x[2], 3, 1e-10);
    EXPECT_EQ(converging.get_residual_array().size(), converging.num_iter());
}

TEST(SOR, ZeroRightHandSideAndSolverReuse) {
    const MatrixSCR_<double> A(2, 2, 2, Arr{2, 3}, Indices{0, 1, 2}, Indices{0, 1});
    const Arr b{0, 0};
    Arr x{1, 2};
    SOR_<double> solver(5, 1e-12);
    EXPECT_EQ(solver.solve(A, x, b), 0);
    EXPECT_EQ(solver.num_iter(), 1);
    EXPECT_DOUBLE_EQ(solver.residual(), 0);
    EXPECT_EQ(solver.solve(A, x, b), 0);
    EXPECT_EQ(solver.num_iter(), 0);
    EXPECT_TRUE(solver.get_residual_array().empty());
}
}
