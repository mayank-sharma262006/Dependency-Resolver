#pragma once

#include <string>
#include <unordered_map>
#include <vector>

namespace depres {

// Directed graph over packages, stored as an adjacency list.
// Edge u -> v means "package u depends on package v".
// Nodes are identified internally by dense integer ids [0, size()) so the
// algorithms can use plain std::vector-indexed state instead of maps.
class Graph {
public:
    // Returns the id for `name`, creating a new node (with no edges yet)
    // if this is the first time `name` has been seen.
    int getOrCreateId(const std::string& name);

    // Adds the edge from-depends-on-to. No-op if the edge already exists
    // (duplicate edges in the manifest are silently deduplicated).
    void addEdge(int from, int to);

    // Returns the reversed adjacency lists: an edge u -> v in this graph
    // becomes v -> u here. Used by Kahn's algorithm and the incremental-
    // rebuild BFS to walk "who depends on me" edges. Returns just the
    // adjacency structure (not a full Graph) since callers already have
    // this graph on hand for name/id lookups — copying the name table and
    // id map on every call would be pure overhead at 10k+ node scale.
    std::vector<std::vector<int>> transposeAdjacency() const;

    int size() const { return static_cast<int>(names_.size()); }

    const std::vector<int>& neighbors(int node) const { return adj_[node]; }
    const std::string& nameOf(int id) const { return names_[id]; }

    bool hasNode(const std::string& name) const { return ids_.find(name) != ids_.end(); }
    int idOf(const std::string& name) const { return ids_.at(name); }

    const std::vector<std::vector<int>>& adjacency() const { return adj_; }

private:
    std::vector<std::vector<int>> adj_;         // adj_[u] = neighbors of u
    std::vector<std::string> names_;            // id -> name
    std::unordered_map<std::string, int> ids_;  // name -> id
};

}  // namespace depres
