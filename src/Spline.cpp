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
#include <xcb/xproto.h>

Spline::Spline()
    : m_points()
    , m_isSolved(false)
    , m_segments()
    , m_chords()
    , m_arcLengthTable()
{ }

glm::vec3 Spline::Interpolate( double t )
{
    if ( m_points.empty() )
        return {};

    if ( m_points.size() == 1 )
        return m_points.front();

    if (!m_isSolved)
        Solve();

    t = std::clamp( t, 0., 1. );

    if ( t >= 1. )
        return m_points.back();

    t *= m_chords.back();

    const auto it = std::upper_bound( m_chords.begin(), m_chords.end(), t );
    const size_t pi = std::distance( m_chords.begin(), it ) - 1;
    t -= m_chords[pi];
    t /= m_chords[ pi + 1 ] - m_chords[pi];
    const Segment& s = m_segments[pi];

    return glm::vec3( s.a * t * t * t + s.b * t * t + s.c * t + s.d );
}

double Spline::ArcLength( double t )
{
    if ( m_points.size() < 2 )
        return 0.f;

    if (!m_isSolved)
        Solve();

    t = std::clamp( t, 0., 1. );

    if ( std::abs(t) < epsilon )
        return 0.f;

    if ( t >= 1. )
        return m_arcLengthTable.back().d;

    // std::upper_bound is a binary search algorithm
    auto it = std::upper_bound( m_arcLengthTable.begin(), m_arcLengthTable.end(), t,
                                []( double comp, const ArcSegment& as )
                                {
                                    return comp < as.v;
                                });

    if ( it == m_arcLengthTable.end() )
        return m_arcLengthTable.back().d;

    const double s1 = it->d;
    const double du = it->v - ( it - 1 )->v;
    const double u0 = ( it - 1 )->v;
    const double s0 = ( it - 1 )->d;

    return s0 + ( t - u0 ) / du * ( s1 - s0 );
}

double Spline::InverseArcLength( double length )
{
    if ( m_points.size() < 2 )
        return 0.f;

    if (!m_isSolved)
        Solve();

    if ( length >= m_arcLengthTable.back().d )
        return 1.f;

    length = std::clamp( length, 0., m_arcLengthTable.back().d );

    if ( length <= 0.0 )
        return 0.f;

    // std::upper_bound is a binary search algorithm
    auto it = std::upper_bound( m_arcLengthTable.begin(), m_arcLengthTable.end(), length,
                                []( double comp, const ArcSegment& as )
                                {
                                    return comp < as.d;
                                });

    if ( it == m_arcLengthTable.end() )
        return m_arcLengthTable.back().v;

    const double u1 = it->v;
    const double s1 = it->d;
    --it;
    const double u0 = it->v;
    const double s0 = it->d;
    const double du = u1 - u0;
    return u0 + du / ( s1 - s0 ) * ( length - s0 );
}

