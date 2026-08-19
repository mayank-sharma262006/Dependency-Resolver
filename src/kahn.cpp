#include "depres/kahn.hpp"

#include <iostream>
#include <queue>

namespace depres {

KahnResult kahnTopologicalSort(const Graph& g, bool verbose) {
    const int n = g.size();
    std::vector<std::vector<int>> dependentsOf = g.transposeAdjacency();

    std::vector<int> remaining(n);
    for (int x = 0; x < n; ++x) remaining[x] = static_cast<int>(g.neighbors(x).size());

    std::queue<int> ready;
    for (int x = 0; x < n; ++x) {
        if (remaining[x] == 0) ready.push(x);
    }

    if (verbose) {
        std::cout << "[kahn] initial remaining-dependency counts:\n";
        for (int x = 0; x < n; ++x) {
            std::cout << "[kahn]   " << g.nameOf(x) << ": " << remaining[x] << "\n";
        }
        std::cout << "[kahn] initial ready queue: {";
        std::queue<int> preview = ready;
        bool first = true;
        while (!preview.empty()) {
            if (!first) std::cout << ", ";
            std::cout << g.nameOf(preview.front());
            preview.pop();
            first = false;
        }
        std::cout << "}\n";
    }

    KahnResult result;
    result.order.reserve(n);

    while (!ready.empty()) {
        int v = ready.front();
        ready.pop();
        result.order.push_back(v);
        if (verbose) {
            std::cout << "[kahn] dequeue " << g.nameOf(v) << " -> order position "
                      << result.order.size() - 1 << "\n";
        }

        for (int dependent : dependentsOf[v]) {
            --remaining[dependent];
            if (verbose) {
                std::cout << "[kahn]   " << g.nameOf(dependent) << " remaining="
                          << remaining[dependent] << "\n";
            }
            if (remaining[dependent] == 0) {
                ready.push(dependent);
                if (verbose) {
                    std::cout << "[kahn]   enqueue " << g.nameOf(dependent) << "\n";
                }
            }
        }
    }

    return result;
}

}  // namespace depres
