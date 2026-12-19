#include "cli/parser.hpp"
#include "cli/dispatcher.hpp"
#include "cli/handlers.hpp"
#include <iostream>
#include <stdexcept>

using namespace std;

int main(int argc, char* argv[]) {

    try {

        cli::Arguments args = cli::parseArguments(argc, argv);

        if (args.help) {
            cout << cli::generalUsage();
            return 0;
        }

        cli::HandlerRegistry handlers = cli::registerHandlers();

        return cli::dispatch(args, handlers);

    } catch (const exception& e) {

        cerr << "Error: " << e.what() << '\n';
        return 1;

    }
}
