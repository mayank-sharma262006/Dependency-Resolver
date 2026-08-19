#pragma once

namespace depres {

struct BenchmarkResult {
    int numNodes = 0;
    int numEdges = 0;      // actual edge count after generation (may be < requested)
    double tarjanMs = 0;
    double kahnMs = 0;
    double criticalPathMs = 0;
    double incrementalMs = 0;
};

// Generates a synthetic DAG of the requested size and times each of the
// four core algorithms on it, once each (these are all linear-time
// algorithms on graphs large enough that a single run's noise is small
// relative to total runtime, so repeated-trial averaging isn't needed).
BenchmarkResult runBenchmark(int numNodes, int numEdges);

void printBenchmarkResult(const BenchmarkResult& result);

}  // namespace depres
