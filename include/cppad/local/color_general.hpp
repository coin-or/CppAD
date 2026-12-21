# ifndef CPPAD_LOCAL_COLOR_GENERAL_HPP
# define CPPAD_LOCAL_COLOR_GENERAL_HPP
// SPDX-License-Identifier: EPL-2.0 OR GPL-2.0-or-later
// SPDX-FileCopyrightText: Bradley M. Bell <bradbell@seanet.com>
// SPDX-FileContributor: 2003-26 Bradley M. Bell
// ----------------------------------------------------------------------------

# include <cppad/configure.hpp>
# include <cppad/local/cppad_colpack.hpp>
/*
{xrst_begin color_general_cppad dev}

CppAD's Coloring Algorithm for a General Sparse Matrix
######################################################

Purpose
*******
Determine which rows of a general sparse matrix can be computed
at the same time.

Syntax
******
::

    color_general_cppad(pattern, row, col, color)

Prototype
*********
{xrst_literal ,
    BEGIN_COLOR_GENERAL_CPPAD, END_COLOR_GENERAL_CPPAD
}

SizeVector
**********
is a :ref:`SimpleVector-name` class with elements of type size_t.

SetVector
*********
is a :ref:`SetVector-name` class.

pattern
*******
Is a representation of the sparsity pattern for the matrix.

m
*
We use m for the number of sets in the pattern
which is also the number or rows in the matrix.

row, col
********
row (col) is a vector specifying which row (column) indices to compute.
These two vectors must have the same size.
For each valid index k, the pair (row[k], col[k])
must be present in the sparsity pattern.
It may be that some entries in the sparsity pattern do not need to be computed;
i.e, do not appear in the set of (row[k], col[k]) entries.

color
*****
is a vector with size m.
The input value of its elements does not matter.

Upon return, it is a coloring for the rows of the sparse matrix.
If color[i] == m, then there is no index k for which row[k] == i.
Otherwise color[i] < m.

#.  Let JP(i) = {j : (i, j) is in the sparsity pattern}.

#.  Let JN(i) = {col[k] : row[k]==i for some k}

#.  If i1 != i2 and color[i1] == color[i2],
    then JN(i1) intersect JP(i2) is empty.


This routine tries to minimize, with respect to the choice of colors,
the maximum, with respect to k, of color[ row[k] ].
{xrst_end color_general_cppad}
*/
namespace CppAD { namespace local { // BEGIN_CPPAD_LOCAL_NAMESPACE
// BEGIN_COLOR_GENERAL_CPPAD
template <class SetVector, class SizeVector>
void color_general_cppad(
    const SetVector&        pattern ,
    const SizeVector&       row     ,
    const SizeVector&       col     ,
    CppAD::vector<size_t>&  color   )
{
    size_t m = pattern.n_set();
    CPPAD_ASSERT_UNKNOWN( col.size() == row.size() );
    CPPAD_ASSERT_UNKNOWN( color.size() == m  );
    // END_COLOR_GENERAL_CPPAD
    //
    size_t K = row.size();
    size_t n = pattern.end();
    //
    // We define the set of rows, columns, and pairs that are needed
    // by the set ( row[k], col[k] ) for k = 0, ... , K-1.

    // row_need
    CppAD::vector<bool> row_need(m);
    for(size_t i = 0; i < m; i++)
            row_need[i] = false;

    // row_need, c2r_need, r2c_need
    SetVector c2r_need, r2c_need;
    c2r_need.resize(n, m);
    r2c_need.resize(m, n);
    for(size_t k = 0;  k < K; k++)
    {   CPPAD_ASSERT_KNOWN( pattern.is_element(row[k], col[k]) ,
            "color_general_cppad: requesting value for a matrix element\n"
            "that is not in the matrice's sparsity pattern.\n"
            "Such a value must be zero."
        );
        row_need[ row[k] ] = true;
        c2r_need.post_element(col[k], row[k]);
        r2c_need.post_element(row[k], col[k]);
    }
    // process posts
    for(size_t j = 0; j < n; ++j)
        c2r_need.process_post(j);
    for(size_t i = 0; i < m; ++i)
        r2c_need.process_post(i);
    //
    // in_P_not_need
    // (column, row) pairs that are in P and not needed
    SetVector in_P_not_need;
    in_P_not_need.resize(n, m);
    for(size_t i = 0; i < m; i++)
    {   typename SetVector::const_iterator pattern_itr(pattern, i);
        size_t j = *pattern_itr;
        while( j != pattern.end() )
        {   if( ! c2r_need.is_element(j , i) )
                in_P_not_need.post_element(j, i);
            j = *(++pattern_itr);
        }
    }
    // process posts
    for(size_t j = 0; j < n; ++j)
        in_P_not_need.process_post(j);

    // initial coloring
    color.resize(m);
    size_t ell = 0;
    for(size_t i = 0; i < m; i++)
    {   if( row_need[i] )
            color[i] = ell++;
        else
            color[i] = m;
    }
    /*
    See GreedyPartialD2Coloring Algorithm Section 3.6.2 of
    Graph Coloring in Optimization Revisited by
    Assefaw Gebremedhin, Fredrik Maane, Alex Pothen

    The algorithm above was modified (by Brad Bell) to take advantage of the
    fact that only the entries (subset of the sparsity pattern) specified by
    row and col need to be computed.
    */
    CppAD::vector<bool> forbidden(m);
    for(size_t i = 1; i < m; i++) // for each row that appears
    if( color[i] < m )
    {
        // initial all colors as ok for this row
        // (value of forbidden for ell > initial color[i] does not matter)
        for(ell = 0; ell <= color[i]; ell++)
            forbidden[ell] = false;

        // -----------------------------------------------------
        // Forbid colors for which this row would destroy results:
        //
        // for each column that is non-zero for this row
        typename SetVector::const_iterator pattern_itr(pattern, i);
        size_t j = *pattern_itr;
        while( j != pattern.end() )
        {   // for each row that row that needs this column
            typename SetVector::const_iterator itr(c2r_need, j);
            size_t r = *itr;
            while( r != c2r_need.end() )
            {   // if this is not the same row, forbid its color
                if( (r < i) && (color[r] < m) ) {
                    //
                    // j in JP(i) and j in JN(r)
                    forbidden[ color[r] ] = true;
                }
                r = *(++itr);
            }
            j = *(++pattern_itr);
        }
        // -----------------------------------------------------
        // Forbid colors that destroy results needed for this row.
        //
        // If j in JN(i) and j in JN(r) where r < i, then j in JP(i) and
        //  forbidden[ color[r] ] = true
        typename SetVector::const_iterator r2c_itr(r2c_need, i);
        j = *r2c_itr;                // j in JN(i)
        while( j != r2c_need.end() )
        {   // For each row that is non-zero for this column
            // (the appear rows have already been checked above).
            typename SetVector::const_iterator itr(in_P_not_need, j);
            size_t r = *itr;        // j in JP(r) not in JN(r)
            while( r != in_P_not_need.end() )
            {   // if this is not the same row, forbid its color
                if( (r < i) && (color[r] < m) ) {
                    //
                    // j in JN(i) and j in JP(r) and j not in JN(r)
                    // Note that if j in JN(r) this is already true
                    forbidden[ color[r] ] = true;
                }
                r = *(++itr);
            }
            j = *(++r2c_itr);
        }
        // pick the color with smallest index
        ell = 0;
        while( forbidden[ell] )
        {   ell++;
            CPPAD_ASSERT_UNKNOWN( ell <= color[i] );
        }
        color[i] = ell;
    }
    return;
}

# if CPPAD_HAS_COLPACK
/*!
Colpack version of determining which rows of a sparse matrix
can be computed together.

\copydetails color_general
*/
template <class SetVector, class SizeVector>
void color_general_colpack(
    const SetVector&        pattern ,
    const SizeVector&       row     ,
    const SizeVector&       col     ,
    CppAD::vector<size_t>&  color   )
{
    size_t m = pattern.n_set();
    size_t n = pattern.end();

    // Determine number of non-zero entries in each row
    CppAD::vector<size_t> n_nonzero(m);
    size_t n_nonzero_total = 0;
    for(size_t i = 0; i < m; i++)
    {   n_nonzero[i] = 0;
        typename SetVector::const_iterator pattern_itr(pattern, i);
        size_t j = *pattern_itr;
        while( j != pattern.end() )
        {   n_nonzero[i]++;
            j = *(++pattern_itr);
        }
        n_nonzero_total += n_nonzero[i];
    }

    // Allocate memory and fill in Adolc sparsity pattern
    CppAD::vector<unsigned int*> adolc_pattern(m);
    CppAD::vector<unsigned int>  adolc_memory(m + n_nonzero_total);
    size_t i_memory = 0;
    for(size_t i = 0; i < m; i++)
    {   adolc_pattern[i]    = adolc_memory.data() + i_memory;
        CPPAD_ASSERT_KNOWN(
            std::numeric_limits<unsigned int>::max() >= n_nonzero[i],
            "Matrix is too large for colpack"
        );
        adolc_pattern[i][0] = static_cast<unsigned int>( n_nonzero[i] );
        typename SetVector::const_iterator pattern_itr(pattern, i);
        size_t j = *pattern_itr;
        size_t k = 1;
        while(j != pattern.end() )
        {
            CPPAD_ASSERT_KNOWN(
                std::numeric_limits<unsigned int>::max() >= j,
                "Matrix is too large for colpack"
            );
            adolc_pattern[i][k++] = static_cast<unsigned int>( j );
            j = *(++pattern_itr);
        }
        CPPAD_ASSERT_UNKNOWN( k == 1 + n_nonzero[i] );
        i_memory += k;
    }
    CPPAD_ASSERT_UNKNOWN( i_memory == m + n_nonzero_total );

    // Must use an external routine for this part of the calculation because
    // ColPack/ColPackHeaders.h has as 'using namespace std' at global level.
    cppad_colpack_general(color, m, n, adolc_pattern);

    return;
}
# endif // CPPAD_HAS_COLPACK

} } // END_CPPAD_LOCAL_NAMESPACE
# endif
