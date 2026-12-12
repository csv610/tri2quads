# Tri2Quads

Tri2Quads converts triangular surface meshes into quad-dominant meshes using
maximum-cardinality matching on the mesh dual graph. It also includes a
uniform triangular-grid generator, unit tests, and a lightweight benchmark.

![Perfect matching concept](docs/perfect_matching.svg)

For a concrete example, the following diagram shows a 4×3 grid containing 24
triangles, its dual graph and matching, and the resulting 12-quadrilateral
mesh:

![24-triangle example](docs/example_24_triangles.svg)

In graph theory, a matching is a collection of edges that do not share any
vertices. A perfect matching is a matching that covers every graph vertex
exactly once. Here, each graph vertex represents one triangle and each graph
edge represents two adjacent triangles. Therefore, a perfect matching pairs
every input triangle with exactly one neighbor; each matched pair becomes one
quadrilateral. When the mesh cannot be perfectly paired, the algorithm uses a
maximum-cardinality matching to create as many valid quads as possible and
keeps the remaining triangles in the output.

## Features

- C++23 implementation with CMake build support
- OFF mesh input and output
- Dual-graph construction from triangle adjacency
- Boost Graph Library maximum-cardinality matching
- Odd-parity repair by splitting the longest boundary edge
- Preservation of unmatched triangles in the output
- Unit tests through CTest
- Configurable performance benchmark

## Architecture

The implementation is organized into a reusable core library and thin
application layers:

| Component | Responsibility |
| --- | --- |
| `quadmesher.hpp/.cpp` | Mesh data types, validation, parity repair, dual-graph construction, matching, and quad extraction |
| `off_io.hpp/.cpp` | OFF parsing, polygon fan triangulation, and OFF serialization |
| `perfect_matching_quadmesher.cpp` | Command-line interface for file conversion |
| `square_2_triangle.cpp` | Uniform triangular-grid generation |
| `quadmesher_benchmark.cpp` | Performance measurement |
| `tests/quadmesher_unit_test.cpp` | Core behavior tests |

`quadmesher_core` is the CMake library target shared by the converter,
benchmark, and unit tests. The core API is declared in `quadmesher.hpp`, so
applications can use the conversion algorithm without depending on the CLI or
OFF file handling.

## Algorithm

Each input triangle is represented by one vertex in the dual graph. Two dual
vertices are connected when their triangles share a mesh edge. A matched pair
of adjacent triangles forms one quadrilateral.

Maximum-cardinality matching is used because an arbitrary triangle mesh may
not admit a perfect matching, even when its total triangle count is even.
Triangles that cannot be matched are retained as triangular faces in the OFF
output.

When the input contains an odd number of triangles, the algorithm performs a
single parity repair before building the dual graph:

1. Find the longest edge incident to exactly one triangle.
2. Insert its midpoint, which lies on the boundary edge.
3. Replace the incident triangle with two triangles.

This adds one triangle and changes an odd count to an even count. Even meshes
are not refined. An odd closed mesh has no boundary edge and is rejected with
an explanatory error.

## Requirements

- CMake 3.16 or newer
- A C++23-compatible compiler
- Boost Graph Library

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

The build produces:

| Library/Executable | Purpose |
| --- | --- |
| `quadmesher_core` | Reusable triangle-to-quad conversion and OFF I/O library |
| `square_2_triangle` | Generate a uniform triangular grid in OFF format |
| `perfect_matching_quadmesher` | Convert triangular OFF meshes to quad-dominant OFF meshes |
| `quadmesher_unit_test` | Run the unit-test executable directly |
| `quadmesher_benchmark` | Measure mesh conversion performance |

## Usage

### Generate a triangular OFF mesh

```bash
./build/square_2_triangle nx ny [output.off]
```

For example:

```bash
./build/square_2_triangle 100 100 input.off
```

This creates a unit-square grid with `(nx + 1) × (ny + 1)` vertices and
`2 × nx × ny` counter-clockwise triangles. If `output.off` is omitted, the
default filename is `square_mesh.off`.

The generator also accepts interactive input:

```bash
./build/square_2_triangle
```

### Convert triangles to quads

```bash
./build/perfect_matching_quadmesher input.off output.off
```

The output contains matched quadrilaterals as four-vertex OFF faces. Any
unmatched triangles are written as three-vertex OFF faces rather than being
discarded.

### End-to-end example

```bash
./build/square_2_triangle 100 100 input.off
./build/perfect_matching_quadmesher input.off output.off
```

## Testing

Run the complete CTest suite:

```bash
ctest --test-dir build --output-on-failure
```

The unit tests cover:

- No refinement for an even triangle mesh
- Longest-boundary-edge selection for odd meshes
- Boundary midpoint placement
- Successful matching of the repaired mesh

## Benchmarking

Benchmark an even `100 × 100` grid for five iterations:

```bash
./build/quadmesher_benchmark 100 100 5
```

Benchmark the odd-parity repair path:

```bash
./build/quadmesher_benchmark 100 100 5 odd
```

The arguments are:

```text
quadmesher_benchmark [nx] [ny] [iterations] [odd]
```

The benchmark reports average, minimum, and maximum conversion time, along
with the number of generated quads and unmatched triangles.

## Input and output format

The tools use the standard OFF format:

```text
OFF
<vertex-count> <face-count> <edge-count>
<x> <y> <z>
...
<face-size> <vertex-index> ...
```

The converter accepts triangular faces and tolerates polygonal input faces by
fan-triangulating them while reading. Output faces are triangles or quads.

## Project layout

```text
.
├── CMakeLists.txt
├── README.md
├── off_io.cpp
├── off_io.hpp
├── quadmesher.cpp
├── quadmesher.hpp
├── perfect_matching_quadmesher.cpp
├── quadmesher_benchmark.cpp
├── square_2_triangle.cpp
└── tests/
    └── quadmesher_unit_test.cpp
```
