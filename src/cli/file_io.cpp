#include "file_io.hpp"
#include <fstream>
#include <stdexcept>
using namespace std;

namespace io {

string readFile(const string& path) {
    ifstream file(path);

    if (!file.is_open())
        throw runtime_error("Cannot open input file: " + path);

    string result;
    char ch;

    while (file.get(ch)) {
        result += ch;
    }

    file.close();
    return result;
}

void writeFile(const string& path, const string& content) {
    ofstream file(path);

    if (!file.is_open())
        throw runtime_error("Cannot open output file: " + path);

    file << content;

    file.close();

    if (!file)
        throw runtime_error("Cannot write output file: " + path);
}

}