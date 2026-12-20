#include "graph_visualizer.hpp"
#include "../cli/file_io.hpp"
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <sys/wait.h>
#include <unistd.h>

using namespace std;

namespace viz {

static string quote(const string& value) {

    string result = "\"";

    for (char c : value) {

        if (c == '\\' || c == '"') {
            result += '\\';
            result += c;
        } else if (c == '\n' || c == '\r') {
            result += "\\n";
        } else if (c == '\t') {
            result += ' ';
        } else {
            result += c;
        }
    }

    return result + "\"";
}

static string makeDot(const Graph& graph) {

    string dot = "digraph SocialNetwork {\n";
    dot += "  rankdir=LR;\n";
    dot += "  node [shape=ellipse, style=filled, fillcolor=\"#DCEBFF\"];\n";

    for (int i = 0; i < graph.size(); i++) {

        const User& user = graph.user(i);

        dot += "  n" + to_string(i) + " [label=";
        dot += quote(user.name + "\nID: " + user.id) + "];\n";

        for (int followed : user.following) {
            if (followed < 0 || followed >= graph.size())
                throw runtime_error("Invalid graph edge");

            dot += "  n" + to_string(i)
                + " -> n" + to_string(followed) + ";\n";
        }
    }

    dot += "}\n";

    return dot;
}

void drawGraph(const Graph& graph, const string& outputFile) {

    string dot = makeDot(graph);

    string pattern = (filesystem::temp_directory_path()
                      / "xml-editor-XXXXXX").string();
    vector<char> name(pattern.begin(), pattern.end());
    name.push_back('\0');

    int fd = mkstemp(name.data());

    if (fd == -1)
        throw runtime_error("Cannot create temporary graph file");

    close(fd);
    string dotPath = name.data();

    try {

        io::writeFile(dotPath, dot);

        string outputPath = filesystem::absolute(outputFile).string();
        pid_t pid = fork();

        if (pid < 0)
            throw runtime_error("Cannot start Graphviz");

        if (pid == 0) {

            execlp("dot", "dot", "-Tjpg", dotPath.c_str(),
                   "-o", outputPath.c_str(), static_cast<char*>(nullptr));

            _exit(127);
        }

        int status = 0;
        pid_t waited;

        do {
            waited = waitpid(pid, &status, 0);
        } while (waited < 0 && errno == EINTR);

        if (waited < 0)
            throw runtime_error("Cannot wait for Graphviz");

        if (WIFEXITED(status) && WEXITSTATUS(status) == 127)
            throw runtime_error("Install Graphviz (dot command not found)");

        if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
            throw runtime_error("Graphviz could not write the image");

        ifstream image(outputFile, ios::binary);
        char marker[2]{};

        if (!image.read(marker, 2) ||
            static_cast<unsigned char>(marker[0]) != 0xFF ||
            static_cast<unsigned char>(marker[1]) != 0xD8)
            throw runtime_error("Invalid JPEG output");

    } catch (...) {

        remove(dotPath.c_str());

        throw;
    }

    remove(dotPath.c_str());
}

}
