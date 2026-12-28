//**************************************************************************************************
// File   : Spline.cpp
// Author : Cody Melvin
// Date   : 2026/12/27
// Brief  : Implementation of spline object
//*************************************************************************************************

#include "Spline.h"
#include "Common.h"

Spline::Spline()
    : m_points()
    , m_isSolved(false)
    , m_segments()
{ }

glm::vec3 Spline::Interpolate( float t )
{
    if (!m_isSolved)
        Solve();

    float totalt = t * m_points.size();
    size_t pi =  static_cast<size_t>( std::trunc(totalt) );
    glm::vec3 p1 = m_points[pi];
    float minort = std::fmod( totalt, 1.f ); 

    if (  minort <= epsilon )
        return p1;

    Segment s = m_segments[pi];
    return p1 + s.a * t * t * t + s.b * t * t + s.c * t + s.d;
}

void Spline::Solve()
{
    assert( m_points.size() >= 2 && "At least 2 m_points are required" );

    size_t rowsize = 4 * ( m_points.size() - 1 ); 
    LinearSystemSolver solverx = LinearSystemSolver(rowsize);
    LinearSystemSolver solvery = LinearSystemSolver(rowsize);
    LinearSystemSolver solverz = LinearSystemSolver(rowsize);

    std::vector<double> arr = std::vector<double>( rowsize + 1, 0. );
    std::vector<double> x = std::vector<double>( m_points.size(), 0. );

    for ( size_t i = 1; i < m_points.size(); ++i )
    {
        x[i] = x[i-1] + glm::length( m_points[i] - m_points[i-1] );
        assert( std::abs( x[i] ) > epsilon && "Consecutive m_points are not distinct" );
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
        const double h = x[i + 1] - x[i];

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
        const double h = x[i + 1] - x[i];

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
    arr[rowsize-4] = 6 * ( x.back() - x[ x.size() - 2 ] );
    arr[rowsize-3] = 2;
    solverx.AddRow(arr);
    solvery.AddRow(arr);
    solverz.AddRow(arr);

    assert( solverx.Solve() && solvery.Solve() && solverz.Solve() && "Failed to solve systems" );

    auto xs = solverx.GetUnknowns();
    auto ys = solvery.GetUnknowns();
    auto zs = solverz.GetUnknowns();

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
    return *this;
}

Spline& Spline::InsertPoint( glm::vec3 p, size_t index )
{
    if ( index == 0 )
        m_points.push_front(p);
    if ( index == m_points.size() )
        m_points.push_front(p);
    else
        m_points.insert( m_points.begin() + index, p );

    return *this;
}

Spline& Spline::RemovePoint( size_t index )
{
    m_points.erase( m_points.begin() + index );
    return *this;
}

Spline& Spline::SetPoint( glm::vec3 p, size_t index )
{
    m_points[index] = p;
    return *this;
}

glm::vec3 Spline::GetPoint( size_t index ) const
{
    return m_points[index];
}

