#include "depres/graph.hpp"

#include <algorithm>

namespace depres {

int Graph::getOrCreateId(const std::string& name) {
    auto it = ids_.find(name);
    if (it != ids_.end()) return it->second;

    int id = static_cast<int>(names_.size());
    ids_.emplace(name, id);
    names_.push_back(name);
    adj_.emplace_back();
    return id;
}

void Graph::addEdge(int from, int to) {
    auto& row = adj_[from];
    if (std::find(row.begin(), row.end(), to) != row.end()) return;  // dedupe
    row.push_back(to);
}

std::vector<std::vector<int>> Graph::transposeAdjacency() const {
    std::vector<std::vector<int>> reversed(adj_.size());
    for (int u = 0; u < size(); ++u) {
        for (int v : adj_[u]) {
            reversed[v].push_back(u);
        }
    }
    return reversed;
}

}  // namespace depres
