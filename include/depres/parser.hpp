#pragma once

#include <istream>
#include <string>
#include <vector>

#include "depres/graph.hpp"

namespace depres {

struct ParseResult {
    Graph graph;
    std::vector<std::string> warnings;  // one entry per skipped/malformed line
};

// Parses a manifest where each line is `package: dep1 dep2 dep3`.
// Rules:
//   - Blank lines and lines starting with '#' are ignored.
//   - A package with no dependencies is written as `package:`.
//   - Duplicate edges are silently deduplicated.
//   - A package that only ever appears as a dependency (never left of a
//     colon) is still added to the graph as a node with no outgoing edges.
//   - Lines with no colon, or an empty package name, are malformed: they are
//     skipped and recorded in ParseResult::warnings rather than aborting the
//     whole parse.
ParseResult parseManifest(std::istream& in);

}  // namespace depres
