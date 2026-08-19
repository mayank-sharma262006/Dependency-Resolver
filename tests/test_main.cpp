// Lightweight assert-based test suite (no external framework).
// Each test_* function runs a scenario and uses CHECK() to assert; failures
// print a message and increment a global failure counter. main() reports a
// pass/fail summary and returns nonzero if anything failed, so this plugs
// into `ctest` via add_test() in CMakeLists.txt.

#include <algorithm>
#include <iostream>
#include <sstream>
#include <string>

#include "depres/critical_path.hpp"
#include "depres/generator.hpp"
#include "depres/incremental.hpp"
#include "depres/kahn.hpp"
#include "depres/parser.hpp"
#include "depres/tarjan.hpp"

namespace {

int g_checks = 0;
int g_failures = 0;

}  // namespace

#define CHECK(cond)                                                          \
    do {                                                                     \
        ++g_checks;                                                         \
        if (!(cond)) {                                                       \
            ++g_failures;                                                    \
            std::cerr << "  FAIL " << __FILE__ << ":" << __LINE__ << ": "    \
                      << #cond << "\n";                                      \
        }                                                                    \
    } while (0)

using depres::Graph;
using depres::parseManifest;
using depres::ParseResult;

// ---- parser tests ----

void test_empty_input() {
    std::cout << "test_empty_input\n";
    std::istringstream in("");
    ParseResult r = parseManifest(in);
    CHECK(r.graph.size() == 0);
    CHECK(r.warnings.empty());
}

void test_linear_chain() {
    std::cout << "test_linear_chain\n";
    std::istringstream in("a: b\nb: c\nc:\n");
    ParseResult r = parseManifest(in);
    CHECK(r.graph.size() == 3);
    CHECK(r.graph.neighbors(r.graph.idOf("a")).size() == 1);
    CHECK(r.graph.neighbors(r.graph.idOf("a"))[0] == r.graph.idOf("b"));
    CHECK(r.graph.neighbors(r.graph.idOf("c")).empty());
}

void test_diamond() {
    std::cout << "test_diamond\n";
    // a depends on b and c; both b and c depend on d.
    std::istringstream in("a: b c\nb: d\nc: d\nd:\n");
    ParseResult r = parseManifest(in);
    CHECK(r.graph.size() == 4);
    CHECK(r.graph.neighbors(r.graph.idOf("a")).size() == 2);
    CHECK(r.graph.neighbors(r.graph.idOf("b"))[0] == r.graph.idOf("d"));
    CHECK(r.graph.neighbors(r.graph.idOf("c"))[0] == r.graph.idOf("d"));
}

void test_dependency_only_package() {
    std::cout << "test_dependency_only_package\n";
    // "b" never appears on the left of a colon but must still become a node.
    std::istringstream in("a: b\n");
    ParseResult r = parseManifest(in);
    CHECK(r.graph.size() == 2);
    CHECK(r.graph.hasNode("b"));
    CHECK(r.graph.neighbors(r.graph.idOf("b")).empty());
}

void test_duplicate_edges_deduplicated() {
    std::cout << "test_duplicate_edges_deduplicated\n";
    std::istringstream in("a: b b b\n");
    ParseResult r = parseManifest(in);
    CHECK(r.graph.neighbors(r.graph.idOf("a")).size() == 1);
}

void test_malformed_lines_skipped_gracefully() {
    std::cout << "test_malformed_lines_skipped_gracefully\n";
    std::istringstream in("a: b\nthis line has no colon\n: b\na: b\n");
    ParseResult r = parseManifest(in);
    // 2 malformed lines: "no colon" and empty package name before ':'.
    CHECK(r.warnings.size() == 2);
    CHECK(r.graph.size() == 2);  // a, b — parsing continued after errors
}

void test_blank_lines_and_comments_ignored() {
    std::cout << "test_blank_lines_and_comments_ignored\n";
    std::istringstream in("# a comment\n\na: b\n   \n");
    ParseResult r = parseManifest(in);
    CHECK(r.graph.size() == 2);
    CHECK(r.warnings.empty());
}

// ---- Tarjan / cycle detection tests ----

void test_tarjan_dag_has_no_cycle() {
    std::cout << "test_tarjan_dag_has_no_cycle\n";
    std::istringstream in("a: b c\nb: d\nc: d\nd:\n");
    ParseResult r = parseManifest(in);
    depres::TarjanResult t = depres::tarjanSCC(r.graph);
    CHECK(!depres::hasCycle(r.graph, t));
    // DAG with 4 nodes -> 4 singleton SCCs.
    CHECK(t.sccs.size() == 4);
}

void test_tarjan_detects_simple_cycle() {
    std::cout << "test_tarjan_detects_simple_cycle\n";
    // a -> b -> c -> a is a 3-cycle; d -> a hangs off it but isn't part of it.
    std::istringstream in("a: b\nb: c\nc: a\nd: a\n");
    ParseResult r = parseManifest(in);
    depres::TarjanResult t = depres::tarjanSCC(r.graph);
    CHECK(depres::hasCycle(r.graph, t));

    auto cycles = depres::extractCycles(r.graph, t);
    bool foundThreeCycle = false;
    for (const auto& cycle : cycles) {
        if (cycle.size() == 4) foundThreeCycle = true;  // a,b,c,a closes the loop
    }
    CHECK(foundThreeCycle);
}