void Spline::Solve()
{
    if ( m_points.size() < 2 )
        throw( std::runtime_error("At least 2 points are required") );

    size_t rowsize = 4 * ( m_points.size() - 1 ); 
    std::vector<double> arr = std::vector<double>( rowsize + 1, 0. );
    LinearSystemSolver solverx = LinearSystemSolver(rowsize);
    LinearSystemSolver solvery = LinearSystemSolver(rowsize);
    LinearSystemSolver solverz = LinearSystemSolver(rowsize);
    m_chords = std::vector( m_points.size(), 0. );

    for ( size_t i = 1; i < m_points.size(); ++i )
    {
        const double dist = glm::length( m_points[i] - m_points[i-1] );
        if ( dist <= epsilon)
            throw( std::runtime_error("Consecutive points are not distinct") );

        m_chords[i] = m_chords[i-1] + dist;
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

        arr[offset]   = 1.;
        arr[offset+1] = 1.;
        arr[offset+2] = 1.;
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
        const double h = m_chords[i + 1] - m_chords[i];
        const double h1 = m_chords[i + 2] - m_chords[ i + 1 ];

        arr[offset]   = 3. / h;
        arr[offset+1] = 2. / h;
        arr[offset+2] = 1. / h;
        arr[offset+6] = -1. / h1;
        solverx.AddRow(arr);
        solvery.AddRow(arr);
        solverz.AddRow(arr);

        std::fill( arr.begin(), arr.end(), 0. );
        arr[offset]   = 6. / ( h * h );
        arr[offset+1] = 2. / ( h * h );
        arr[offset+5] = -2. / ( h1 * h1 );
        solverx.AddRow(arr);
        solvery.AddRow(arr);
        solverz.AddRow(arr);

        std::fill( arr.begin(), arr.end(), 0. );
    }

    double h = ( m_chords[1] - m_chords[0] );
    arr[1] = 2. / ( h * h );
    solverx.AddRow(arr);
    solvery.AddRow(arr);
    solverz.AddRow(arr);

    h = ( m_chords.back() - m_chords[ m_chords.size() - 2 ] );
    std::fill( arr.begin(), arr.end(), 0. );
    arr[rowsize-4] = 6. / ( h * h ); 
    arr[rowsize-3] = 2. / ( h * h );
    solverx.AddRow(arr);
    solvery.AddRow(arr);
    solverz.AddRow(arr);

    if ( !solverx.Solve() || !solvery.Solve() || !solverz.Solve() ) 
        throw( std::runtime_error("Failed to solve systems") );

    auto xs = solverx.GetUnknowns();
    auto ys = solvery.GetUnknowns();
    auto zs = solverz.GetUnknowns();

    m_segments.clear();
    m_segments.reserve( xs.size() / 4 );
    for ( size_t i = 0; i < xs.size() ; i += 4 )
    {
        Spline::Segment ss;
        ss.a = glm::dvec3{ xs[i], ys[i], zs[i] };
        ss.b = glm::dvec3{ xs[i+1], ys[i+1], zs[i+1]  };
        ss.c = glm::dvec3{ xs[i+2], ys[i+2], zs[i+2]  };
        ss.d = glm::dvec3{ xs[i+3], ys[i+3], zs[i+3]  };
        m_segments.push_back(ss);
    }

    // Calculate arc length table
    m_arcLengthTable.clear();
    m_arcLengthTable.reserve( m_segments.size() * ARC_INTERVALS_PER_SEGMENT + 1 );
    m_arcLengthTable.push_back( { 0, 0 } );

    for ( size_t i = 0; i < m_segments.size(); ++i )
    {
        const Segment& s = m_segments[i];
        const double A = 9 * glm::dot( s.a, s.a );
        const double B = 12 * glm::dot( s.a, s.b );
        const double C = 6 * glm::dot( s.a, s.c ) + 4 * glm::dot( s.b, s.b );
        const double D = 4 * glm::dot( s.b, s.c );
        const double E = glm::dot( s.c, s.c );
        const double du = 1. / ARC_INTERVALS_PER_SEGMENT;
        h = m_chords[ i + 1 ] - m_chords[i];

        auto dPdu = [ A, B, C, D, E ]( const double u ) -> double
        {
            return std::sqrt
                   (
                       A * u * u * u * u
                     + B * u * u * u
                     + C * u * u
                     + D * u 
                     + E
                   );
        };

        for ( size_t j = 1; j <= ARC_INTERVALS_PER_SEGMENT; ++j )
        {
            const double u1 = static_cast<double>(j) * du;
            const double u0 = static_cast<double>( j - 1 ) * du;

            ArcSegment as;
            // Approximate the integral with simpson's rule
            as.d = m_arcLengthTable.back().d + ( u1 - u0 ) / 6. * ( dPdu(u0) + 4. * dPdu( ( u0 + u1 ) / 2. ) + dPdu(u1) ); 
            as.v = ( m_chords[i] + u1 * h ) / static_cast<double>( m_chords.back() );
            m_arcLengthTable.push_back(as);
        }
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
    if ( index > m_points.size() )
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

