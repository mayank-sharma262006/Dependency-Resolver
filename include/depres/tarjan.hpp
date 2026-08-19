#pragma once

#include <vector>

#include "depres/graph.hpp"

namespace depres {

struct TarjanResult {
    // Strongly connected components, each as a list of node ids.
    // Emitted in reverse topological order of the condensation graph (the
    // first SCC finished is a "sink" — it has no outgoing edges to any
    // other SCC).
    std::vector<std::vector<int>> sccs;

    // node id -> index into `sccs`.
    std::vector<int> componentOf;
};

// Tarjan's strongly connected components algorithm.
// Approach: single DFS pass tracking, per node, a discovery index and a
// "lowlink" (the smallest discovery index reachable from that node via its
// DFS subtree, including at most one back/cross edge to a node still on the
// active stack). A node is the root of an SCC exactly when its lowlink
// equals its own discovery index; at that point every node above it on the
// stack belongs to the same SCC and gets popped off.
// The DFS is implemented iteratively with an explicit stack (rather than
// recursively) so it doesn't blow the call stack on the long dependency
// chains this tool is meant to handle (target: 10,000+ nodes).
// Time: O(V + E). Space: O(V).
TarjanResult tarjanSCC(const Graph& g, bool verbose = false);

// True if the graph has a circular dependency: any SCC with more than one
// node, or a single node with an edge to itself (a: a).
bool hasCycle(const Graph& g, const TarjanResult& result);

// For every SCC that constitutes a cycle (size > 1, or a self-loop), returns
// one concrete cycle through it as a sequence of node ids [n0, n1, ..., n0]
// (first and last entries equal, showing the loop closes). Used to report
// "here is an actual circular dependency chain" rather than just "these
// nodes are mutually entangled".
std::vector<std::vector<int>> extractCycles(const Graph& g, const TarjanResult& result);

}  // namespace depres
