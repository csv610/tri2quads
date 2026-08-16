#include "off_io.hpp"

#include <fstream>
#include <stdexcept>
#include <vector>

namespace quadmesher {

TriangleMesh read_off(const std::string& filename) {
  std::ifstream input(filename);
  if (!input) throw std::runtime_error("cannot open OFF input: " + filename);

  std::string magic;
  input >> magic;
  if (magic != "OFF") throw std::runtime_error("input is not an OFF file");

  std::size_t vertex_count = 0;
  std::size_t face_count = 0;
  std::size_t edge_count = 0;
  input >> vertex_count >> face_count >> edge_count;
  if (!input) throw std::runtime_error("invalid OFF header");

  TriangleMesh mesh;
  mesh.vertices.resize(vertex_count);
  for (Point3& point : mesh.vertices) {
    input >> point.x >> point.y >> point.z;
    if (!input) throw std::runtime_error("invalid OFF vertex data");
  }

  for (std::size_t face_index = 0; face_index < face_count; ++face_index) {
    std::size_t face_size = 0;
    input >> face_size;
    if (!input || face_size < 3)
      throw std::runtime_error("invalid OFF face");

    std::vector<std::size_t> face(face_size);
    for (std::size_t& vertex : face) {
      input >> vertex;
      if (!input || vertex >= vertex_count)
        throw std::runtime_error("OFF face refers to a missing vertex");
    }
    add_triangulated_face(mesh, face);
  }
  return mesh;
}

void add_triangulated_face(TriangleMesh& mesh,
                           const std::vector<std::size_t>& face) {
  for (std::size_t index = 1; index + 1 < face.size(); ++index)
    mesh.triangles.push_back({{{face[0], face[index], face[index + 1]}}});
}

void write_off(const std::string& filename, const QuadMesh& mesh) {
  std::ofstream output(filename);
  if (!output) throw std::runtime_error("cannot open OFF output: " + filename);

  output << "OFF\n" << mesh.vertices.size() << ' '
         << mesh.quads.size() + mesh.unmatched_triangles.size() << " 0\n";
  write_vertices(output, mesh.vertices);
  write_quads(output, mesh.quads);
  write_triangles(output, mesh.unmatched_triangles);
}

void write_vertices(std::ostream& output, const std::vector<Point3>& vertices) {
  for (const Point3& point : vertices)
    output << point.x << ' ' << point.y << ' ' << point.z << '\n';
}

void write_quads(std::ostream& output, const std::vector<Quad>& quads) {
  for (const Quad& quad : quads)
    output << "4 " << quad.vertex[0] << ' ' << quad.vertex[1] << ' '
           << quad.vertex[2] << ' ' << quad.vertex[3] << '\n';
}

void write_triangles(std::ostream& output,
                     const std::vector<Triangle>& triangles) {
  for (const Triangle& triangle : triangles)
    output << "3 " << triangle.vertex[0] << ' ' << triangle.vertex[1] << ' '
           << triangle.vertex[2] << '\n';
}

}  // namespace quadmesher
