#include "depres/incremental.hpp"

#include <iostream>
#include <queue>

namespace depres {

std::vector<int> affectedByChange(const Graph& g, int changedId, bool verbose) {
    std::vector<std::vector<int>> dependentsOf = g.transposeAdjacency();

    std::vector<bool> visited(g.size(), false);
    std::vector<int> affected;
    std::queue<int> frontier;

    visited[changedId] = true;
    frontier.push(changedId);
    affected.push_back(changedId);
    if (verbose) {
        std::cout << "[incremental] seed: " << g.nameOf(changedId) << " (changed package)\n";
    }

    while (!frontier.empty()) {
        int v = frontier.front();
        frontier.pop();

        for (int dependent : dependentsOf[v]) {
            if (visited[dependent]) continue;
            visited[dependent] = true;
            affected.push_back(dependent);
            frontier.push(dependent);
            if (verbose) {
                std::cout << "[incremental] " << g.nameOf(dependent) << " depends on "
                          << g.nameOf(v) << " -> must rebuild\n";
            }
        }
    }

    return affected;
}

}  // namespace depres