void test_tarjan_detects_self_loop() {
    std::cout << "test_tarjan_detects_self_loop\n";
    std::istringstream in("a: a\nb:\n");
    ParseResult r = parseManifest(in);
    depres::TarjanResult t = depres::tarjanSCC(r.graph);
    CHECK(depres::hasCycle(r.graph, t));

    auto cycles = depres::extractCycles(r.graph, t);
    bool foundSelfLoop = false;
    for (const auto& cycle : cycles) {
        if (cycle.size() == 2 && cycle[0] == cycle[1]) foundSelfLoop = true;
    }
    CHECK(foundSelfLoop);
}

void test_tarjan_disconnected_graph() {
    std::cout << "test_tarjan_disconnected_graph\n";
    // Two unrelated chains, no edges between them.
    std::istringstream in("a: b\nc: d\n");
    ParseResult r = parseManifest(in);
    depres::TarjanResult t = depres::tarjanSCC(r.graph);
    CHECK(!depres::hasCycle(r.graph, t));
    CHECK(t.sccs.size() == 4);
}

// ---- Kahn's algorithm tests ----

// A build order is valid iff it contains every node exactly once and, for
// every edge u -> v (u depends on v), v appears strictly before u.
bool isValidBuildOrder(const Graph& g, const depres::KahnResult& kahn) {
    if (kahn.order.size() != static_cast<size_t>(g.size())) return false;

    std::vector<int> position(g.size(), -1);
    for (size_t i = 0; i < kahn.order.size(); ++i) position[kahn.order[i]] = static_cast<int>(i);

    for (int u = 0; u < g.size(); ++u) {
        for (int v : g.neighbors(u)) {
            if (position[v] >= position[u]) return false;
        }
    }
    return true;
}

void test_kahn_linear_chain() {
    std::cout << "test_kahn_linear_chain\n";
    std::istringstream in("a: b\nb: c\nc:\n");
    ParseResult r = parseManifest(in);
    depres::KahnResult k = depres::kahnTopologicalSort(r.graph);
    CHECK(isValidBuildOrder(r.graph, k));
    // Only one valid order exists for a strict chain: c, b, a.
    CHECK(k.order.size() == 3);
    CHECK(r.graph.nameOf(k.order[0]) == "c");
    CHECK(r.graph.nameOf(k.order[1]) == "b");
    CHECK(r.graph.nameOf(k.order[2]) == "a");
}

void test_kahn_diamond() {
    std::cout << "test_kahn_diamond\n";
    std::istringstream in("a: b c\nb: d\nc: d\nd:\n");
    ParseResult r = parseManifest(in);
    depres::KahnResult k = depres::kahnTopologicalSort(r.graph);
    CHECK(isValidBuildOrder(r.graph, k));
    CHECK(r.graph.nameOf(k.order[0]) == "d");   // d has no deps, must be first
    CHECK(r.graph.nameOf(k.order.back()) == "a");  // a depends on everything, must be last
}

void test_kahn_disconnected_graph() {
    std::cout << "test_kahn_disconnected_graph\n";
    std::istringstream in("a: b\nc: d\n");
    ParseResult r = parseManifest(in);
    depres::KahnResult k = depres::kahnTopologicalSort(r.graph);
    CHECK(isValidBuildOrder(r.graph, k));
}

void test_kahn_empty_graph() {
    std::cout << "test_kahn_empty_graph\n";
    std::istringstream in("");
    ParseResult r = parseManifest(in);
    depres::KahnResult k = depres::kahnTopologicalSort(r.graph);
    CHECK(k.order.empty());
}

// ---- critical-path tests ----

void test_critical_path_linear_chain() {
    std::cout << "test_critical_path_linear_chain\n";
    std::istringstream in("a: b\nb: c\nc:\n");
    ParseResult r = parseManifest(in);
    depres::KahnResult k = depres::kahnTopologicalSort(r.graph);
    depres::CriticalPathResult cp = depres::longestPath(r.graph, k);
    CHECK(cp.length == 3);
    CHECK(cp.chain.size() == 3);
    CHECK(r.graph.nameOf(cp.chain[0]) == "a");
    CHECK(r.graph.nameOf(cp.chain[1]) == "b");
    CHECK(r.graph.nameOf(cp.chain[2]) == "c");
}

void test_critical_path_diamond_picks_longer_side() {
    std::cout << "test_critical_path_diamond_picks_longer_side\n";
    // a -> b -> d (longer side) and a -> c -> d (same length here);
    // add an extra hop on the b side so it's the unique longest chain.
    std::istringstream in("a: b c\nb: e\ne: d\nc: d\nd:\n");
    ParseResult r = parseManifest(in);
    depres::KahnResult k = depres::kahnTopologicalSort(r.graph);
    depres::CriticalPathResult cp = depres::longestPath(r.graph, k);
    // a -> b -> e -> d is 4 packages deep; a -> c -> d is only 3.
    CHECK(cp.length == 4);
    CHECK(r.graph.nameOf(cp.chain.front()) == "a");
    CHECK(r.graph.nameOf(cp.chain.back()) == "d");
}

