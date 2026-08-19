#include "depres/generator.hpp"

#include <algorithm>
#include <random>
#include <string>

namespace depres {

Graph generateSyntheticDag(int numNodes, int numEdges, unsigned seed) {
    Graph g;
    for (int i = 0; i < numNodes; ++i) {
        g.getOrCreateId("pkg" + std::to_string(i));
    }
    if (numNodes < 2) return g;

    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> pick(0, numNodes - 1);

    int edgesAdded = 0;
    int maxAttempts = numEdges * 20 + 1000;  // generous budget so dedup collisions don't stall
    for (int attempt = 0; attempt < maxAttempts && edgesAdded < numEdges; ++attempt) {
        int a = pick(rng);
        int b = pick(rng);
        if (a == b) continue;
        int lower = std::min(a, b);
        int higher = std::max(a, b);

        size_t before = g.neighbors(higher).size();
        g.addEdge(higher, lower);  // higher-id package depends on lower-id package
        if (g.neighbors(higher).size() > before) ++edgesAdded;
    }

    return g;
}

}  // namespace depres
