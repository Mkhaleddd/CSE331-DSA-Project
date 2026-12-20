#ifndef SUGGESTIONS_H
#define SUGGESTIONS_H

#include "graph.h"
#include <string>
#include <vector>

// Returns user indices suggested for userId via 2-hop BFS over Graph/IdMap.
// Works with arbitrary non-numeric user IDs; returns empty if userId is not found.
std::vector<int> suggestUsers(const Graph& graph, const std::string& userId);

#endif
