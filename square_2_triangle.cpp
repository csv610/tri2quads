// Generate a uniform triangular grid over the unit square and write it as OFF.
//
// Usage:
//   square_2_triangle nx ny [output.off]
//
// nx and ny are the number of square cells in the x and y directions.

#include <cstddef>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

std::size_t vertex_id(std::size_t x, std::size_t y, std::size_t nx) {
  return y * (nx + 1) + x;
}

void write_mesh(std::size_t nx, std::size_t ny,
                const std::string& output_filename) {
  if (nx == 0 || ny == 0)
    throw std::invalid_argument("nx and ny must both be positive");

  const std::size_t vertex_count = (nx + 1) * (ny + 1);
  const std::size_t face_count = 2 * nx * ny;
  std::ofstream output(output_filename);
  if (!output)
    throw std::runtime_error("cannot open output file: " + output_filename);

  output << "OFF\n" << vertex_count << ' ' << face_count << " 0\n";

  for (std::size_t y = 0; y <= ny; ++y) {
    for (std::size_t x = 0; x <= nx; ++x) {
      output << static_cast<double>(x) / static_cast<double>(nx) << ' '
             << static_cast<double>(y) / static_cast<double>(ny) << " 0\n";
    }
  }

  for (std::size_t y = 0; y < ny; ++y) {
    for (std::size_t x = 0; x < nx; ++x) {
      const std::size_t lower_left = vertex_id(x, y, nx);
      const std::size_t lower_right = vertex_id(x + 1, y, nx);
      const std::size_t upper_left = vertex_id(x, y + 1, nx);
      const std::size_t upper_right = vertex_id(x + 1, y + 1, nx);

      // Both triangles have counter-clockwise orientation when viewed from
      // +z.  The same diagonal is used in every square.
      output << "3 " << lower_left << ' ' << lower_right << ' '
             << upper_right << '\n';
      output << "3 " << lower_left << ' ' << upper_right << ' '
             << upper_left << '\n';
    }
  }
}

}  // namespace

int main(int argc, char** argv) {
  try {
    std::size_t nx = 0;
    std::size_t ny = 0;
    std::string output_filename = "square_mesh.off";

    if (argc == 1) {
      std::cout << "Enter nx and ny: ";
      if (!(std::cin >> nx >> ny))
        throw std::invalid_argument("nx and ny must be positive integers");
    } else if (argc == 3 || argc == 4) {
      std::size_t consumed = 0;
      const std::string nx_text = argv[1];
      const std::string ny_text = argv[2];
      nx = std::stoull(nx_text, &consumed);
      if (consumed != nx_text.size())
        throw std::invalid_argument("nx must be a positive integer");
      ny = std::stoull(ny_text, &consumed);
      if (consumed != ny_text.size())
        throw std::invalid_argument("ny must be a positive integer");
      if (argc == 4) output_filename = argv[3];
    } else {
      std::cerr << "usage: square_2_triangle nx ny [output.off]\n";
      return 2;
    }

    write_mesh(nx, ny, output_filename);
    std::cout << "wrote " << (nx + 1) * (ny + 1) << " vertices and "
              << 2 * nx * ny << " triangles to " << output_filename << '\n';
  } catch (const std::exception& error) {
    std::cerr << "error: " << error.what() << '\n';
    return 1;
  }
  return 0;
}
