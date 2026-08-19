#include "depres/critical_path.hpp"

#include <iostream>

namespace depres {

CriticalPathResult longestPath(const Graph& g, const KahnResult& buildOrder, bool verbose) {
    CriticalPathResult result;
    if (g.size() == 0) return result;

    std::vector<int> dist(g.size(), 0);
    std::vector<int> via(g.size(), -1);  // dependency that achieved dist[v], -1 if none

    for (int v : buildOrder.order) {
        int best = 0;
        int bestDep = -1;
        for (int dep : g.neighbors(v)) {
            if (dist[dep] > best) {
                best = dist[dep];
                bestDep = dep;
            }
        }
        dist[v] = 1 + best;
        via[v] = bestDep;

        if (verbose) {
            std::cout << "[critical-path] dist[" << g.nameOf(v) << "] = " << dist[v];
            if (bestDep != -1) std::cout << " (via " << g.nameOf(bestDep) << ")";
            std::cout << "\n";
        }
    }

    int argmax = buildOrder.order[0];
    for (int v : buildOrder.order) {
        if (dist[v] > dist[argmax]) argmax = v;
    }

    result.length = dist[argmax];
    for (int cur = argmax; cur != -1; cur = via[cur]) {
        result.chain.push_back(cur);
    }

    return result;
}

}  // namespace depres
