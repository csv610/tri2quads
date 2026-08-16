#include "quadmesher.hpp"

#include <boost/graph/adjacency_list.hpp>
#include <boost/graph/max_cardinality_matching.hpp>

#include <algorithm>
#include <map>
#include <stdexcept>
#include <utility>
#include <vector>

namespace quadmesher {
namespace {

using Edge = std::pair<std::size_t, std::size_t>;
using TriangleIncidence = std::map<Edge, std::vector<std::size_t>>;

Edge make_edge(std::size_t first, std::size_t second) {
  return {std::min(first, second), std::max(first, second)};
}

double edge_length_squared(const TriangleMesh& mesh, const Edge& edge) {
  const Point3& p = mesh.vertices[edge.first];
  const Point3& q = mesh.vertices[edge.second];
  const double dx = p.x - q.x;
  const double dy = p.y - q.y;
  const double dz = p.z - q.z;
  return dx * dx + dy * dy + dz * dz;
}

TriangleIncidence build_edge_incidence(const TriangleMesh& mesh) {
  TriangleIncidence incidence;
  for (std::size_t triangle_index = 0;
       triangle_index < mesh.triangles.size(); ++triangle_index) {
    const auto& vertices = mesh.triangles[triangle_index].vertex;
    for (int edge_index = 0; edge_index < 3; ++edge_index) {
      incidence[make_edge(vertices[edge_index],
                          vertices[(edge_index + 1) % 3])]
          .push_back(triangle_index);
    }
  }
  return incidence;
}

Edge find_longest_boundary_edge(const TriangleMesh& mesh,
                                const TriangleIncidence& incidence,
                                std::size_t& triangle_index) {
  bool found = false;
  Edge longest{};
  double longest_length = -1.0;
  for (const auto& [edge, triangles] : incidence) {
    if (triangles.size() != 1) continue;
    const double length = edge_length_squared(mesh, edge);
    if (!found || length > longest_length) {
      found = true;
      longest = edge;
      longest_length = length;
      triangle_index = triangles.front();
    }
  }
  if (!found)
    throw std::invalid_argument(
        "odd triangle mesh has no boundary edge to split");
  return longest;
}

std::size_t add_edge_midpoint(TriangleMesh& mesh, const Edge& edge) {
  const Point3& p = mesh.vertices[edge.first];
  const Point3& q = mesh.vertices[edge.second];
  const std::size_t midpoint = mesh.vertices.size();
  mesh.vertices.push_back({(p.x + q.x) * 0.5, (p.y + q.y) * 0.5,
                           (p.z + q.z) * 0.5});
  return midpoint;
}

std::array<Triangle, 2> split_triangle_on_edge(const Triangle& triangle,
                                                const Edge& edge,
                                                std::size_t midpoint) {
  std::size_t opposite = 0;
  for (std::size_t vertex : triangle.vertex) {
    if (vertex != edge.first && vertex != edge.second) opposite = vertex;
  }
  return {{{{edge.first, midpoint, opposite}},
           {{midpoint, edge.second, opposite}}}};
}

void refine_odd_mesh_on_boundary(TriangleMesh& mesh) {
  if (mesh.triangles.size() % 2 == 0) return;

  const TriangleIncidence incidence = build_edge_incidence(mesh);
  std::size_t triangle_index = 0;
  const Edge edge =
      find_longest_boundary_edge(mesh, incidence, triangle_index);
  const std::size_t midpoint = add_edge_midpoint(mesh, edge);
  const auto replacement = split_triangle_on_edge(
      mesh.triangles[triangle_index], edge, midpoint);

  std::vector<Triangle> refined;
  refined.reserve(mesh.triangles.size() + 1);
  for (std::size_t index = 0; index < mesh.triangles.size(); ++index) {
    if (index == triangle_index) {
      refined.push_back(replacement[0]);
      refined.push_back(replacement[1]);
    } else {
      refined.push_back(mesh.triangles[index]);
    }
  }
  mesh.triangles = std::move(refined);
}

using Graph = boost::adjacency_list<boost::vecS, boost::vecS,
                                    boost::undirectedS>;

Graph build_dual_graph(const TriangleMesh& mesh) {
  Graph graph(mesh.triangles.size());
  const TriangleIncidence incidence = build_edge_incidence(mesh);
  for (const auto& [edge, triangles] : incidence) {
    if (triangles.size() < 2) continue;
    for (std::size_t i = 1; i < triangles.size(); ++i)
      boost::add_edge(triangles[0], triangles[i], graph);
  }
  return graph;
}

std::vector<Graph::vertex_descriptor> maximum_matching(const Graph& graph) {
  std::vector<Graph::vertex_descriptor> mate(boost::num_vertices(graph));
  boost::edmonds_maximum_cardinality_matching(
      graph, boost::make_iterator_property_map(
                 mate.begin(), get(boost::vertex_index, graph)));
  return mate;
}

bool contains_vertex(const Triangle& triangle, std::size_t vertex) {
  return std::find(triangle.vertex.begin(), triangle.vertex.end(), vertex) !=
         triangle.vertex.end();
}

Quad make_quad(const Triangle& first, const Triangle& second) {
  std::vector<std::size_t> shared;
  std::size_t first_outer = 0;
  std::size_t second_outer = 0;
  for (std::size_t vertex : first.vertex) {
    if (contains_vertex(second, vertex))
      shared.push_back(vertex);
    else
      first_outer = vertex;
  }
  for (std::size_t vertex : second.vertex)
    if (!contains_vertex(first, vertex)) second_outer = vertex;

  if (shared.size() != 2 || first_outer == second_outer)
    throw std::invalid_argument("matched triangles do not form a quad");
  return {{first_outer, shared[0], second_outer, shared[1]}};
}

QuadMesh build_quad_mesh(const TriangleMesh& mesh,
                         const std::vector<Graph::vertex_descriptor>& mate) {
  QuadMesh result;
  result.vertices = mesh.vertices;
  std::vector<bool> matched(mesh.triangles.size(), false);
  const auto null_vertex = boost::graph_traits<Graph>::null_vertex();

  for (std::size_t index = 0; index < mesh.triangles.size(); ++index) {
    if (matched[index] || mate[index] == null_vertex) continue;
    const std::size_t partner = static_cast<std::size_t>(mate[index]);
    try {
      result.quads.push_back(
          make_quad(mesh.triangles[index], mesh.triangles[partner]));
      matched[index] = true;
      matched[partner] = true;
    } catch (const std::invalid_argument&) {
      // Keep invalid matching results in the diagnostic triangle list.
    }
  }

  for (std::size_t index = 0; index < mesh.triangles.size(); ++index)
    if (!matched[index]) result.unmatched_triangles.push_back(mesh.triangles[index]);
  return result;
}

}  // namespace

void validate_mesh(const TriangleMesh& mesh) {
  for (const Triangle& triangle : mesh.triangles) {
    for (std::size_t vertex : triangle.vertex)
      if (vertex >= mesh.vertices.size())
        throw std::invalid_argument("triangle refers to a missing vertex");
    if (triangle.vertex[0] == triangle.vertex[1] ||
        triangle.vertex[1] == triangle.vertex[2] ||
        triangle.vertex[2] == triangle.vertex[0])
      throw std::invalid_argument("degenerate triangle");
  }
}

QuadMesh perfect_matching_quadmesher(const TriangleMesh& input) {
  validate_mesh(input);
  TriangleMesh refined_mesh = input;
  refine_odd_mesh_on_boundary(refined_mesh);
  const Graph dual_graph = build_dual_graph(refined_mesh);
  const auto mate = maximum_matching(dual_graph);
  return build_quad_mesh(refined_mesh, mate);
}

}  // namespace quadmesher
