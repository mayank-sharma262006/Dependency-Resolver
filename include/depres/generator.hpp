#pragma once

#include "depres/graph.hpp"

namespace depres {

// Generates a synthetic DAG named pkg0..pkg{numNodes-1} for benchmarking.
// Every edge goes from a higher-numbered node to a lower-numbered one
// (pkgV depends on pkgU, V > U), which trivially guarantees acyclicity —
// no rejection sampling or post-hoc cycle check needed. Edges are chosen
// uniformly at random and deduplicated (via Graph::addEdge), so the actual
// edge count can come in slightly under `numEdges` if collisions eat into
// the attempt budget; that's fine for benchmarking purposes.
// `seed` makes generation reproducible across runs.
Graph generateSyntheticDag(int numNodes, int numEdges, unsigned seed = 42);

}  // namespace depres
