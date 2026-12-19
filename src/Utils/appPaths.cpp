#include "appPaths.hpp"

#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <vector>

#if defined(__APPLE__)
#include <mach-o/dyld.h>
#elif defined(_WIN32)
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace fs = std::filesystem;

namespace
{

constexpr const char* kAppName = "LifeStructure";
constexpr const char* kDatabaseName = "LifeStructure.db";

//Reads the running executable's own path from the OS. argv[0] is not good
//enough: when a program is found on PATH it is only a bare name.
std::string executablePath()
{
#if defined(__APPLE__)
    std::uint32_t size = 0;
    _NSGetExecutablePath(nullptr, &size); //asks for the length first
    std::vector<char> buffer(size + 1, '\0');
    if (_NSGetExecutablePath(buffer.data(), &size) != 0)
    {
        return "";
    }
    return buffer.data();

#elif defined(_WIN32)
    std::vector<char> buffer(MAX_PATH, '\0');
    const DWORD written =
        GetModuleFileNameA(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
    if (written == 0)
    {
        return "";
    }
    return std::string(buffer.data(), written);

#else
    std::error_code ec;
    const fs::path resolved = fs::read_symlink("/proc/self/exe", ec);
    return ec ? "" : resolved.string();
#endif
}

//$HOME, or empty if it is not set.
std::string homeDirectory()
{
    const char* home = std::getenv("HOME");
    return (home != nullptr) ? home : "";
}

} // namespace

namespace paths
{

std::string executableDirectory()
{
    const std::string self = executablePath();
    if (self.empty())
    {
        return ".";
    }

    std::error_code ec;
    //canonical resolves any symlink the binary was launched through.
    const fs::path resolved = fs::canonical(fs::path(self), ec);
    const fs::path base = ec ? fs::path(self) : resolved;
    return base.parent_path().string();
}

std::string resourcePath(const std::string& relative)
{
    return (fs::path(executableDirectory()) / relative).string();
}

std::string userDataDirectory()
{
    fs::path base;

#if defined(__APPLE__)
    const std::string home = homeDirectory();
    if (home.empty())
    {
        return "";
    }
    base = fs::path(home) / "Library" / "Application Support";

#elif defined(_WIN32)
    const char* appData = std::getenv("APPDATA");
    if (appData == nullptr)
    {
        return "";
    }
    base = fs::path(appData);

#else
    //The XDG basedir spec: honour the override, otherwise ~/.local/share.
    const char* xdg = std::getenv("XDG_DATA_HOME");
    if (xdg != nullptr && *xdg != '\0')
    {
        base = fs::path(xdg);
    }
    else
    {
        const std::string home = homeDirectory();
        if (home.empty())
        {
            return "";
        }
        base = fs::path(home) / ".local" / "share";
    }
#endif

    const fs::path directory = base / kAppName;

    std::error_code ec;
    fs::create_directories(directory, ec);
    if (ec && !fs::exists(directory))
    {
        std::cerr << "Could not create " << directory.string() << ": " << ec.message() << "\n";
        return "";
    }

    return directory.string();
}

std::string defaultDatabasePath()
{
    const std::string directory = userDataDirectory();
    if (directory.empty())
    {
        //Nowhere durable to write, so fall back to beside the executable rather
        //than refusing to start.
        return resourcePath(kDatabaseName);
    }

    const fs::path target = fs::path(directory) / kDatabaseName;

    //Carry over a database left next to the executable by an older build, so
    //upgrading does not look like losing every entry.
    std::error_code ec;
    if (!fs::exists(target, ec))
    {
        const fs::path legacy = fs::path(executableDirectory()) / kDatabaseName;
        if (fs::exists(legacy, ec))
        {
            fs::copy_file(legacy, target, ec);
            if (!ec)
            {
                std::cout << "Moved your existing database to " << target.string() << "\n";
            }
        }
    }

    return target.string();
}

} // namespace paths
