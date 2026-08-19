#include "depres/benchmark.hpp"

#include <chrono>
#include <iomanip>
#include <iostream>

#include "depres/critical_path.hpp"
#include "depres/generator.hpp"
#include "depres/incremental.hpp"
#include "depres/kahn.hpp"
#include "depres/tarjan.hpp"

namespace depres {

namespace {
using Clock = std::chrono::steady_clock;
using MilliDuration = std::chrono::duration<double, std::milli>;
}  // namespace

BenchmarkResult runBenchmark(int numNodes, int numEdges) {
    Graph g = generateSyntheticDag(numNodes, numEdges);

    BenchmarkResult result;
    result.numNodes = g.size();
    for (int v = 0; v < g.size(); ++v) {
        result.numEdges += static_cast<int>(g.neighbors(v).size());
    }

    auto t0 = Clock::now();
    tarjanSCC(g);
    auto t1 = Clock::now();
    result.tarjanMs = MilliDuration(t1 - t0).count();

    KahnResult kahn = kahnTopologicalSort(g);
    auto t2 = Clock::now();
    result.kahnMs = MilliDuration(t2 - t1).count();

    longestPath(g, kahn);
    auto t3 = Clock::now();
    result.criticalPathMs = MilliDuration(t3 - t2).count();

    // pkg0 is the most "foundational" node the generator can produce (every
    // edge points toward lower ids), so it tends to have the largest
    // transitive-dependent set — a representative worst case to time.
    if (g.size() > 0) {
        affectedByChange(g, 0);
    }
    auto t4 = Clock::now();
    result.incrementalMs = MilliDuration(t4 - t3).count();

    return result;
}

void printBenchmarkResult(const BenchmarkResult& result) {
    std::cout << std::fixed << std::setprecision(3);
    std::cout << "synthetic DAG: " << result.numNodes << " nodes, " << result.numEdges
              << " edges\n\n";
    std::cout << "  Tarjan's SCC (cycle detection): " << result.tarjanMs << " ms\n";
    std::cout << "  Kahn's algorithm (build order):  " << result.kahnMs << " ms\n";
    std::cout << "  Critical-path DP:                " << result.criticalPathMs << " ms\n";
    std::cout << "  Incremental rebuild (BFS):        " << result.incrementalMs << " ms\n";
    std::cout << "  ------------------------------------------\n";
    std::cout << "  total:                            "
              << (result.tarjanMs + result.kahnMs + result.criticalPathMs + result.incrementalMs)
              << " ms\n";
}

}  // namespace depres
