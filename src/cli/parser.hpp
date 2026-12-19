#pragma once
#include <string>
#include <vector>

namespace cli {

struct Arguments {
    std::string command;
    std::string inputFile;
    std::string outputFile;
    bool fix = false;
    std::vector<std::string> userIds;
    std::string userId;
    std::string word;
    std::string topic;
    bool help = false;
};

Arguments parseArguments(int argc, char* argv[]);
std::string generalUsage();

}
