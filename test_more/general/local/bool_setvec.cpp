// SPDX-License-Identifier: EPL-2.0 OR GPL-2.0-or-later
// SPDX-FileCopyrightText: Bradley M. Bell <bradbell@seanet.com>
// SPDX-FileContributor: 2026 Enrico Bertolazzi
// SPDX-FileContributor: 2026 Bradley M. Bell
// ----------------------------------------------------------------------------
#include <cppad/cppad.hpp>
//
// See issue/267
bool bool_setvec(void)
{   // AD
    using CppAD::AD;
    //
    // ok, n
    bool   ok = true;
    size_t n  = 65;
    //
    // ax
    CPPAD_TESTVECTOR( AD<double> ) ax(n), ay(1);
    for(size_t j = 0; j < n; ++j) {
        ax[j] = 1.0;
    }
    CppAD::Independent(ax);
    //
    // ay
    ay[0] = 0.0;
    for(size_t j = 0; j < n; ++j) {
        ay[0] += ax[j] * ax[j];
    }
    //
    // f
    CppAD::ADFun<double> f(ax, ay);
    //
    // pattern
    CppAD::sparse_rc< CPPAD_TESTVECTOR(size_t) > identity(n, n, n), pattern;
    for(size_t k = 0; k < n; ++k) {
        identity.set(k, k, k);
    }
    bool transpose     = false;
    bool dependency    = false;
    bool internal_bool = true;
    f.for_jac_sparsity(
        identity, transpose, dependency, internal_bool, pattern
    );
    //
    // ok
    ok =  pattern.nnz() == n;
    return ok;
}
