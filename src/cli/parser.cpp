#include "parser.hpp"
#include <stdexcept>
using namespace std;

namespace cli {
namespace {

const vector<string> commands = {
    "verify", "format", "json", "mini", "compress", "decompress",
    "draw", "most_active", "most_influencer", "mutual", "suggest", "search"
};

bool isOption(const string& s) {
    return s.size() > 1 && s[0] == '-';
}

bool knownCommand(const string& name) {
    for (const auto& command : commands)
        if (command == name) return true;
    return false;
}

string valueAfter(int& i, int argc, char* argv[], const string& option) {
    if (i + 1 >= argc || isOption(argv[i + 1]) || string(argv[i + 1]).empty())
        throw invalid_argument("Missing value for " + option);
    return argv[++i];
}

string trim(const string& value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

vector<string> splitIds(const string& value) {
    vector<string> ids;
    size_t start = 0;
    while (true) {
        const auto comma = value.find(',', start);
        const auto id = trim(value.substr(start, comma == string::npos
            ? string::npos : comma - start));
        if (id.empty() || id.find_first_of(" \t\r\n") != string::npos)
            throw invalid_argument("Invalid ID in -ids: use ID1,ID2,...,IDN");
        ids.push_back(id);
        if (comma == string::npos) break;
        start = comma + 1;
    }
    return ids;
}

void reject(bool condition, const string& command) {
    if (condition)
        throw invalid_argument("An option is not supported by " + command);
}

}

Arguments parseArguments(int argc, char* argv[]) {
    if (argc < 2)
        throw invalid_argument("Missing command.\n" + generalUsage());

    Arguments a;
    a.command = argv[1];

    if (a.command == "-h" || a.command == "--help") {
        if (argc != 2) throw invalid_argument("Use --help without other arguments");
        a.help = true;
        return a;
    }
    if (!knownCommand(a.command))
        throw invalid_argument("Unknown command: " + a.command + "\n" + generalUsage());

    for (int i = 2; i < argc; ++i) {
        const string opt = argv[i];

        if (opt == "-h" || opt == "--help") {
            a.help = true;
        } else if (opt == "-i" || opt == "--input") {
            if (!a.inputFile.empty()) throw invalid_argument("-i specified more than once");
            a.inputFile = valueAfter(i, argc, argv, opt);
        } else if (opt == "-o" || opt == "--output") {
            if (!a.outputFile.empty()) throw invalid_argument("-o specified more than once");
            a.outputFile = valueAfter(i, argc, argv, opt);
        } else if (opt == "-f" || opt == "--fix") {
            if (a.fix) throw invalid_argument("-f specified more than once");
            a.fix = true;
        } else if (opt == "-ids" || opt == "--ids") {
            if (!a.userIds.empty()) throw invalid_argument("-ids specified more than once");
            a.userIds = splitIds(valueAfter(i, argc, argv, opt));
        } else if (opt == "-id" || opt == "--id") {
            if (!a.userId.empty()) throw invalid_argument("-id specified more than once");
            a.userId = valueAfter(i, argc, argv, opt);
        } else if (opt == "-w" || opt == "--word") {
            if (!a.word.empty()) throw invalid_argument("-w specified more than once");
            a.word = valueAfter(i, argc, argv, opt);
        } else if (opt == "-t" || opt == "--topic") {
            if (!a.topic.empty()) throw invalid_argument("-t specified more than once");
            a.topic = valueAfter(i, argc, argv, opt);
        } else {
            throw invalid_argument("Unknown option: " + opt);
        }
    }

    if (a.help) return a;
    if (a.inputFile.empty())
        throw invalid_argument("Missing required option: -i");

    const bool hasQuery = !a.userIds.empty() || !a.userId.empty()
                       || !a.word.empty() || !a.topic.empty();

    if (a.command == "verify") {
        reject(hasQuery, a.command);
        if (a.fix && a.outputFile.empty())
            throw invalid_argument("-o is required when -f is used");
        if (!a.fix && !a.outputFile.empty())
            throw invalid_argument("-o requires -f with verify");
    } else if (a.command == "format" || a.command == "json" ||
               a.command == "mini" || a.command == "compress" ||
               a.command == "decompress" || a.command == "draw") {
        reject(a.fix || hasQuery, a.command);
        if (a.outputFile.empty())
            throw invalid_argument("Missing required option: -o");
    } else if (a.command == "most_active" || a.command == "most_influencer") {
        reject(!a.outputFile.empty() || a.fix || hasQuery, a.command);
    } else if (a.command == "mutual") {
        reject(!a.outputFile.empty() || a.fix || !a.userId.empty()
            || !a.word.empty() || !a.topic.empty(), a.command);
        if (a.userIds.size() < 2)
            throw invalid_argument("mutual requires -ids ID1,ID2,...,IDN (at least two IDs)");
    } else if (a.command == "suggest") {
        reject(!a.outputFile.empty() || a.fix || !a.userIds.empty()
            || !a.word.empty() || !a.topic.empty(), a.command);
        if (a.userId.empty())
            throw invalid_argument("suggest requires -id USER_ID");
    } else if (a.command == "search") {
        reject(!a.outputFile.empty() || a.fix || !a.userIds.empty()
            || !a.userId.empty(), a.command);
        if (a.word.empty() == a.topic.empty())
            throw invalid_argument("search requires exactly one of -w WORD or -t TOPIC");
    }
    return a;
}

string generalUsage() {
    return
        "Usage: xml_editor COMMAND -i INPUT [OPTIONS]\n"
        "XML Operations:\n"
        "  verify -i INPUT [-f -o OUTPUT]\n"
        "  format -i INPUT -o OUTPUT\n"
        "  json -i INPUT -o OUTPUT\n"
        "  mini -i INPUT -o OUTPUT\n"
        "  compress -i INPUT -o OUTPUT\n"
        "  decompress -i INPUT -o OUTPUT\n"
        "Graph & Network Analysis:\n"
        "  draw -i INPUT -o IMAGE.jpg\n"
        "  most_active -i INPUT\n"
        "  most_influencer -i INPUT\n"
        "  mutual -i INPUT -ids ID1,ID2,...,IDN\n"
        "  suggest -i INPUT -id USER_ID\n"
        "  search -i INPUT (-w WORD | -t TOPIC)\n"
        "  -h, --help    Show this usage\n";
}

}
