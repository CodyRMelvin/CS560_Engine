//**************************************************************************************************
// File   : LinearSystemSolver.cpp
// Author : Cody Melvin
// Date   : 2027/1/1
// Brief  : Implementation of solver for systems of linear equations
//*************************************************************************************************

#include "LinearSystemSolver.h"
#include "Math.h"

LinearSystemSolver::LinearSystemSolver( size_t rows )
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

LinearSystemSolver& LinearSystemSolver::AddRow( const std::vector<double>& row )
{
    assert( row.size() == COLUMNS && "Improper row size added" );
    if( m_rowsAdded >= ROWS || m_isSolved )
        return *this;

    m_matrix[m_rowsAdded++] = row;
    m_isSolved = false;
    return *this;
}

void LinearSystemSolver::Clear()
{
    m_isSolved = false;
    m_rowsAdded = false;
    std::fill( m_unknowns.begin(), m_unknowns.end(), 0 );
    std::fill( m_matrix.begin(), m_matrix.end(), Row( COLUMNS, 0 ) );
}

bool LinearSystemSolver::Solve()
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

const std::vector<double>& LinearSystemSolver::GetUnknowns() const
{
    assert( m_isSolved && "Attempted to get unknowns without solution" );
    return m_unknowns;
}

std::string LinearSystemSolver::RowToString( size_t row ) const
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

void LinearSystemSolver::SwapRows( size_t row1, size_t row2 )
{
    std::swap( m_matrix[row1], m_matrix[row2] );
}

void LinearSystemSolver::SubRows( size_t from, size_t to, double scalar )
{
    Row& source = m_matrix[from];
    Row& destination = m_matrix[to];

    for( size_t i = 0; i < COLUMNS; ++i )
        destination[i] -= source[i] * scalar;
}

void LinearSystemSolver::ScaleRow( size_t row, double scalar )
{
    Row& source = m_matrix[row];

    for( size_t i = 0; i < COLUMNS; ++i )
        source[i] *= scalar;
}

size_t LinearSystemSolver::FindPivot( size_t column, size_t& pivot )
{
    pivot = column;
    for( size_t i = column + 1; i < ROWS; ++i )
    {
        if ( std::abs( m_matrix[i][column] ) > std::abs( m_matrix[pivot][column] ) )
            pivot = i;
    }
    return std::abs( m_matrix[pivot][column] ) > epsilon;
}

bool LinearSystemSolver::PartialPivot()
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

bool LinearSystemSolver::EliminatePivots()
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
