//**************************************************************************************************
// File   : Main.cpp
// Author : Cody Melvin
// Date   : 2025/06/13
// Brief  : Entry point of program
//**************************************************************************************************

#include "Application.h"
#include <stdexcept>
#include "Math.h"
#include <print>

int main ( int argc, char* argv[] )
{
    LinearSystemSolver<4> test;
    test.AddRow( std::array{ 2.,1.,-1.,8.,3.} )
        .AddRow( std::array{ -3.,-1.,2.,-11.,-2.} )
        .AddRow( std::array{ -2.,1.,2.,-3.,5.} )
        .AddRow( std::array{ 9.,-3.,5.,-2.,1.} );

    std::println( "{}", test.RowToString(0) );
    std::println( "{}", test.RowToString(1) );
    std::println( "{}", test.RowToString(2) );
    std::println( "{}", test.RowToString(3) );
    std::println();

    bool check = test.Solve();

    std::println( "{}", test.RowToString(0) );
    std::println( "{}", test.RowToString(1) );
    std::println( "{}", test.RowToString(2) );
    std::println( "{}", test.RowToString(3) );

    std::println( "{}", test.GetUnknowns() );

    /*
    // Create application
    Application& app = Application::Get();
    // Initialize appliaction and catch any runtime errors
    try { app.Initialize(); }
    catch( std::runtime_error e )
    {
        Logger::LogLine( Logger::severityError, "{}", e.what() );
        app.Shutdown();
        return -1;
    }
    // Run application and catch any runtime errors
    try { app.Run(); }
    catch( std::runtime_error e )
    {
        Logger::LogLine( Logger::severityError, "{}", e.what() );
        app.Shutdown();
        return -1;
    }
    // Shutdown application when runtime loop exits
    app.Shutdown();
    */
    return 0;
}


