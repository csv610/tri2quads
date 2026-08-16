// perfect_matching_quadmesher.cpp
//
// Convert a triangular surface mesh to a quad mesh by matching adjacent
// triangles.  The graph is the dual graph of the triangle mesh: one graph
// vertex per triangle and one graph edge per shared mesh edge.
//
// The implementation deliberately has no dependency on a project-specific
// mesh class.  Copy TriangleMesh into (or out of) the application's mesh
// representation at the API boundary.

#include <boost/graph/adjacency_list.hpp>
#include <boost/graph/max_cardinality_matching.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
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
  // The vertices are ordered around the boundary of the two triangles.
  std::array<std::size_t, 4> vertex{};
};

struct QuadMesh {
  std::vector<Point3> vertices;
  std::vector<Quad> quads;

  // Triangles which could not be matched are retained for diagnostics.  A
  // closed, even, manifold mesh normally leaves this vector empty.
  std::vector<Triangle> unmatched_triangles;
};

namespace {

using Edge = std::pair<std::size_t, std::size_t>;

Edge make_edge(std::size_t a, std::size_t b) {
  return {std::min(a, b), std::max(a, b)};
}

void validate(const TriangleMesh& mesh) {
  for (const Triangle& t : mesh.triangles) {
    for (std::size_t v : t.vertex) {
      if (v >= mesh.vertices.size())
        throw std::invalid_argument("triangle refers to a missing vertex");
    }
    if (t.vertex[0] == t.vertex[1] || t.vertex[1] == t.vertex[2] ||
        t.vertex[2] == t.vertex[0])
      throw std::invalid_argument("degenerate triangle");
  }
}

std::size_t midpoint(TriangleMesh& mesh, std::size_t a, std::size_t b,
                     std::map<Edge, std::size_t>& midpoints) {
  const Edge e = make_edge(a, b);
  const auto found = midpoints.find(e);
  if (found != midpoints.end()) return found->second;

  const Point3& p = mesh.vertices[a];
  const Point3& q = mesh.vertices[b];
  const std::size_t id = mesh.vertices.size();
  mesh.vertices.push_back({(p.x + q.x) * .5, (p.y + q.y) * .5,
                           (p.z + q.z) * .5});
  midpoints.emplace(e, id);
  return id;
}

// Split a triangle across one edge.  When the selected edge is a boundary
// edge, both resulting boundary edges remain on the original boundary.
std::array<Triangle, 2> split_edge(TriangleMesh& mesh, const Triangle& t,
                                    std::size_t u, std::size_t v,
                                    std::map<Edge, std::size_t>& midpoints) {
  const std::size_t m = midpoint(mesh, u, v, midpoints);
  std::size_t w = 0;
  for (std::size_t x : t.vertex)
    if (x != u && x != v) w = x;
  return {{{{u, m, w}}, {{m, v, w}}}};
}

void make_even(TriangleMesh& mesh) {
  // Refinement is strictly an odd-parity repair.  In particular, do not
  // split a boundary edge when the input already has an even number of
  // triangles.
  if ((mesh.triangles.size() & 1u) == 0) return;

  std::map<Edge, std::vector<std::size_t>> incident;
  for (std::size_t i = 0; i < mesh.triangles.size(); ++i) {
    const auto& v = mesh.triangles[i].vertex;
    incident[make_edge(v[0], v[1])].push_back(i);
    incident[make_edge(v[1], v[2])].push_back(i);
    incident[make_edge(v[2], v[0])].push_back(i);
  }

  // Splitting one triangle across one boundary edge changes the triangle
  // count by +1, so it changes odd parity to even.  Choose the longest
  // boundary edge to avoid introducing a point in the interior of the mesh.
  Edge longest{};
  std::size_t triangle_to_split = 0;
  double longest_length_squared = -1.0;
  bool found_boundary_edge = false;
  for (const auto& [edge, triangles] : incident) {
    if (triangles.size() != 1) continue;
    const Point3& p = mesh.vertices[edge.first];
    const Point3& q = mesh.vertices[edge.second];
    const double dx = p.x - q.x;
    const double dy = p.y - q.y;
    const double dz = p.z - q.z;
    const double length_squared = dx * dx + dy * dy + dz * dz;
    if (!found_boundary_edge || length_squared > longest_length_squared) {
      found_boundary_edge = true;
      longest = edge;
      triangle_to_split = triangles.front();
      longest_length_squared = length_squared;
    }
  }

  if (!found_boundary_edge)
    throw std::invalid_argument(
        "odd triangle mesh has no boundary edge to split");

  std::map<Edge, std::size_t> midpoints;
  std::vector<Triangle> refined;
  refined.reserve(mesh.triangles.size() + 1);
  for (std::size_t i = 0; i < mesh.triangles.size(); ++i) {
    if (i == triangle_to_split) {
      const auto two = split_edge(mesh, mesh.triangles[i], longest.first,
                                  longest.second, midpoints);
      refined.push_back(two[0]);
      refined.push_back(two[1]);
    } else {
      refined.push_back(mesh.triangles[i]);
    }
  }
  mesh.triangles = std::move(refined);
}

}  // namespace

