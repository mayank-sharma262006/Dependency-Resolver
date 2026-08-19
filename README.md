# depres — Dependency Resolver Engine

A CLI tool that models package dependencies as a directed graph and analyzes
it: cycle detection, build-order computation, critical-path analysis, and
incremental-rebuild impact. Written in C++17, no external dependencies.

## Build

Requires CMake 3.16+ and a C++17 compiler.

```sh
cmake -B build
cmake --build build
```

This produces two binaries in `build/`:

- `depres` — the CLI tool
- `depres_tests` — the test suite

Run the tests via ctest:

```sh
ctest --test-dir build --output-on-failure
```

## Input format

A manifest is a plain-text file, one package per line:

```
package: dep1 dep2 dep3
```

- `package` depends on `dep1`, `dep2`, and `dep3` — an edge `package -> depN`
  in the graph.
- A package with no dependencies is written with nothing after the colon:
  `package:`.
- A package that only ever appears as someone else's dependency (never to
  the left of a `:`) is still added to the graph, with no outgoing edges.
- Blank lines and lines starting with `#` are ignored.
- Duplicate dependencies on the same line are silently deduplicated.
- A line with no `:`, or an empty/whitespace-containing package name, is
  malformed: it's skipped with a warning printed to stderr, and parsing
  continues with the rest of the file.

Example (`examples/diamond.txt`):

```
app: libnetwork libui
libnetwork: libcore
libui: libcore
libcore:
```

## Usage

```sh
depres <manifest-file> [--verbose] [--changed <package>]
depres --benchmark [--nodes N] [--edges M]
```

| Flag | Effect |
|---|---|
| `--verbose` | Print intermediate algorithm state — Tarjan's discovery/low values, Kahn's in-degree table and queue, critical-path DP values, incremental BFS visits. |
| `--changed <package>` | Instead of the full report, print only the set of packages that must rebuild given a change to `<package>` (the package itself plus every transitive dependent), in valid rebuild order. |
| `--benchmark` | Generate a synthetic DAG and time each of the four core algorithms. |
| `--nodes N` | Node count for `--benchmark` (default 10,000). |
| `--edges M` | Edge count for `--benchmark` (default 50,000). |

The normal (non-`--benchmark`) pipeline is: parse → cycle check → build
order → critical path. If a cycle is found, the tool reports every circular
dependency chain and exits with status 1 before computing anything
downstream, since build order and critical path aren't defined on a cyclic
graph.

### Example: acyclic graph

```sh
$ depres examples/diamond.txt
4 packages parsed.
no cycles detected.

build order:
  1. libcore
  2. libnetwork
  3. libui
  4. app

critical path: 3 packages deep
  app -> libnetwork -> libcore
```

### Example: a cycle

```sh
$ depres examples/cycle.txt
4 packages parsed.

error: circular dependencies detected:
  c -> a -> b -> c
$ echo $?
1
```

### Example: incremental rebuild

```sh
$ depres examples/diamond.txt --changed libcore
4 packages parsed.
no cycles detected.

packages that must rebuild (4) due to change in "libcore":
  libcore
  libnetwork
  libui
  app
```

### Example: benchmark

```sh
$ depres --benchmark
running benchmark...

synthetic DAG: 10000 nodes, 50000 edges

  Tarjan's SCC (cycle detection): 0.931 ms
  Kahn's algorithm (build order):  2.640 ms
  Critical-path DP:                0.186 ms
  Incremental rebuild (BFS):        2.300 ms
  ------------------------------------------
  total:                            6.057 ms
```

More manifests to try: `examples/linear.txt` (a straight chain),
`examples/disconnected.txt` (two unrelated components).

## Algorithms

Each lives in its own module under `include/depres/` / `src/`, with a
complexity comment in the header:

| Algorithm | File | Purpose | Time |
|---|---|---|---|
| Tarjan's SCC | `tarjan.hpp`/`.cpp` | Cycle detection — an SCC of size > 1, or a self-loop, is a circular dependency. | O(V + E) |
| Kahn's algorithm | `kahn.hpp`/`.cpp` | BFS topological sort — a valid build order. | O(V + E) |
| Longest-path DP | `critical_path.hpp`/`.cpp` | Deepest chain of dependencies (critical path), via DP over the build order. | O(V + E) |
| Transpose BFS | `incremental.hpp`/`.cpp` | Everything that transitively depends on a changed package. | O(V + E) |

All four are implemented iteratively (no unbounded recursion), since the
target scale is graphs with 10,000+ nodes and long dependency chains that
could overflow a recursive call stack.

Graph representation: `Graph` (`graph.hpp`/`.cpp`) wraps a
`std::vector<std::vector<int>>` adjacency list indexed by dense integer ids,
with a `string -> id` map and an `id -> string` vector for names. Kahn's and
the incremental BFS both need "who depends on me" edges, gotten via
`Graph::transposeAdjacency()` — a reversed adjacency list, built fresh per
call rather than as a second full `Graph` (avoids copying the name/id
tables, which matters at 10k+ node scale).

## Project layout

```
CMakeLists.txt
include/depres/       public headers (graph, parser, and one per algorithm)
src/                  implementations + main.cpp (CLI)
tests/test_main.cpp   assert-based test suite (ctest-integrated)
examples/             sample manifests
```

## Tests

`tests/test_main.cpp` is a small assert-based suite (no external framework)
covering, per algorithm:

- **Parser**: empty input, linear chain, diamond, dependency-only packages,
  duplicate-edge dedup, malformed-line recovery, comment/blank-line
  skipping.
- **Tarjan's SCC**: acyclic DAG, a 3-node cycle with a dangling edge into
  it, a self-loop, a disconnected graph.
- **Kahn's algorithm**: linear chain, diamond, disconnected graph, empty
  graph — validated by checking every dependency edge is respected in the
  output order.
- **Critical path**: linear chain, a diamond with one branch deliberately
  longer, a disconnected graph, empty graph.
- **Incremental rebuild**: a base dependency affecting a whole chain, a leaf
  affecting only itself, a diamond's shared dependency affecting everything,
  a disconnected graph staying isolated.
- **Synthetic DAG generator**: correct node count, guaranteed acyclic.

Run with:

```sh
ctest --test-dir build --output-on-failure
```

or directly:

```sh
./build/depres_tests
```
