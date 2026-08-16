// Unit tests for perfect_matching_quadmesher.cpp.
// The implementation currently contains the OFF command-line entry point, so
// rename that entry point while including the implementation for this small
// self-contained test executable.
#define main quadmesher_command_line_main
#include "../perfect_matching_quadmesher.cpp"
#undef main

#include <cassert>
#include <cmath>
#include <iostream>

namespace {

void test_even_mesh_is_not_refined() {
  using namespace quadmesher;

  TriangleMesh mesh;
  mesh.vertices = {{0, 0, 0}, {4, 0, 0}, {0, 1, 0}, {4, 1, 0}};
  mesh.triangles = {Triangle{{0, 1, 2}}, Triangle{{1, 3, 2}}};

  const QuadMesh result = perfect_matching_quadmesher(mesh);
  assert(result.vertices.size() == mesh.vertices.size());
  assert(result.quads.size() == 1);
  assert(result.unmatched_triangles.empty());
}

void test_odd_mesh_splits_longest_boundary_edge() {
  using namespace quadmesher;

  TriangleMesh mesh;
  mesh.vertices = {
      {0, 0, 0}, {5, 0, 0}, {0, 1, 0}, {4, 1, 0}, {8, 2, 0}};
  mesh.triangles = {
      Triangle{{0, 1, 2}}, Triangle{{1, 3, 2}}, Triangle{{2, 3, 4}}};

  const QuadMesh result = perfect_matching_quadmesher(mesh);

  // The longest boundary edge is (2,4), whose midpoint is (4,1.5,0).
  assert(result.vertices.size() == mesh.vertices.size() + 1);
  const Point3& midpoint = result.vertices.back();
  assert(std::abs(midpoint.x - 4.0) < 1e-12);
  assert(std::abs(midpoint.y - 1.5) < 1e-12);
  assert(std::abs(midpoint.z) < 1e-12);

  // The repaired four-triangle mesh is fully matched for this test case.
  assert(result.quads.size() == 2);
  assert(result.unmatched_triangles.empty());
}

}  // namespace

int main() {
  test_even_mesh_is_not_refined();
  test_odd_mesh_splits_longest_boundary_edge();
  std::cout << "quadmesher unit tests passed\n";
  return 0;
}
