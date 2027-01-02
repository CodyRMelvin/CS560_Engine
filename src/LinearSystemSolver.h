//**************************************************************************************************
// File   : LinearSystemSolver.h
// Author : Cody Melvin
// Date   : 2027/1/1
// Brief  : Public interface of solver for systems of linear equations
//*************************************************************************************************

#include <vector>
#include <string>

#ifndef LINEARSYSTEMSOLVER_H
#define LINEARSYSTEMSOLVER_H

class LinearSystemSolver
{
    private:
        using Row = std::vector<double>;

    public:

        LinearSystemSolver( size_t rows );

        LinearSystemSolver& AddRow( const std::vector<double>& row );
        void Clear();
        bool Solve();
        bool IsSolved() const { return m_isSolved; }
        const std::vector<double>& GetUnknowns() const;
        std::string RowToString( size_t row ) const;

    private:

        void SwapRows( size_t row1, size_t row2 );
        void SubRows( size_t from, size_t to, double scalar );
        void ScaleRow( size_t row, double scalar );
        size_t FindPivot( size_t column, size_t& pivot );
        bool PartialPivot();
        bool EliminatePivots();

        std::vector<Row> m_matrix;
        std::vector<double> m_unknowns;
        size_t m_rowsAdded;
        bool m_isSolved;
        const size_t ROWS;
        const size_t COLUMNS;
};

#endif
