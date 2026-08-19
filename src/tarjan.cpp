#include "depres/tarjan.hpp"

#include <algorithm>
#include <iostream>

namespace depres {

namespace {

// One frame of the simulated recursion: which node we're visiting, and how
// far through its neighbor list we've gotten so far.
struct Frame {
    int node;
    size_t nextEdge;
};

}  // namespace

TarjanResult tarjanSCC(const Graph& g, bool verbose) {
    const int n = g.size();
    TarjanResult result;
    result.componentOf.assign(n, -1);

    std::vector<int> disc(n, -1);
    std::vector<int> low(n, -1);
    std::vector<bool> onStack(n, false);
    std::vector<int> nodeStack;  // the "stack" from the textbook algorithm
    nodeStack.reserve(n);

    int indexCounter = 0;
    std::vector<Frame> work;  // explicit call stack, replaces recursion

    for (int start = 0; start < n; ++start) {
        if (disc[start] != -1) continue;

        work.push_back({start, 0});
        while (!work.empty()) {
            Frame& top = work.back();
            int v = top.node;

            if (top.nextEdge == 0) {
                disc[v] = low[v] = indexCounter++;
                nodeStack.push_back(v);
                onStack[v] = true;
                if (verbose) {
                    std::cout << "[tarjan] visit " << g.nameOf(v) << " disc=" << disc[v]
                              << " low=" << low[v] << "\n";
                }
            }

            const auto& neighbors = g.neighbors(v);
            if (top.nextEdge < neighbors.size()) {
                int w = neighbors[top.nextEdge];
                ++top.nextEdge;  // NOTE: invalidates `top` on next work.push_back below

                if (disc[w] == -1) {
                    work.push_back({w, 0});
                } else if (onStack[w]) {
                    low[v] = std::min(low[v], disc[w]);
                    if (verbose) {
                        std::cout << "[tarjan]   back-edge " << g.nameOf(v) << " -> "
                                  << g.nameOf(w) << ", low[" << g.nameOf(v)
                                  << "]=" << low[v] << "\n";
                    }
                }
                continue;
            }

            // All neighbors processed: v is done. Fold its lowlink into its
            // parent's, then pop the frame.
            work.pop_back();
            if (!work.empty()) {
                int parent = work.back().node;
                low[parent] = std::min(low[parent], low[v]);
            }

            if (low[v] == disc[v]) {
                std::vector<int> scc;
                int componentIndex = static_cast<int>(result.sccs.size());
                while (true) {
                    int w = nodeStack.back();
                    nodeStack.pop_back();
                    onStack[w] = false;
                    result.componentOf[w] = componentIndex;
                    scc.push_back(w);
                    if (w == v) break;
                }
                if (verbose) {
                    std::cout << "[tarjan] SCC root " << g.nameOf(v) << " -> {";
                    for (size_t i = 0; i < scc.size(); ++i) {
                        std::cout << g.nameOf(scc[i]) << (i + 1 < scc.size() ? ", " : "");
                    }
                    std::cout << "}\n";
                }
                result.sccs.push_back(std::move(scc));
            }
        }
    }

    return result;
}

bool hasCycle(const Graph& g, const TarjanResult& result) {
    for (const auto& scc : result.sccs) {
        if (scc.size() > 1) return true;
        int v = scc[0];
        for (int w : g.neighbors(v)) {
            if (w == v) return true;  // self-loop
        }
    }
    return false;
}

std::vector<std::vector<int>> extractCycles(const Graph& g, const TarjanResult& result) {
    std::vector<std::vector<int>> cycles;

    for (const auto& scc : result.sccs) {
        int v0 = scc[0];

        if (scc.size() == 1) {
            bool selfLoop = false;
            for (int w : g.neighbors(v0)) {
                if (w == v0) selfLoop = true;
            }
            if (selfLoop) cycles.push_back({v0, v0});
            continue;
        }

        // scc.size() > 1: the induced subgraph is strongly connected, so a
        // plain DFS restricted to this SCC is guaranteed to hit a node
        // that's still on the current path, giving us a real cycle. We walk
        // parent pointers back from that repeat to reconstruct it.
        std::vector<char> inScc(g.size(), 0);
        for (int v : scc) inScc[v] = 1;

        std::vector<int> parent(g.size(), -1);
        std::vector<char> state(g.size(), 0);  // 0=unvisited, 1=on path, 2=done
        std::vector<Frame> work;
        work.push_back({v0, 0});
        state[v0] = 1;

        std::vector<int> cyclePath;
        while (!work.empty() && cyclePath.empty()) {
            Frame& top = work.back();
            int v = top.node;
            const auto& neighbors = g.neighbors(v);

            bool advanced = false;
            while (top.nextEdge < neighbors.size()) {
                int w = neighbors[top.nextEdge];
                ++top.nextEdge;
                if (!inScc[w]) continue;

                if (state[w] == 1) {
                    // Found the closing edge v -> w back to an ancestor on
                    // the current path. Reconstruct w -> ... -> v -> w.
                    cyclePath.push_back(w);
                    int cur = v;
                    while (cur != w) {
                        cyclePath.push_back(cur);
                        cur = parent[cur];
                    }
                    cyclePath.push_back(w);
                    std::reverse(cyclePath.begin(), cyclePath.end());
                    break;
                }
                if (state[w] == 0) {
                    state[w] = 1;
                    parent[w] = v;
                    work.push_back({w, 0});
                    advanced = true;
                    break;
                }
                // state[w] == 2 (done, not on current path): ignore, keep scanning.
            }

            if (!cyclePath.empty()) break;
            if (advanced) continue;

            if (top.nextEdge >= neighbors.size()) {
                state[v] = 2;
                work.pop_back();
            }
        }

        cycles.push_back(std::move(cyclePath));
    }

    return cycles;
}

}  // namespace depres
