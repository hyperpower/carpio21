#ifndef _SOLVER_SOR_HPP_
#define _SOLVER_SOR_HPP_

#include "algebra/algebra_define.hpp"
#include "algebra/array/array_list.hpp"
#include "algebra/matrix/matrix_scr.hpp"
#include "algebra/blas/blas_1.hpp"
#include "solver_define.hpp"

#include <list>
#include <vector>

namespace carpio{

template<class VALUE>
class SOR_: public Solver_<VALUE> {
public:
    typedef VALUE Vt;
    typedef MatrixSCR_<Vt> Mat;
    typedef ArrayListV_<Vt> Arr;
    typedef std::list<double> Listr;
protected:
    Vt _omega;
public:
    SOR_(int max_iter = 100, Vt tol = 1e-3, Vt omega = 1.0) :
            Solver_<VALUE>(max_iter, tol) {
        _omega = omega;
    }

    int solve(const Mat &A, // A  The matrix
            Arr &x,          // x
            const Arr& b    // b
            ) override {
        this->_init();
        return this->_solve(A, x, b);
    }

    int _solve(const Mat& A, Arr& x, const Arr& b) {
        const St n = A.size_i();
        ASSERT(A.size_j() == n && b.size() == n && x.size() == n);
        std::vector<RowInfo> rows(n);
        // Residual and upper-triangular sums are needed at different stages.
        Arr work(n, Vt{});
        Vt normb{};
        Vt resid{};
        int iterations = 0;
        bool converged = false;

#pragma omp parallel
        {
            MultiplyAdd(-1, A, x, 1, b, work);
            Nrm2(b, normb);
            Nrm2(work, resid);
            #pragma omp single
            {
                if (normb == Vt{}) {
                    normb = Vt{1};
                }
                resid /= normb;
                converged = resid <= this->_tol;
            }

            if (!converged) {
                _prepare_rows(A, rows);
                for (int iter = 1; iter <= this->_max_iter; ++iter) {
                    _sweep(A, rows, x, b, work);
                    MultiplyAdd(-1, A, x, 1, b, work);
                    Nrm2(work, resid);
                    #pragma omp single
                    {
                        resid /= normb;
                        this->_lresid.push_back(resid);
                        iterations = iter;
                        converged = resid <= this->_tol;
                    }
                    if (converged) {
                        break;
                    }
                }
            }
        }

        this->_residual = resid;
        this->_num_iter = iterations;
        return converged ? 0 : 1;
    }

private:
    struct RowInfo {
        St lower_end;
        St upper_begin;
        Vt weight;
    };

    void _prepare_rows(const Mat& A, std::vector<RowInfo>& rows) const {
        const auto count = static_cast<ptrdiff_t>(A.size_i());
        #pragma omp for schedule(static)
        for (ptrdiff_t i = 0; i < count; ++i) {
            const St row = static_cast<St>(i);
            const St begin = A.row_ptr(row);
            const St end = A.row_ptr(row + 1);
            // Bound each triangle without requiring sorted column indices.
            St lower_end = begin;
            St upper_begin = end;
            Vt diagonal = Vt{1};
            for (St k = begin; k < end; ++k) {
                const St col = A.col_ind(k);
                if (col < row) {
                    lower_end = k + 1;
                } else if (col > row) {
                    if (upper_begin == end) {
                        upper_begin = k;
                    }
                } else {
                    diagonal = A.val(k);
                }
            }
            rows[row] = {lower_end, upper_begin, _omega / diagonal};
        }
    }

    void _sweep(const Mat& A, const std::vector<RowInfo>& rows,
                Arr& x, const Arr& b, Arr& upper) const {
        const auto count = static_cast<ptrdiff_t>(A.size_i());
        // Finish all reads of the previous iterate before overwriting x.
        #pragma omp for schedule(static)
        for (ptrdiff_t i = 0; i < count; ++i) {
            const St row = static_cast<St>(i);
            Vt sum{};
            for (St k = rows[row].upper_begin; k < A.row_ptr(row + 1); ++k) {
                const St col = A.col_ind(k);
                if (col > row) {
                    sum += A.val(k) * x[col];
                }
            }
            upper[row] = sum;
        }

        // The lower triangle uses already updated entries in natural row order.
        #pragma omp single
        {
            for (St row = 0; row < A.size_i(); ++row) {
                Vt lower{};
                for (St k = A.row_ptr(row); k < rows[row].lower_end; ++k) {
                    const St col = A.col_ind(k);
                    if (col < row) {
                        lower += A.val(k) * x[col];
                    }
                }
                x[row] = (1 - _omega) * x[row]
                       + rows[row].weight * (b[row] - lower - upper[row]);
            }
        }
    }
};




}

#endif
