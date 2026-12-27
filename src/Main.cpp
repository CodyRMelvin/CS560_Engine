//**************************************************************************************************
// File   : Main.cpp
// Author : Cody Melvin
// Date   : 2025/06/13
// Brief  : Entry point of program
//**************************************************************************************************

#include "Application.h"
#include "Math.h"
#include <stdexcept>
#include "Spline.h"
#include <print>

int main ( int argc, char* argv[] )
{   

std::vector<glm::dvec3> points = {
    { 0, 0, 0 },
    { 1, 2, 0 },
    { 3, 1, 2 },
    { 4, 3, 1 }
};    

auto out = GetCoefficients(points);
std::println( "{}", out.size() );
for ( size_t i = 0; i < out.size(); ++i )
{
    std::println("a{}:[{:.6f},{:.6f},{:.6f}],\n" 
                 "b{}:[{:.6f},{:.6f},{:.6f}],\n"
                 "c{}:[{:.6f},{:.6f},{:.6f}],\n"
                 "d{}:[{:.6f},{:.6f},{:.6f}]\n",
                 i, out[i].a.x, out[i].a.y, out[i].a.z,
                 i, out[i].b.x, out[i].b.y, out[i].b.z,
                 i, out[i].c.x, out[i].c.y, out[i].c.z,
                 i, out[i].d.x, out[i].d.y, out[i].d.z
    );
}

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


