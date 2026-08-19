#include "depres/parser.hpp"

#include <sstream>

namespace depres {

namespace {

std::string trim(const std::string& s) {
    size_t start = s.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    size_t end = s.find_last_not_of(" \t\r\n");
    return s.substr(start, end - start + 1);
}

}  // namespace

ParseResult parseManifest(std::istream& in) {
    ParseResult result;
    std::string rawLine;
    int lineNo = 0;

    while (std::getline(in, rawLine)) {
        ++lineNo;
        std::string line = trim(rawLine);

        if (line.empty() || line[0] == '#') continue;

        size_t colonPos = line.find(':');
        if (colonPos == std::string::npos) {
            result.warnings.push_back(
                "line " + std::to_string(lineNo) + ": missing ':' — skipped (\"" + line + "\")");
            continue;
        }

        std::string pkgName = trim(line.substr(0, colonPos));
        if (pkgName.empty()) {
            result.warnings.push_back(
                "line " + std::to_string(lineNo) + ": empty package name — skipped");
            continue;
        }
        if (pkgName.find_first_of(" \t") != std::string::npos) {
            result.warnings.push_back(
                "line " + std::to_string(lineNo) + ": package name \"" + pkgName +
                "\" contains whitespace — skipped");
            continue;
        }

        int pkgId = result.graph.getOrCreateId(pkgName);

        std::string depsStr = line.substr(colonPos + 1);
        std::istringstream depsStream(depsStr);
        std::string dep;
        while (depsStream >> dep) {
            int depId = result.graph.getOrCreateId(dep);
            result.graph.addEdge(pkgId, depId);
        }
    }

    return result;
}

}  // namespace depres
