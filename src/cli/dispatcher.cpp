#include "dispatcher.hpp"
#include <iostream>
#include <exception>

using namespace std;

namespace cli {

int dispatch(const Arguments& args,
             const HandlerRegistry& handlers) {
                
    for (const auto& handler : handlers) {
        if (handler.first == args.command) {
            return handler.second(args);
        }
    }
    cerr << "Command not found: " << args.command << '\n';
    return 1;
}
}