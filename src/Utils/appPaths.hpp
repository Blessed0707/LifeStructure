#pragma once
#include <string>

/*
    Where the app's files live.

    Nothing here depends on the current working directory, which is the point.
    Resolving the database and the fonts relative to wherever the shell happened
    to be meant the app only ran correctly when launched from build/ -- and it
    meant the database sat inside the build directory, where a clean rebuild
    destroyed it.

    The database now lives in the platform's user-data directory, so it survives
    deleting build/, and the fonts resolve next to the executable, so the app
    runs from anywhere.
*/
namespace paths
{

//Absolute path of the directory containing the running executable.
//Falls back to "." if the platform call fails.
std::string executableDirectory();

//A file shipped alongside the executable, e.g. "assets/fonts/Chivo.ttf".
std::string resourcePath(const std::string& relative);

//Where this app keeps user data, created if it does not exist:
//  macOS  ~/Library/Application Support/LifeStructure
//  Linux  $XDG_DATA_HOME/LifeStructure, else ~/.local/share/LifeStructure
//Returns "" if it could not be created.
std::string userDataDirectory();

//The database the app opens by default: userDataDirectory()/LifeStructure.db
//
//If a database is found next to the executable from an older build and no
//user-data one exists yet, it is copied across first so existing entries are
//carried over rather than silently abandoned.
std::string defaultDatabasePath();

} // namespace paths
