//**************************************************************************************************
// File   : Spline.h
// Author : Cody Melvin
// Date   : 2026/12/24
// Brief  : Public interface of spline object
//*************************************************************************************************

// Contains container of n+1 ordered points (good iteration and insertion)
// P function maps a table index to a point
// Whole inputs to P will output a point directly from the table
// Decimal inputs require the interpolation between Pi and Pi+1

// P_i(x) = a_i(x-x_i)^3 + b_i(x-x_i)^2 + c_i(x-x_i) + d_i
// P_i'(x) = 3a_i(x-x_i)^2 + 2b_i(x-x_i) + c_i
// P_i"(x) = 6a_i(x-x_i) + 2b_i
// at x = x_2: P_1"(x_2) = P_2"(x_2)
// at x = x_3: P_2"(x_2) = P_3"(x_2)
// Assume P_1"(x_1) = 0
// Assume P_n"(x_n+1) = 0

// get unknowns (abcds) via 4n x 4n+2 system of linear equations
// Resulting unknowns follow abcd_1, abcd_2,..., abcd_n order
// first 2n equations are P_i(x) and P_i(x_i+1)
// next n-1 equations are P'_i(x_i+1) = P'_i+1(x_i+1)
// next n-1 equations are P"_i(x_i+1) = P"_i+1(x_i+1)
// last 2 equations are P_1"(x_1) = 0 and P_n"(x_n+1) = 0

// Need lookup table for abcd at each i

// Also contains lookup table for arclength, likely lazily evaluated
#include "Common.h"

struct SplineSegment
{
    glm::dvec3 a, b, c, d;
};

std::vector<SplineSegment> GetCoefficients( const std::vector<glm::dvec3>& points )
{
    assert( points.size() >= 2 && "At least 2 points are required" );

size_t rowsize = 4 * ( points.size() - 1 ); 
LinearSystemSolver solverx = LinearSystemSolver(rowsize);
LinearSystemSolver solvery = LinearSystemSolver(rowsize);
LinearSystemSolver solverz = LinearSystemSolver(rowsize);

std::vector<double> arr = std::vector<double>( rowsize + 1, 0. );
std::vector<double> x = std::vector<double>( points.size(), 0. );

for ( size_t i = 1; i < points.size(); ++i )
{
    x[i] = x[i-1] + glm::length( points[i] - points[i-1] );
    assert( std::abs( x[i] ) > epsilon && "Consecutive points are not distinct" );
}

 for ( size_t i = 0; i < points.size() - 1; ++i )
{
    const size_t offset = i*4;
    arr[offset+3] = 1.;

    arr.back() = points[i].x;
    solverx.AddRow(arr);
    arr.back() = points[i].y;
    solvery.AddRow(arr);
    arr.back() = points[i].z;
    solverz.AddRow(arr);

    std::fill( arr.begin(), arr.end(), 0. );
    const double h = x[i + 1] - x[i];

    arr[offset]   = h*h*h;
    arr[offset+1] = h*h;
    arr[offset+2] = h;
    arr[offset+3] = 1.;

    arr.back() = points[i+1].x;
    solverx.AddRow(arr);
    arr.back() = points[i+1].y;
    solvery.AddRow(arr);
    arr.back() = points[i+1].z;
    solverz.AddRow(arr);
    std::fill( arr.begin(), arr.end(), 0. );
}

for ( size_t i = 0; i < points.size() - 2; ++i )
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

std::vector<SplineSegment> output;
for ( size_t i = 0; i < xs.size() ; i += 4 )
{
    SplineSegment ss;
    ss.a = glm::dvec3{ xs[i], ys[i], zs[i]  };
    ss.b = glm::dvec3{ xs[i+1], ys[i+1], zs[i+1]  };
    ss.c = glm::dvec3{ xs[i+2], ys[i+2], zs[i+2]  };
    ss.d = glm::dvec3{ xs[i+3], ys[i+3], zs[i+3]  };
    output.push_back(ss);
}

return output;
}

#ifndef SPLINE_H
#define SPLINE_H



#endif
