//**************************************************************************************************
// File   : Spline.cpp
// Author : Cody Melvin
// Date   : 2026/12/27
// Brief  : Implementation of spline object
//*************************************************************************************************

#include "Spline.h"
#include "Common.h"
#include <algorithm>
#include <stdexcept>

Spline::Spline()
    : m_points()
    , m_isSolved(false)
    , m_segments()
    , m_lengths()
{ }

glm::vec3 Spline::Interpolate( float t )
{
    if ( m_points.empty() )
        return {};

    if ( m_points.size() == 1 )
        return m_points.front();

    if (!m_isSolved)
        Solve();

    t = std::clamp( t, 0.f, 1.f );
    double u = static_cast<double>(t) *  m_lengths.back();

    if ( u >= m_lengths.back() )
        return m_points.back();

    const auto it = std::upper_bound( m_lengths.begin(), m_lengths.end(), u);
    const size_t pi = std::distance( m_lengths.begin(), it ) - 1;
    u -= m_lengths[pi];
    const Segment& s = m_segments[pi];

    return glm::vec3( s.a * u * u * u + s.b * u * u + s.c * u + s.d );
}

void Spline::Solve()
{
    assert( m_points.size() >= 2 && "At least 2 m_points are required" );

    size_t rowsize = 4 * ( m_points.size() - 1 ); 
    std::vector<double> arr = std::vector<double>( rowsize + 1, 0. );
    LinearSystemSolver solverx = LinearSystemSolver(rowsize);
    LinearSystemSolver solvery = LinearSystemSolver(rowsize);
    LinearSystemSolver solverz = LinearSystemSolver(rowsize);
    m_lengths = std::vector( m_points.size(), 0. );

    for ( size_t i = 1; i < m_points.size(); ++i )
    {
        const double dist = glm::length( m_points[i] - m_points[i-1] );
        assert( dist > epsilon && "Consecutive points are not distinct" );

        m_lengths[i] = m_lengths[i-1] + dist;
    }

    for ( size_t i = 0; i < m_points.size() - 1; ++i )
    {
        const size_t offset = i*4;
        arr[offset+3] = 1.;

        arr.back() = m_points[i].x;
        solverx.AddRow(arr);
        arr.back() = m_points[i].y;
        solvery.AddRow(arr);
        arr.back() = m_points[i].z;
        solverz.AddRow(arr);

        std::fill( arr.begin(), arr.end(), 0. );
        const double h = m_lengths[i + 1] - m_lengths[i];

        arr[offset]   = h*h*h;
        arr[offset+1] = h*h;
        arr[offset+2] = h;
        arr[offset+3] = 1.;

        arr.back() = m_points[i+1].x;
        solverx.AddRow(arr);
        arr.back() = m_points[i+1].y;
        solvery.AddRow(arr);
        arr.back() = m_points[i+1].z;
        solverz.AddRow(arr);
        std::fill( arr.begin(), arr.end(), 0. );
    }

    for ( size_t i = 0; i < m_points.size() - 2; ++i )
    {
        const size_t offset = i*4;
        const double h = m_lengths[i + 1] - m_lengths[i];

        arr[offset]   = 3 * h * h;
        arr[offset+1] = 2 * h;
        arr[offset+2] = 1;
        arr[offset+6] = -1;
        solverx.AddRow(arr);
        solvery.AddRow(arr);
        solverz.AddRow(arr);

        std::fill( arr.begin(), arr.end(), 0. );
        arr[offset]   = 6 * h;
        arr[offset+1] = 2;
        arr[offset+5] = -2;
        solverx.AddRow(arr);
        solvery.AddRow(arr);
        solverz.AddRow(arr);

        std::fill( arr.begin(), arr.end(), 0. );
    }

    arr[1] = 2;
    solverx.AddRow(arr);
    solvery.AddRow(arr);
    solverz.AddRow(arr);

    std::fill( arr.begin(), arr.end(), 0. );
    arr[rowsize-4] = 6 * ( m_lengths.back() - m_lengths[ m_lengths.size() - 2 ] );
    arr[rowsize-3] = 2;
    solverx.AddRow(arr);
    solvery.AddRow(arr);
    solverz.AddRow(arr);

    bool check = solverx.Solve() && solvery.Solve() && solverz.Solve(); 
    assert( check && "Failed to solve systems" );

    auto xs = solverx.GetUnknowns();
    auto ys = solvery.GetUnknowns();
    auto zs = solverz.GetUnknowns();

    m_segments.clear();
    m_segments.reserve( xs.size() / 4 );
    for ( size_t i = 0; i < xs.size() ; i += 4 )
    {
        Spline::Segment ss;
        ss.a = glm::dvec3{ xs[i], ys[i], zs[i]  };
        ss.b = glm::dvec3{ xs[i+1], ys[i+1], zs[i+1]  };
        ss.c = glm::dvec3{ xs[i+2], ys[i+2], zs[i+2]  };
        ss.d = glm::dvec3{ xs[i+3], ys[i+3], zs[i+3]  };
        m_segments.push_back(ss);
    }

    m_isSolved = true;
}

Spline& Spline::AddPoint( glm::vec3 p )
{
    m_points.push_back(p);
    m_isSolved = false;
    return *this;
}

Spline& Spline::InsertPoint( glm::vec3 p, size_t index )
{
    if ( index >= m_points.size() )
        throw std::out_of_range("Accessing spline points out of bounds");

    m_points.insert( m_points.begin() + index, p );
    m_isSolved = false;
    return *this;
}

Spline& Spline::RemovePoint( size_t index )
{
    if ( index >= m_points.size() )
        throw std::out_of_range("Accessing spline points out of bounds");

    m_points.erase( m_points.begin() + index );
    m_isSolved = false;
    return *this;
}

Spline& Spline::SetPoint( glm::vec3 p, size_t index )
{
    if ( index >= m_points.size() )
        throw std::out_of_range("Accessing spline points out of bounds");

    m_points[index] = p;
    m_isSolved = false;
    return *this;
}

glm::vec3 Spline::GetPoint( size_t index ) const
{
    if ( index >= m_points.size() )
        throw std::out_of_range("Accessing spline points out of bounds");

    return m_points[index];
}

