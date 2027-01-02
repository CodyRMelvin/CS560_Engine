//**************************************************************************************************
// File   : Spline.h
// Author : Cody Melvin
// Date   : 2026/12/24
// Brief  : Public interface of spline object
//*************************************************************************************************

#ifndef SPLINE_H
#define SPLINE_H

#include "LinearSystemSolver.h"
#include "glm/glm.hpp"

#include <deque>

class Spline
{
    public:
        Spline();
        glm::vec3 Interpolate( double t );
        double ArcLength( double t );
        double InverseArcLength( double length );

        Spline& AddPoint( glm::vec3 p );
        Spline& InsertPoint( glm::vec3 p, size_t index );
        Spline& RemovePoint( size_t index );
        Spline& SetPoint( glm::vec3 p, size_t index );
        glm::vec3 GetPoint( size_t index ) const;

    private:
        struct Segment
        {
            glm::dvec3 a, b, c, d;
        };
        struct ArcSegment
        {
            double v, d;
        };

        std::deque<glm::vec3> m_points;
        bool m_isSolved;
        std::vector<Segment> m_segments;
        std::vector<double> m_chords;

        std::vector<ArcSegment> m_arcLengthTable;
        static constexpr int ARC_INTERVALS_PER_SEGMENT = 10;

        void Solve();
};

#endif
