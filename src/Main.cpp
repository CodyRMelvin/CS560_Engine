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
    LinearSystemSolver<4,5> test;
    test.AddRow( std::array{ 2.f,1.f,-1.f,8.f,3.f} )
        .AddRow( std::array{ -3.f,-1.f,2.f,-11.f,-2.f} )
        .AddRow( std::array{ -2.f,1.f,2.f,-3.f,5.f} )
        .AddRow( std::array{ 9.f,-3.f,5.f,-2.f,1.f} );

    std::println( "{}", test.RowToString(0) );
    std::println( "{}", test.RowToString(1) );
    std::println( "{}", test.RowToString(2) );
    std::println( "{}", test.RowToString(3) );
    std::println();

    test.Solve();

    std::println( "{}", test.RowToString(0) );
    std::println( "{}", test.RowToString(1) );
    std::println( "{}", test.RowToString(2) );
    std::println( "{}", test.RowToString(3) );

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


