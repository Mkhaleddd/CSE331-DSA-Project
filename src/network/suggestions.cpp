#include "suggestions.h"

#include <algorithm>
#include <queue>
#include <string>
#include <utility>
#include <vector>

std::vector<int> suggestUsers(const Graph& graph, const std::string& userId) {
    int start = graph.indexOf(userId);
    if (start == -1) {
        return {};
    }

    int n = graph.size();
    std::vector<bool> visited(n, false);
    std::queue<std::pair<int, int>> bfs;
    std::vector<int> suggestions;

    visited[start] = true;
    bfs.push({start, 0});

    while (!bfs.empty()) {
        int current = bfs.front().first;
        int depth = bfs.front().second;
        bfs.pop();

        if (depth >= 2) {
            continue;
        }

        // Edge direction note: traverses outgoing .following edges for 2-hop suggestions (confirm .following vs .followers with team).
for (int neighbor : graph.user(current).following) {
                if (neighbor < 0 || neighbor >= n || visited[neighbor]) {
                    continue;
                }
                visited[neighbor] = true;
                if (depth == 0) {
                    bfs.push({neighbor, 1});
            } else {
                suggestions.push_back(neighbor);
            }
        }
    }

    std::sort(suggestions.begin(), suggestions.end(),
              [&graph](int a, int b) {
                  return graph.user(a).id < graph.user(b).id;
              });

    return suggestions;
}
