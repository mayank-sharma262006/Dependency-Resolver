#pragma once

#include <vector>

#include "depres/graph.hpp"

namespace depres {

struct KahnResult {
    // Build order: packages appear only after every package they depend on.
    // Precondition: `g` is acyclic (run tarjanSCC + hasCycle first). On a
    // cyclic graph, nodes inside the cycle never reach a remaining-count of
    // zero, so order.size() < g.size() — callers shouldn't reach this path.
    std::vector<int> order;
};

// Kahn's algorithm (BFS-based topological sort), adapted for "edge u -> v
// means u depends on v" (so v must be built first, i.e. v precedes u in the
// output — the reverse of the textbook "u before v" convention).
// Approach: track, per node, `remaining` = the number of not-yet-built
// dependencies (its out-degree in the dependency graph). Seed a queue with
// every node that already has remaining == 0 (no dependencies at all).
// Repeatedly dequeue a node, append it to the build order, then for every
// package that depends on it, decrement that package's `remaining` count —
// enqueueing it once it hits zero. This walks the transpose graph (the
// "who depends on me" edges) to find those dependents.
// Time: O(V + E). Space: O(V).
KahnResult kahnTopologicalSort(const Graph& g, bool verbose = false);

}  // namespace depres
