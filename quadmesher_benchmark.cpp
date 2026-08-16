// Simple dependency-free benchmark for the triangle-to-quad conversion.
//
// Usage:
//   quadmesher_benchmark [nx] [ny] [iterations] [odd]
//
// Example:
//   quadmesher_benchmark 100 100 5 odd

#define main quadmesher_command_line_main
#include "perfect_matching_quadmesher.cpp"
#undef main

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

using quadmesher::Point3;
using quadmesher::Triangle;
using quadmesher::TriangleMesh;

std::size_t vertex_id(std::size_t x, std::size_t y, std::size_t nx) {
  return y * (nx + 1) + x;
}

TriangleMesh make_grid(std::size_t nx, std::size_t ny, bool odd) {
  if (nx == 0 || ny == 0)
    throw std::invalid_argument("nx and ny must be positive");

  TriangleMesh mesh;
  mesh.vertices.reserve((nx + 1) * (ny + 1));
  mesh.triangles.reserve(2 * nx * ny);
  for (std::size_t y = 0; y <= ny; ++y) {
    for (std::size_t x = 0; x <= nx; ++x)
      mesh.vertices.push_back({static_cast<double>(x), static_cast<double>(y), 0.0});
  }
  for (std::size_t y = 0; y < ny; ++y) {
    for (std::size_t x = 0; x < nx; ++x) {
      const auto ll = vertex_id(x, y, nx);
      const auto lr = vertex_id(x + 1, y, nx);
      const auto ul = vertex_id(x, y + 1, nx);
      const auto ur = vertex_id(x + 1, y + 1, nx);
      mesh.triangles.push_back({{ll, lr, ur}});
      mesh.triangles.push_back({{ll, ur, ul}});
    }
  }
  if (odd) mesh.triangles.pop_back();
  return mesh;
}

std::size_t parse_size(const char* text, const char* name) {
  const std::string value(text);
  std::size_t consumed = 0;
  const std::size_t result = std::stoull(value, &consumed);
  if (consumed != value.size() || result == 0)
    throw std::invalid_argument(std::string(name) + " must be positive");
  return result;
}

}  // namespace

int main(int argc, char** argv) {
  try {
    const std::size_t nx = argc > 1 ? parse_size(argv[1], "nx") : 100;
    const std::size_t ny = argc > 2 ? parse_size(argv[2], "ny") : nx;
    const std::size_t iterations =
        argc > 3 ? parse_size(argv[3], "iterations") : 5;
    const bool odd = argc > 4 && std::string(argv[4]) == "odd";

    const TriangleMesh input = make_grid(nx, ny, odd);
    std::chrono::duration<double, std::milli> total{};
    double minimum = 0.0;
    double maximum = 0.0;
    std::size_t quad_count = 0;
    std::size_t unmatched_count = 0;

    for (std::size_t iteration = 0; iteration < iterations; ++iteration) {
      const auto start = std::chrono::steady_clock::now();
      const auto output = quadmesher::perfect_matching_quadmesher(input);
      const auto stop = std::chrono::steady_clock::now();
      const double milliseconds =
          std::chrono::duration<double, std::milli>(stop - start).count();
      total += std::chrono::duration<double, std::milli>(milliseconds);
      if (iteration == 0) {
        minimum = maximum = milliseconds;
        quad_count = output.quads.size();
        unmatched_count = output.unmatched_triangles.size();
      } else {
        minimum = std::min(minimum, milliseconds);
        maximum = std::max(maximum, milliseconds);
      }
    }

    const double average = total.count() / static_cast<double>(iterations);
    std::cout << std::fixed << std::setprecision(3)
              << "grid: " << nx << 'x' << ny
              << ", input triangles: " << input.triangles.size()
              << ", mode: " << (odd ? "odd/refined" : "even") << '\n'
              << "iterations: " << iterations << '\n'
              << "quads: " << quad_count
              << ", unmatched triangles: " << unmatched_count << '\n'
              << "time ms: average=" << average << ", min=" << minimum
              << ", max=" << maximum << '\n';
  } catch (const std::exception& error) {
    std::cerr << "error: " << error.what() << '\n';
    return 1;
  }
  return 0;
}
