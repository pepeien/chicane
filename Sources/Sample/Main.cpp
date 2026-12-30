#include "Main.hpp"

#include <Chicane/Core/Log.hpp>

#include "Sample/Application.hpp"

int main(int argc, char* argv[])
{
    try
    {
        Application(argc, argv);
    }
    catch (const std::exception& e)
    {
        Chicane::Log::critical(e.what());

        return EXIT_FAILURE;
    }

    Chicane::Log::dump("Logging.log");

    return EXIT_SUCCESS;
}
