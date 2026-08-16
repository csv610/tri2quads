#include "off_io.hpp"
#include "quadmesher.hpp"

#include <iostream>
#include <stdexcept>

int main(int argc, char** argv) {
  if (argc != 3) {
    std::cerr << "usage: perfect_matching_quadmesher input.off output.off\n";
    return 2;
  }
  try {
    const quadmesher::TriangleMesh input = quadmesher::read_off(argv[1]);
    const quadmesher::QuadMesh output =
        quadmesher::perfect_matching_quadmesher(input);
    quadmesher::write_off(argv[2], output);
    std::cerr << "wrote " << output.quads.size() << " quads";
    if (!output.unmatched_triangles.empty())
      std::cerr << " and " << output.unmatched_triangles.size()
                << " unmatched triangles";
    std::cerr << '\n';
  } catch (const std::exception& error) {
    std::cerr << "error: " << error.what() << '\n';
    return 1;
  }
  return 0;
}