void test_critical_path_disconnected_graph() {
    std::cout << "test_critical_path_disconnected_graph\n";
    // Two chains of different depth; the longer one should win overall.
    std::istringstream in("a: b\nx: y\ny: z\nz:\n");
    ParseResult r = parseManifest(in);
    depres::KahnResult k = depres::kahnTopologicalSort(r.graph);
    depres::CriticalPathResult cp = depres::longestPath(r.graph, k);
    CHECK(cp.length == 3);
    CHECK(r.graph.nameOf(cp.chain.front()) == "x");
}

void test_critical_path_empty_graph() {
    std::cout << "test_critical_path_empty_graph\n";
    std::istringstream in("");
    ParseResult r = parseManifest(in);
    depres::KahnResult k = depres::kahnTopologicalSort(r.graph);
    depres::CriticalPathResult cp = depres::longestPath(r.graph, k);
    CHECK(cp.length == 0);
    CHECK(cp.chain.empty());
}

// ---- incremental rebuild tests ----

std::vector<std::string> affectedNames(const Graph& g, int changedId) {
    std::vector<int> ids = depres::affectedByChange(g, changedId);
    std::vector<std::string> names;
    for (int id : ids) names.push_back(g.nameOf(id));
    std::sort(names.begin(), names.end());
    return names;
}

void test_incremental_base_dependency_affects_whole_chain() {
    std::cout << "test_incremental_base_dependency_affects_whole_chain\n";
    std::istringstream in("a: b\nb: c\nc:\n");
    ParseResult r = parseManifest(in);
    // c is the base dependency; changing it should affect a, b, and c itself.
    auto names = affectedNames(r.graph, r.graph.idOf("c"));
    CHECK(names.size() == 3);
}

void test_incremental_leaf_of_dependency_tree_affects_only_itself() {
    std::cout << "test_incremental_leaf_of_dependency_tree_affects_only_itself\n";
    std::istringstream in("a: b\nb: c\nc:\n");
    ParseResult r = parseManifest(in);
    // a depends on nothing depends on a; only a itself must rebuild.
    auto names = affectedNames(r.graph, r.graph.idOf("a"));
    CHECK(names.size() == 1);
    CHECK(names[0] == "a");
}

void test_incremental_diamond_shared_dependency() {
    std::cout << "test_incremental_diamond_shared_dependency\n";
    std::istringstream in("a: b c\nb: d\nc: d\nd:\n");
    ParseResult r = parseManifest(in);
    // d is shared by both branches; changing it must rebuild everything.
    auto names = affectedNames(r.graph, r.graph.idOf("d"));
    CHECK(names.size() == 4);
}

void test_incremental_disconnected_graph_stays_isolated() {
    std::cout << "test_incremental_disconnected_graph_stays_isolated\n";
    std::istringstream in("a: b\nc: d\n");
    ParseResult r = parseManifest(in);
    // Changing d must not affect the unrelated a/b component.
    auto names = affectedNames(r.graph, r.graph.idOf("d"));
    CHECK(names.size() == 2);
    CHECK(names[0] == "c");
    CHECK(names[1] == "d");
}

// ---- synthetic DAG generator test ----

void test_generator_produces_acyclic_graph_of_requested_size() {
    std::cout << "test_generator_produces_acyclic_graph_of_requested_size\n";
    depres::Graph g = depres::generateSyntheticDag(500, 2000);
    CHECK(g.size() == 500);

    depres::TarjanResult t = depres::tarjanSCC(g);
    CHECK(!depres::hasCycle(g, t));

    int edgeCount = 0;
    for (int v = 0; v < g.size(); ++v) edgeCount += static_cast<int>(g.neighbors(v).size());
    CHECK(edgeCount > 0 && edgeCount <= 2000);
}

int main() {
    test_empty_input();
    test_linear_chain();
    test_diamond();
    test_dependency_only_package();
    test_duplicate_edges_deduplicated();
    test_malformed_lines_skipped_gracefully();
    test_blank_lines_and_comments_ignored();

    test_tarjan_dag_has_no_cycle();
    test_tarjan_detects_simple_cycle();
    test_tarjan_detects_self_loop();
    test_tarjan_disconnected_graph();

    test_kahn_linear_chain();
    test_kahn_diamond();
    test_kahn_disconnected_graph();
    test_kahn_empty_graph();

    test_critical_path_linear_chain();
    test_critical_path_diamond_picks_longer_side();
    test_critical_path_disconnected_graph();
    test_critical_path_empty_graph();

    test_incremental_base_dependency_affects_whole_chain();
    test_incremental_leaf_of_dependency_tree_affects_only_itself();
    test_incremental_diamond_shared_dependency();
    test_incremental_disconnected_graph_stays_isolated();

    test_generator_produces_acyclic_graph_of_requested_size();

    std::cout << "\n" << (g_checks - g_failures) << "/" << g_checks << " checks passed\n";
    return g_failures == 0 ? 0 : 1;
}
