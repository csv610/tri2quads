# Triangles to Quads

This project converts a triangular OFF mesh into a quad mesh by matching
adjacent triangles in the mesh dual graph.

## Requirements

- CMake 3.16 or newer
- A C++23 compiler
- Boost Graph Library

## Build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

This builds:

- `square_2_triangle`: uniform square-grid triangular mesh generator
- `perfect_matching_quadmesher`: triangular-to-quad converter
- `quadmesher_unit_test`: unit test executable
- `quadmesher_benchmark`: timing benchmark

## Generate an input mesh

Generate an `nx` by `ny` uniform grid over the unit square:

```bash
./build/square_2_triangle 100 100 input.off
```

Each square is divided into two counter-clockwise triangles. If no output
filename is supplied, the default is `square_mesh.off`.

## Convert triangles to quads

```bash
./build/perfect_matching_quadmesher input.off output.off
```

The converter:

1. Builds the dual graph, with one graph vertex per triangle.
2. Connects graph vertices for triangles sharing an edge.
3. Runs Boost's maximum-cardinality matching algorithm.
4. Converts matched triangle pairs into quads.
5. Writes unmatched triangles as triangular OFF faces.

If the input has an odd number of triangles, the longest boundary edge is
split. Its midpoint lies on the boundary, and its incident triangle is
replaced by two triangles. This adds one triangle and changes the count to
even. Even meshes are not refined.

## Tests

```bash
ctest --test-dir build --output-on-failure
```

The unit tests verify that even meshes are not refined and that odd meshes
split the longest boundary edge before matching.

## Benchmark

Run the benchmark on an even grid:

```bash
./build/quadmesher_benchmark 100 100 5
```

To benchmark the odd-parity refinement path, add `odd`:

```bash
./build/quadmesher_benchmark 100 100 5 odd
```

The arguments are `nx`, `ny`, `iterations`, and the optional `odd` mode.