QuadMesh perfect_matching_quadmesher(const TriangleMesh& input) {
  validate(input);
  TriangleMesh mesh = input;
  make_even(mesh);

  using Graph = boost::adjacency_list<boost::vecS, boost::vecS,
                                     boost::undirectedS>;
  Graph graph(mesh.triangles.size());
  std::map<Edge, std::size_t> owner;
  for (std::size_t i = 0; i < mesh.triangles.size(); ++i) {
    const auto& v = mesh.triangles[i].vertex;
    for (int e = 0; e < 3; ++e) {
      const Edge edge = make_edge(v[e], v[(e + 1) % 3]);
      const auto [it, inserted] = owner.emplace(edge, i);
      if (!inserted && it->second != i)
        boost::add_edge(it->second, i, graph);
    }
  }

  std::vector<Graph::vertex_descriptor> mate(boost::num_vertices(graph));
  boost::edmonds_maximum_cardinality_matching(
      graph, boost::make_iterator_property_map(mate.begin(),
                                                get(boost::vertex_index, graph)));

  QuadMesh result;
  result.vertices = mesh.vertices;
  std::vector<bool> matched(mesh.triangles.size(), false);
  for (std::size_t i = 0; i < mesh.triangles.size(); ++i) {
    if (mate[i] == boost::graph_traits<Graph>::null_vertex() || matched[i])
      continue;
    const std::size_t j = static_cast<std::size_t>(mate[i]);
    matched[i] = matched[j] = true;

    std::vector<std::size_t> shared;
    std::size_t outer_i = 0, outer_j = 0;
    for (std::size_t v : mesh.triangles[i].vertex) {
      const bool in_j = std::find(mesh.triangles[j].vertex.begin(),
                                  mesh.triangles[j].vertex.end(), v) !=
                        mesh.triangles[j].vertex.end();
      if (in_j) shared.push_back(v);
      else outer_i = v;
    }
    for (std::size_t v : mesh.triangles[j].vertex)
      if (std::find(mesh.triangles[i].vertex.begin(),
                    mesh.triangles[i].vertex.end(), v) ==
          mesh.triangles[i].vertex.end())
        outer_j = v;

    if (shared.size() == 2 && outer_i != outer_j)
      result.quads.push_back({{outer_i, shared[0], outer_j, shared[1]}});
    else {
      matched[i] = matched[j] = false;
    }
  }
  for (std::size_t i = 0; i < mesh.triangles.size(); ++i)
    if (!matched[i]) result.unmatched_triangles.push_back(mesh.triangles[i]);
  return result;
}

}  // namespace quadmesher

namespace {

quadmesher::TriangleMesh read_off(const std::string& filename) {
  std::ifstream input(filename);
  if (!input) throw std::runtime_error("cannot open OFF input: " + filename);

  std::string magic;
  input >> magic;
  if (magic != "OFF") throw std::runtime_error("input is not an OFF file");

  std::size_t vertex_count = 0, face_count = 0, edge_count = 0;
  input >> vertex_count >> face_count >> edge_count;
  if (!input) throw std::runtime_error("invalid OFF header");

  quadmesher::TriangleMesh mesh;
  mesh.vertices.resize(vertex_count);
  for (auto& p : mesh.vertices) {
    input >> p.x >> p.y >> p.z;
    if (!input) throw std::runtime_error("invalid OFF vertex data");
  }

  for (std::size_t f = 0; f < face_count; ++f) {
    std::size_t count = 0;
    input >> count;
    if (!input || count < 3)
      throw std::runtime_error("invalid OFF face");
    std::vector<std::size_t> face(count);
    for (std::size_t& v : face) {
      input >> v;
      if (!input || v >= vertex_count)
        throw std::runtime_error("OFF face refers to a missing vertex");
    }
    // The requested input is triangular.  Fan triangulation also makes the
    // reader tolerant of polygonal OFF files.
    for (std::size_t i = 1; i + 1 < count; ++i)
      mesh.triangles.push_back({{{face[0], face[i], face[i + 1]}}});
  }
  return mesh;
}

void write_off(const std::string& filename, const quadmesher::QuadMesh& mesh) {
  std::ofstream output(filename);
  if (!output) throw std::runtime_error("cannot open OFF output: " + filename);

  output << "OFF\n" << mesh.vertices.size() << ' '
         << mesh.quads.size() + mesh.unmatched_triangles.size() << " 0\n";
  for (const auto& p : mesh.vertices)
    output << p.x << ' ' << p.y << ' ' << p.z << '\n';
  for (const auto& q : mesh.quads)
    output << "4 " << q.vertex[0] << ' ' << q.vertex[1] << ' '
           << q.vertex[2] << ' ' << q.vertex[3] << '\n';
  for (const auto& t : mesh.unmatched_triangles)
    output << "3 " << t.vertex[0] << ' ' << t.vertex[1] << ' '
           << t.vertex[2] << '\n';
}

}  // namespace

int main(int argc, char** argv) {
  if (argc != 3) {
    std::cerr << "usage: perfect_matching_quadmesher input.off output.off\n";
    return 2;
  }
  try {
    const quadmesher::TriangleMesh input = read_off(argv[1]);
    const quadmesher::QuadMesh output =
        quadmesher::perfect_matching_quadmesher(input);
    write_off(argv[2], output);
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
