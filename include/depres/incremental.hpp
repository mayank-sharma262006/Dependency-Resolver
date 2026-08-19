#pragma once

#include <vector>

#include "depres/graph.hpp"

namespace depres {

// Finds every package that must rebuild when `changed` is modified: the
// package itself, plus every package that transitively depends on it
// (directly or through a chain of other packages).
// Approach: BFS over the transpose graph. Transposing turns "who does v
// depend on" edges into "who depends on v" edges, so a plain forward BFS
// from `changedId` on the transpose graph visits exactly the set of
// packages that transitively depend on the changed one.
// Time: O(V + E) worst case (visits every reachable node/edge once).
// Space: O(V).
std::vector<int> affectedByChange(const Graph& g, int changedId, bool verbose = false);

}  // namespace depres
