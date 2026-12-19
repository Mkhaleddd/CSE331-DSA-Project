#include "parser.hpp"
#include <functional>
#include <vector>
#include <string>
#include <utility>
using namespace std;

namespace cli {

using CommandHandler = function<int(const Arguments&)>;

using HandlerRegistry = vector<pair<string, CommandHandler>>;

int dispatch(const Arguments& args,
             const HandlerRegistry& handlers);

}