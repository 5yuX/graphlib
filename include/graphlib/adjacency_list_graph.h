#pragma once

#include <graphlib/graph.h>
#include <graphlib/weighted_graph.h>

#include <limits>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace graphlib {
// 无向无权多重图：邻接表实现
class AdjacencyListGraph : public Graph {
private:
    std::vector<VertexId> vertices_;
    std::unordered_map<VertexId, std::size_t> index_;

    std::vector<std::unordered_set<EdgeId>> incident_;    
    std::vector<std::size_t> degrees_;
    std::unordered_map<EdgeId, Edge> edges_;
    std::unordered_map< EdgeKey, std::size_t, EdgeHash > multiplicity_;
    EdgeId next_edge_id_ = 0;
public:
    AdjacencyListGraph() = default;
    bool remove_vertex(VertexId v) override {
        auto it = index_.find(v);
        if (it == index_.end()) return false;
        const std::size_t i = it->second;
        while (!incident_[i].empty()) do_remove_edge(*incident_[i].begin());        
        do_remove_vertex(v);
        return true;
    }
    // 清空图
    void clear() override {
        vertices_.clear();
        index_.clear();
        incident_.clear();
        degrees_.clear();
        edges_.clear();
        multiplicity_.clear();
        next_edge_id_=0;
    }
    //基本查询与枚举
    std::size_t vertex_count() const noexcept override { return vertices_.size(); }
    std::size_t edge_count() const noexcept override { return edges_.size(); }
    bool has_vertex(VertexId v) const noexcept override { return index_.contains(v); }
    bool has_edge_id(EdgeId id) const noexcept override { return edges_.contains(id); }
    std::vector<VertexId> vertices() const override { return vertices_; }
    std::vector<EdgeId> edge_ids() const override {
        std::vector<EdgeId> result;
        result.reserve(edges_.size());
        for (const auto& [id, e] : edges_) result.push_back(id);
        return result;
    }
    Edge edge(EdgeId id) const override { return edges_.at(id);}
    std::vector<EdgeId> incident_edges(VertexId v) const override {
        const auto& ids = incident_.at(index_.at(v));
        return {ids.begin(), ids.end()};
    }
    //基本属性
    bool has_edge( VertexId u, VertexId v ) const override { return multiplicity_.contains(key_of({u, v})); }
    std::size_t edge_multiplicity( VertexId u, VertexId v ) const override {
        auto it = multiplicity_.find(key_of({u, v}));
        if (it == multiplicity_.end()) return 0;
        return it->second;
    }
    std::size_t degree(VertexId v) const override { return degrees_.at(index_.at(v)); }
    std::vector<VertexId> neighbors(VertexId v) const override {
        const auto& ids = incident_.at(index_.at(v));
        std::unordered_set<VertexId> seen;
        std::vector<VertexId> result;
        result.reserve(ids.size());
        for (EdgeId id : ids) {
            Edge e = edges_.at(id);
            VertexId w = (e.u == v) ? e.v : e.u;
            if (seen.insert(w).second) result.push_back(w);            
        }
        return result;
    }
    //点导出子图
    void vertex_induced_subgraph_into( const std::vector<VertexId>& selected, Graph& out ) const override {
        if (&out == this) throw std::invalid_argument( "output graph must be distinct from input" );        
        std::unordered_set<VertexId> allowed;
        std::vector<VertexId> unique;
        allowed.reserve(selected.size());
        unique.reserve(selected.size());
        for (VertexId v : selected) {
            if (!has_vertex(v)) throw std::out_of_range("selected vertex does not exist");            
            if (allowed.insert(v).second) unique.push_back(v);
        }
        out.clear();
        for (VertexId v : unique) out.add_vertex(v);
        for (VertexId v : unique) {
            for (EdgeId id : incident_[index_.at(v)]) {
                Edge e = edges_.at(id);
                if (e.u == v && allowed.contains(e.v)) out.add_edge(e.u, e.v);                
            }
        }
    }
protected:
    //底层存储修改
    void do_add_vertex(VertexId v) override {
        const std::size_t i = vertices_.size();
        vertices_.push_back(v);
        try {
            incident_.emplace_back();
        } catch (...) {
            vertices_.pop_back();
            throw;
        }
        try {
            degrees_.push_back(0);
        } catch (...) {
            incident_.pop_back();
            vertices_.pop_back();
            throw;
        }
        try {
            index_.emplace(v, i);
        } catch (...) {
            degrees_.pop_back();
            incident_.pop_back();
            vertices_.pop_back();
            throw;
        }
    }
    EdgeId do_add_edge( VertexId u, VertexId v ) override {
        if (next_edge_id_ == std::numeric_limits<EdgeId>::max()) throw std::overflow_error( "EdgeId exhausted" );        
        const std::size_t i = index_.at(u);
        const std::size_t j = index_.at(v);
        const EdgeId id = next_edge_id_;
        edges_.emplace(id, Edge{u, v});
        bool added_i = false;
        bool added_j = false;
        try {
            incident_[i].insert(id);
            added_i = true;
            if (i != j) {
                incident_[j].insert(id);
                added_j = true;
            }
            ++multiplicity_[key_of({u, v})];
        } catch (...) {
            if (added_j) incident_[j].erase(id);            
            if (added_i) incident_[i].erase(id);            
            edges_.erase(id);
            throw;
        }
        ++degrees_[i];
        ++degrees_[j];
        ++next_edge_id_;
        return id;
    }
    //删除无关联边的顶点
    void do_remove_vertex(VertexId v) override {
        auto it = index_.find(v);
        if (it == index_.end()) throw std::out_of_range( "vertex does not exist" );
        const std::size_t i = it->second;
        if (!incident_[i].empty()) throw std::logic_error( "vertex still has incident edges" );
        const std::size_t last = vertices_.size() - 1;
        if (i != last) {
            VertexId moved = vertices_[last];
            vertices_[i] = moved;
            incident_[i] = std::move(incident_[last]);
            degrees_[i] = degrees_[last];
            index_.at(moved) = i;
        }
        index_.erase(it);
        vertices_.pop_back();
        incident_.pop_back();
        degrees_.pop_back();
    }
    void do_remove_edge(EdgeId id) override {
        auto it = edges_.find(id);
        if (it == edges_.end()) throw std::out_of_range( "edge does not exist" );        
        const Edge e = it->second;
        const std::size_t i = index_.at(e.u);
        const std::size_t j = index_.at(e.v);
        incident_[i].erase(id);
        if (i != j) incident_[j].erase(id);
        --degrees_[i];
        --degrees_[j];
        auto count_it = multiplicity_.find(key_of(e));
        if (--count_it->second == 0) multiplicity_.erase(count_it);
        edges_.erase(it);
    }
};
} // namespace graphlib