#pragma once

#include "quadmesher.hpp"

#include <ostream>
#include <string>
#include <vector>

namespace quadmesher {

TriangleMesh read_off(const std::string& filename);
void write_off(const std::string& filename, const QuadMesh& mesh);

void add_triangulated_face(TriangleMesh& mesh,
                           const std::vector<std::size_t>& face);
void write_vertices(std::ostream& output, const std::vector<Point3>& vertices);
void write_quads(std::ostream& output, const std::vector<Quad>& quads);
void write_triangles(std::ostream& output,
                     const std::vector<Triangle>& triangles);

}  // namespace quadmesher
