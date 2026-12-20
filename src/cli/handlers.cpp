#include "handlers.hpp"
#include "file_io.hpp"
#include "../xml/xml_checker.h"
#include "../xml/xml_to_json.h"
#include "../network/graph.h"
#include "../network/relations.h"
#include "../network/suggestions.h"
#include "../network/graph_visualizer.hpp"
#include <iostream>
#include <stdexcept>

using namespace std;

namespace cli {

static Graph loadGraph(const string& path) {

    string xml = io::readFile(path);

    if (!checkXml(xml).valid())
        throw runtime_error("Invalid XML. Run verify first.");

    Graph graph;
    graph.build(xml);

    return graph;
}

static void printUser(const Graph& graph, int index) {

    if (index == -1) {
        cout << "No users found\n";
        return;
    }

    const User& user = graph.user(index);

    cout << "ID: " << user.id
         << ", Name: " << user.name << '\n';
}

static int numericId(const string& id) {

    if (id.empty() || id.size() > 9 ||
        (id.size() > 1 && id[0] == '0'))
        throw runtime_error("Mutual requires numeric IDs without leading zeros (max 9 digits)");

    for (char c : id) {
        if (c < '0' || c > '9')
            throw runtime_error("Mutual requires numeric IDs");
    }

    return stoi(id);
}

static int handleVerify(const Arguments& args) {

    string xml = io::readFile(args.inputFile);

    CheckResult result = checkXml(xml);

    if (result.valid()) {

        cout << "valid\n";

        if (args.fix)
            io::writeFile(args.outputFile, xml);

        return 0;
    }

    cout << "invalid\n";
    cout << "Errors: " << result.errors.size() << '\n';

    for (const XmlError& error : result.errors) {
        cout << "Line " << error.line
             << ": " << error.message << '\n';
    }

    if (!args.fix)
        return 1;

    // Verify the repaired text before saving.
    if (!checkXml(result.fixed).valid())
        throw runtime_error("XML repair failed");

    io::writeFile(args.outputFile, result.fixed);

    return 0;
}

static int handleDraw(const Arguments& args) {

    Graph graph = loadGraph(args.inputFile);

    viz::drawGraph(graph, args.outputFile);

    return 0;
}

static int handleMostActive(const Arguments& args) {

    Graph graph = loadGraph(args.inputFile);

    int index = graph.mostActive();

    printUser(graph, index);

    return 0;
}

static int handleMostInfluencer(const Arguments& args) {

    Graph graph = loadGraph(args.inputFile);

    int index = graph.mostInfluencer();

    printUser(graph, index);

    return 0;
}

static int handleMutual(const Arguments& args) {

    Graph graph = loadGraph(args.inputFile);

    for (int i = 0; i < graph.size(); i++)
        numericId(graph.user(i).id);

    vector<int> targetIds;

    for (const string& id : args.userIds)
        targetIds.push_back(numericId(id));

    vector<int> common = getMutualFollowers(
        graph.followersMap(), targetIds
    );

    if (common.empty())
        cout << "No users found\n";

    for (int id : common)
        printUser(graph, graph.indexOf(to_string(id)));

    return 0;
}

static int handleJson(const Arguments& args) {

    string xml = io::readFile(args.inputFile);

    if (!checkXml(xml).valid())
        throw runtime_error("Invalid XML. Run verify first.");

    io::writeFile(args.outputFile, xmlToJson(xml));

    return 0;
}

static int handleSuggest(const Arguments& args) {

    Graph graph = loadGraph(args.inputFile);

    vector<int> suggested = suggestUsers(graph, args.userId);

    if (suggested.empty())
        cout << "No users found\n";

    for (int index : suggested)
        printUser(graph, index);

    return 0;
}

static int notConnected(const Arguments& args) {
    cerr << "Operation not connected yet: " << args.command << '\n';
    return 1;
}

HandlerRegistry registerHandlers() {

    return {
        {"verify", handleVerify},
        {"draw", handleDraw},
        {"most_active", handleMostActive},
        {"most_influencer", handleMostInfluencer},
        {"mutual", handleMutual},

        {"format", notConnected},
        {"json", handleJson},
        {"mini", notConnected},
        {"compress", notConnected},
        {"decompress", notConnected},
        {"suggest", handleSuggest},
        {"search", notConnected}
    };
}

}
