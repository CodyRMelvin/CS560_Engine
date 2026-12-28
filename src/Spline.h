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

// Need lookup table for abcd at each i

// Also contains lookup table for arclength, likely lazily evaluated

#ifndef SPLINE_H
#define SPLINE_H

#include "Math.h"
#include <deque>

class Spline
{
    public:
        Spline();
        glm::vec3 Interpolate( float t );

        Spline& AddPoint( glm::vec3 p );
        Spline& InsertPoint( glm::vec3 p, size_t index );
        Spline& RemovePoint( size_t index );
        Spline& SetPoint( glm::vec3 p, size_t index );
        glm::vec3 GetPoint( size_t index ) const;

    private:
        struct Segment
        {
            glm::vec3 a, b, c, d;
        };

        std::deque<glm::vec3> m_points;
        bool m_isSolved;
        std::vector<Segment> m_segments;

        void Solve();
};

#endif
