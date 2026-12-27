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
#include <array>
#include <format>
                #include <print>

// global constant epsilon value
constexpr float epsilon = std::numeric_limits<float>::epsilon();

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

template < size_t ROWS, size_t COLUMNS >
class LinearSystemSolver
{
    public:
        LinearSystemSolver()
        : m_matrix()
        , m_unknowns()
        , m_isSolved(false)
        , m_rowsAdded(0)
        { m_unknowns.fill(0); }

        ~LinearSystemSolver() = default;

        LinearSystemSolver< ROWS, COLUMNS >& AddRow( std::array< float, COLUMNS > row )
        {
            if( m_rowsAdded >= ROWS )
                return *this;

            m_matrix[m_rowsAdded++] = row;
            return *this;
        }

        void Solve()
        {
            PartialPivot();
        }

        bool IsSolved() { return m_isSolved; }

        std::array< float, ROWS > GetUnknowns()
        {
            if(!m_isSolved)
                Solve();

            return m_unknowns;
        }

        std::string RowToString( size_t row )
        {
            std::string str;
            Row r = m_matrix[row];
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

        void AddRowScaled( size_t from, size_t to, float scalar )
        {
            Row& source = m_matrix[from];
            Row& destination = m_matrix[to];

            for( size_t i = 0; i < COLUMNS; ++i )
                destination[i] += source[i] * scalar;
        }

        void SubRow( size_t from, size_t to )
        {
            Row& source = m_matrix[from];
            Row& destination = m_matrix[to];

            for( size_t i = 0; i < COLUMNS; ++i )
                destination[i] -= source[i];
        }

        void SubRowScaled( size_t from, size_t to, float scalar )
        {
            Row& source = m_matrix[from];
            Row& destination = m_matrix[to];

            for( size_t i = 0; i < COLUMNS; ++i )
                destination[i] -= source[i] * scalar;
        }

        void ScaleRow( size_t row, float scalar )
        {
            Row& source = m_matrix[row];

            for( size_t i = 0; i < COLUMNS; ++i )
                source[i] *= scalar;
        }

        size_t FindPivot( size_t column )
        {
            size_t pivot = column;
            for( size_t i = column + 1; i < ROWS; ++i )
            {
                if ( std::abs( m_matrix[i][column] ) > std::abs( m_matrix[pivot][column] ) )
                    pivot = i;
            }
             return pivot;
        }

        void PartialPivot()
        {
            for ( size_t i = 0; i < ROWS; ++i )
            {
                // Get pivot row and swap it with the first row
                size_t pivot = FindPivot(i);
                if ( pivot != i )
                    SwapRows( pivot, i );

                // Scale row 1 such that it's leading term is 1
                ScaleRow( i, 1.f / m_matrix[i][i] );

                // Use first row to eliminate first element of each other row
                for ( int j = i + 1; j < ROWS; ++j )
                {
                    if ( std::abs( m_matrix[j][i] ) > epsilon )
                        SubRowScaled( i, j, m_matrix[j][i] );
                }
                //std::println( "{}", RowToString(0) );
                //std::println( "{}", RowToString(1) );
                //std::println( "{}", RowToString(2) );
                //std::println();
            }
        }

        using Row = std::array< float, COLUMNS >;
        std::array< Row, ROWS > m_matrix;
        std::array< float, ROWS > m_unknowns;
        size_t m_rowsAdded;
        bool m_isSolved;
};

#endif
