#include <exception>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "depres/benchmark.hpp"
#include "depres/critical_path.hpp"
#include "depres/incremental.hpp"
#include "depres/kahn.hpp"
#include "depres/parser.hpp"
#include "depres/tarjan.hpp"

namespace {

int runBenchmarkMode(int numNodes, int numEdges) {
    std::cout << "running benchmark...\n\n";
    depres::BenchmarkResult result = depres::runBenchmark(numNodes, numEdges);
    depres::printBenchmarkResult(result);
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);

    bool verbose = false;
    bool benchmark = false;
    int benchmarkNodes = 10000;
    int benchmarkEdges = 50000;
    std::string manifestPath;
    std::string changedPackage;
    bool wantChanged = false;

    for (size_t i = 0; i < args.size(); ++i) {
        const std::string& arg = args[i];
        if (arg == "--verbose") {
            verbose = true;
        } else if (arg == "--benchmark") {
            benchmark = true;
        } else if (arg == "--nodes" || arg == "--edges") {
            if (i + 1 >= args.size()) {
                std::cerr << "error: " << arg << " requires a number\n";
                return 1;
            }
            int& target = (arg == "--nodes") ? benchmarkNodes : benchmarkEdges;
            try {
                target = std::stoi(args[++i]);
            } catch (const std::exception&) {
                std::cerr << "error: " << arg << " expects an integer, got \"" << args[i]
                           << "\"\n";
                return 1;
            }
        } else if (arg == "--changed") {
            if (i + 1 >= args.size()) {
                std::cerr << "error: --changed requires a package name\n";
                return 1;
            }
            changedPackage = args[++i];
            wantChanged = true;
        } else if (manifestPath.empty()) {
            manifestPath = arg;
        }
    }

    if (benchmark) {
        return runBenchmarkMode(benchmarkNodes, benchmarkEdges);
    }

    if (manifestPath.empty()) {
        std::cerr << "usage: depres <manifest-file> [--verbose] [--changed <package>]\n"
                   << "       depres --benchmark [--nodes N] [--edges M]\n";
        return 1;
    }

    std::ifstream file(manifestPath);
    if (!file) {
        std::cerr << "error: could not open \"" << manifestPath << "\"\n";
        return 1;
    }

    depres::ParseResult parsed = depres::parseManifest(file);
    for (const auto& warning : parsed.warnings) {
        std::cerr << "warning: " << warning << "\n";
    }

    const depres::Graph& g = parsed.graph;
    std::cout << g.size() << " packages parsed.\n";

    depres::TarjanResult tarjan = depres::tarjanSCC(g, verbose);

    if (depres::hasCycle(g, tarjan)) {
        std::cerr << "\nerror: circular dependencies detected:\n";
        for (const auto& cycle : depres::extractCycles(g, tarjan)) {
            if (cycle.empty()) continue;  // this SCC wasn't a cycle
            std::cerr << "  ";
            for (size_t i = 0; i < cycle.size(); ++i) {
                std::cerr << g.nameOf(cycle[i]);
                if (i + 1 < cycle.size()) std::cerr << " -> ";
            }
            std::cerr << "\n";
        }
        return 1;
    }

    std::cout << "no cycles detected.\n\n";

    depres::KahnResult kahn = depres::kahnTopologicalSort(g, verbose);

    // --changed short-circuits the full report: the caller wants a focused,
    // scriptable answer ("what do I need to rebuild"), not the whole graph
    // summary.
    if (wantChanged) {
        if (!g.hasNode(changedPackage)) {
            std::cerr << "error: unknown package \"" << changedPackage << "\"\n";
            return 1;
        }

        std::vector<int> affected =
            depres::affectedByChange(g, g.idOf(changedPackage), verbose);
        std::vector<char> isAffected(g.size(), 0);
        for (int id : affected) isAffected[id] = 1;

        std::cout << "packages that must rebuild (" << affected.size()
                  << ") due to change in \"" << changedPackage << "\":\n";
        // Print in build order so the list is itself a valid rebuild sequence.
        for (int id : kahn.order) {
            if (isAffected[id]) std::cout << "  " << g.nameOf(id) << "\n";
        }
        return 0;
    }

    std::cout << "build order:\n";
    for (size_t i = 0; i < kahn.order.size(); ++i) {
        std::cout << "  " << (i + 1) << ". " << g.nameOf(kahn.order[i]) << "\n";
    }

    depres::CriticalPathResult critical = depres::longestPath(g, kahn, verbose);
    std::cout << "\ncritical path: " << critical.length << " packages deep\n";
    if (!critical.chain.empty()) {
        std::cout << "  ";
        for (size_t i = 0; i < critical.chain.size(); ++i) {
            std::cout << g.nameOf(critical.chain[i]);
            if (i + 1 < critical.chain.size()) std::cout << " -> ";
        }
        std::cout << "\n";
    }

    return 0;
}
