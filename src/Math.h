//**************************************************************************************************
// File   : Math.h
// Author : Cody Melvin
// Date   : 2026/09/01
// Brief  : Public interface of variety of math utilities
//*************************************************************************************************

#ifndef MATH_H
#define MATH_H

#include "Quaternion.h"

#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <fastgltf/math.hpp>

#include <cmath>
#include <format>

// global constant epsilon value
constexpr double epsilon = std::numeric_limits<double>::epsilon();

// float clamp function
inline float Clamp( float x, float min, float max )
{
    return std::max( std::min( x, max ), min );
}

// Gets affine inverse of matrix
// TODO: replace with glm equivalent
inline glm::mat4 AffineInverse(glm::mat4 M)
{
    glm::mat3 inverse( M );
    inverse = glm::inverse(inverse);

    glm::mat4 result(inverse);
    result[3][3] = 1;

    glm::vec3 invTranslate = -M[3];
    result = glm::translate( result, invTranslate );

    return result;
}

// Lerp function for glm vectors
// Templatized to accept all vector variants
template< glm::length_t L, typename T, glm::qualifier Q >
inline glm::vec< L, T, Q > Lerp( glm::vec< L, T, Q > v1, glm::vec< L, T, Q > v2, float alpha )
{
    return ( ( 1 - alpha ) * v1 ) + ( alpha * v2 );
}

// Perform spherical lerp on quaternion
inline Quat SphericalLerp( Quat q1, Quat q2, float alpha )
{
    q1.Normalize();
    q2.Normalize();

    float dot = glm::dot( q1.d, q2.d );
    // Force shortest path
    if ( dot < 0 )
    {
        q2 = -q2;
        dot = -dot;
    }

    dot = Clamp( dot, -1, 1 );
    // Nearly identical rotations can be lerped
    if ( dot > 0.9995 )
        return Normalize( q1 * ( 1 - alpha ) + q2 * alpha );

    float theta = std::acos(dot);
    float sinTheta = std::sin(theta);

    return q1 * ( std::sin( ( 1 - alpha ) * theta ) / sinTheta ) + 
           q2 * ( std::sin( alpha * theta ) / sinTheta );
}

class LinearSystemSolver
{
    private:
        using Row = std::vector<double>;

    public:
        LinearSystemSolver( size_t rows )
        : m_matrix()
        , m_unknowns()
        , m_isSolved(false)
        , m_rowsAdded(0)
        , ROWS(rows)
        , COLUMNS(rows + 1)
        { 
            assert( rows > 0 && "Non-zero number of rows is required" );
            m_unknowns.resize( ROWS, 0 );
            m_matrix.resize( ROWS, Row( COLUMNS, 0 ) );
        }

        LinearSystemSolver& AddRow( const std::vector<double>& row )
        {
            assert( row.size() == COLUMNS && "Improper row size added" );
            if( m_rowsAdded >= ROWS || m_isSolved )
                return *this;

            m_matrix[m_rowsAdded++] = row;
            m_isSolved = false;
            return *this;
        }

        void Clear()
        {
            m_isSolved = false;
            m_rowsAdded = false;
            std::fill( m_unknowns.begin(), m_unknowns.end(), 0 );
            std::fill( m_matrix.begin(), m_matrix.end(), Row( COLUMNS, 0 ) );
        }

        bool Solve()
        {
            const auto originalMatrix = m_matrix;
            if (m_isSolved)
                return true;

            if ( m_rowsAdded != ROWS )
                return false;

            if ( !PartialPivot() )
                return false;
            if ( !EliminatePivots() )
                return false;

            m_isSolved = true;
            for ( size_t i = 0; i < ROWS; ++i )
                m_unknowns[i] = m_matrix[i].back();

            return true;
        }

        bool IsSolved() const { return m_isSolved; }

        const std::vector<double>& GetUnknowns() const
        {
            assert( m_isSolved && "Attempted to get unknowns without solution" );
            return m_unknowns;
        }

        std::string RowToString( size_t row ) const
        {
            assert( row < ROWS && "Row index out of bounds");

            std::string str;
            const Row& r = m_matrix[row];
            for( size_t i = 0; i < COLUMNS; ++i )
            {
                str += std::format( "{}, ", r[i] );
            }

            return str;
        }

    private:

        void SwapRows( size_t row1, size_t row2 )
        {
            std::swap( m_matrix[row1], m_matrix[row2] );
        }

        void SubRows( size_t from, size_t to, double scalar )
        {
            Row& source = m_matrix[from];
            Row& destination = m_matrix[to];

            for( size_t i = 0; i < COLUMNS; ++i )
                destination[i] -= source[i] * scalar;
        }

        void ScaleRow( size_t row, double scalar )
        {
            Row& source = m_matrix[row];

            for( size_t i = 0; i < COLUMNS; ++i )
                source[i] *= scalar;
        }

        size_t FindPivot( size_t column, size_t& pivot )
        {
            pivot = column;
            for( size_t i = column + 1; i < ROWS; ++i )
            {
                if ( std::abs( m_matrix[i][column] ) > std::abs( m_matrix[pivot][column] ) )
                    pivot = i;
            }
            return std::abs( m_matrix[pivot][column] ) > epsilon;
        }

        bool PartialPivot()
        {
            for ( size_t i = 0; i < ROWS; ++i )
            {
                // Get pivot row and swap it with the first row
                size_t pivot;
                if ( !FindPivot( i, pivot ) )
                    return false;

                if ( pivot != i )
                    SwapRows( pivot, i );

                // Scale row 1 such that it's leading term is 1
                ScaleRow( i, 1. / m_matrix[i][i] );
                // Force a value of 1 to avoid rounding discrepancies
                //m_matrix[i][i] = 1.;

                // Use first row to eliminate first element of each other row
                for ( size_t j = i + 1; j < ROWS; ++j )
                {
                    if ( std::abs( m_matrix[j][i] ) > epsilon )
                        SubRows( i, j, m_matrix[j][i] );
                }
            }

            return true;
        }

        bool EliminatePivots()
        {
            for ( size_t i = ROWS ; i-- > 0; )
            {
                for ( size_t j = i; j-- > 0; )
                {
                    if ( std::abs( m_matrix[j][i] ) <= epsilon )
                        continue;
                    SubRows( i, j, m_matrix[j][i] );
                }
            }

            return true;
        }

        std::vector<Row> m_matrix;
        std::vector<double> m_unknowns;
        size_t m_rowsAdded;
        bool m_isSolved;
        const size_t ROWS;
        const size_t COLUMNS;
};

#endif
