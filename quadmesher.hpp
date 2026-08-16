#pragma once

#include <array>
#include <cstddef>
#include <string>
#include <vector>

namespace quadmesher {

struct Point3 {
  double x = 0.0;
  double y = 0.0;
  double z = 0.0;
};

struct Triangle {
  std::array<std::size_t, 3> vertex{};
};

struct TriangleMesh {
  std::vector<Point3> vertices;
  std::vector<Triangle> triangles;
};

struct Quad {
  std::array<std::size_t, 4> vertex{};
};

struct QuadMesh {
  std::vector<Point3> vertices;
  std::vector<Quad> quads;
  std::vector<Triangle> unmatched_triangles;
};

void validate_mesh(const TriangleMesh& mesh);
QuadMesh perfect_matching_quadmesher(const TriangleMesh& input);

}  // namespace quadmesher
