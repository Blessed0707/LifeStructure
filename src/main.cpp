#include "app.hpp"
#include "appPaths.hpp"

#include <SQLiteCpp/SQLiteCpp.h>
#include <exception>
#include <iostream>

int main()
{
    try
    {
        //Not a path relative to the shell's current directory: the database
        //belongs in the user's data directory, where deleting build/ cannot
        //reach it.
        runLifeStructure(paths::defaultDatabasePath());
    }
    catch (const SQLite::Exception& e)
    {
        //Previously this propagated out of main and std::terminate printed
        //"terminating due to uncaught exception", which says nothing about what
        //to do next.
        std::cerr << "\nCould not open the database: " << e.what() << "\n"
                  << "Expected it at: " << paths::defaultDatabasePath() << "\n"
                  << "Check that the folder exists and is writable.\n";
        return 1;
    }
    catch (const std::exception& e)
    {
        std::cerr << "\nLifeStructure stopped: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
