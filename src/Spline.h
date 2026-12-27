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

#ifndef SPLINE_H
#define SPLINE_H



#endif
