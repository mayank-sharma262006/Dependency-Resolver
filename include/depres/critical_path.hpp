#pragma once

#include <vector>

#include "depres/graph.hpp"
#include "depres/kahn.hpp"

namespace depres {

struct CriticalPathResult {
    int length = 0;            // number of packages in the longest dependency chain
    std::vector<int> chain;    // node ids, edge-direction order: chain[i] depends on chain[i+1]
};

// Longest path in the DAG (the "critical path": the deepest chain of
// dependencies any single package sits on top of), via dynamic programming
// over a topological order.
// dist[v] = length, in packages, of the longest dependency chain ending at
// v = 1 if v has no dependencies, else 1 + max(dist[dep]) over v's direct
// dependencies. Processing nodes in Kahn's build order (dependencies before
// dependents) guarantees dist[dep] is already known for every dependency of
// v by the time v is processed. A parent pointer records which dependency
// achieved the max, so the actual chain can be reconstructed afterward, not
// just its length.
// Time: O(V + E). Space: O(V).
// Precondition: `buildOrder` came from an acyclic graph (this is a DAG-only
// notion — a cycle has no longest path).
CriticalPathResult longestPath(const Graph& g, const KahnResult& buildOrder, bool verbose = false);

}  // namespace depres
