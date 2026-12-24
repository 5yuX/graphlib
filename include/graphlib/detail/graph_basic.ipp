#pragma once

#include <graphlib/graph.h>
#include <algorithm>
#include <limits>
#include <stdexcept>
#include <unordered_set>
#include <utility>
#include <functional>

namespace graphlib {
using EdgeKey = std::pair<VertexId, VertexId>;
struct EdgeHash {
    std::size_t operator()(const EdgeKey& key) const noexcept {
        std::size_t h1 = std::hash<VertexId>{}(key.first);
        std::size_t h2 = std::hash<VertexId>{}(key.second);
        return h1 ^ (h2 + 0x9e3779b9U + (h1 << 6) + (h1 >> 2));
    }
};
using Counts = std::unordered_map<EdgeKey, std::size_t, EdgeHash>;
inline EdgeKey key_of(Edge e) { 
    if (e.v < e.u) std::swap(e.u, e.v);
    return {e.u, e.v};
}
// 统计每对端点之间的边重数
inline Counts count_edges(const Graph& g) {
    Counts counts;
    for (EdgeId id : g.edge_ids()) ++counts[key_of(g.edge(id))];
    return counts;
}
// 按重数添加边
inline void append_edges( Graph& out, EdgeKey key, std::size_t count ) {
    for (std::size_t i = 0; i < count; ++i) out.add_edge(key.first, key.second);
}

//图结构修改
inline bool Graph::add_vertex(VertexId v) {
    if (has_vertex(v))return false;
    do_add_vertex(v);
    return true;
}
inline EdgeId Graph::add_edge(VertexId u, VertexId v) {
    if (!has_vertex(u) || !has_vertex(v)) throw std::out_of_range("edge endpoint does not exist");
    return do_add_edge(u, v);
}
inline bool Graph::remove_edge(EdgeId id) {
    if (!has_edge_id(id))return false;
    do_remove_edge(id);
    return true;
}
inline std::size_t Graph::remove_edges( VertexId u,VertexId v ) {
    if (!has_vertex(u) || !has_vertex(v))return 0;
    std::size_t removed = 0;
    for (EdgeId id : incident_edges(u)) {
        Edge e = edge(id);
        if ((e.u == u && e.v == v) || (e.u == v && e.v == u)) {
            do_remove_edge(id);
            ++removed;
        }
    }
    return removed;
}
//基础查询
inline bool Graph::empty() const noexcept {return vertex_count() == 0;}
//边导出子图
inline void Graph::edge_induced_subgraph_into( const std::vector<EdgeId>& selected, Graph& out ) const {
    if (&out == this) throw std::invalid_argument( "output graph must be distinct from inputs");
    for (EdgeId id : selected) if (!has_edge_id(id)) throw std::out_of_range( "selected edge does not exist" );            
    out.clear();
    std::unordered_set<EdgeId> seen;
    for (EdgeId id : selected) {
        if (!seen.insert(id).second) continue;
        Edge e = edge(id);
        out.add_vertex(e.u);
        out.add_vertex(e.v);
        out.add_edge(e.u, e.v);
    }
}
//补图
inline void Graph::complement_into(Graph& out) const {
    if (&out == this) throw std::invalid_argument( "output graph must be distinct from inputs");
    out.clear();
    auto vs = vertices();
    for (VertexId v : vs) out.add_vertex(v);
    for (std::size_t i = 0; i < vs.size(); ++i) {
        for (std::size_t j = i + 1; j < vs.size(); ++j) {
            if (!has_edge(vs[i], vs[j])) out.add_edge(vs[i], vs[j]);            
        }
    }
}
//图的并
inline void Graph::union_into( const Graph& other, Graph& out ) const {
    if (&out == this || &out == &other) throw std::invalid_argument( "output graph must be distinct from inputs" );
    out.clear();
    for (VertexId v : vertices()) out.add_vertex(v);    
    for (VertexId v : other.vertices()) out.add_vertex(v);
    auto counts = count_edges(*this);
    for (auto [key, count] : count_edges(other)) {
        auto& current = counts[key];
        current = std::max(current, count);
    }
    for (auto [key, count] : counts) append_edges(out, key, count);
}
//图的交
inline void Graph::intersection_into( const Graph& other, Graph& out ) const {
    if (&out == this || &out == &other) throw std::invalid_argument( "output graph must be distinct from inputs" );
    out.clear();
    const Graph* smaller = this;
    const Graph* larger = &other;
    if (smaller->vertex_count() > larger->vertex_count()) std::swap(smaller, larger);
    for (VertexId v : smaller->vertices()) if (larger->has_vertex(v)) out.add_vertex(v);        
    
    const Graph* smaller_edges = this;
    const Graph* larger_edges = &other;
    if (smaller_edges->edge_count() > larger_edges->edge_count()) std::swap(smaller_edges, larger_edges);
    auto counts = count_edges(*smaller_edges);
    for (const auto& [key, count] : counts) {
        std::size_t other_count = larger_edges->edge_multiplicity( key.first, key.second );
        append_edges( out, key, std::min(count, other_count) );
    }
}
//不交并
inline VertexRemap Graph::disjoint_union_into( const Graph& other, Graph& out ) const {
    if (&out == this || &out == &other) {
        throw std::invalid_argument( "output graph must be distinct from inputs" );
    }    
    auto left = vertices();
    auto right = other.vertices();
    if (left.size() >std::numeric_limits<std::size_t>::max() - right.size()) {
        throw std::overflow_error( "vertex count overflow" );
    }
    std::size_t total = left.size() + right.size();
    if (static_cast<std::uintmax_t>(total) > 
        static_cast<std::uintmax_t>( std::numeric_limits<VertexId>::max()) + 1) {
        throw std::overflow_error( "too many vertices for int vertex IDs");
    }
    out.clear();
    VertexRemap remap;
    for (std::size_t i = 0; i < left.size(); ++i) {
        VertexId newid = static_cast<VertexId>(i);
        remap.left.emplace(left[i], newid);
        out.add_vertex(newid);
    }
    for (std::size_t i = 0; i < right.size(); ++i) {
        VertexId newid = static_cast<VertexId>(left.size() + i);
        remap.right.emplace(right[i], newid);
        out.add_vertex(newid);
    }
    for (EdgeId id : edge_ids()) {
        Edge e = edge(id);
        out.add_edge( remap.left.at(e.u),remap.left.at(e.v));
    }
    for (EdgeId id : other.edge_ids()) {
        Edge e = other.edge(id);
        out.add_edge( remap.right.at(e.u), remap.right.at(e.v) );
    }
    return remap;
}
//联
inline VertexRemap Graph::join_into( const Graph& other, Graph& out ) const {
    if (&out == this || &out == &other) {
        throw std::invalid_argument( "output graph must be distinct from inputs" );
    }    
    auto remap = disjoint_union_into(other, out);
    const auto left = vertices();
    const auto right = other.vertices();
    // 添加所有跨图顶点对之间的边
    for (VertexId u : left) {
        for (VertexId v : right) {
            out.add_edge( remap.left.at(u), remap.right.at(v) );
        }
    }
    return remap;
}
} // namespace graphlib
