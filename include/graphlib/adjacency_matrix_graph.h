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
class AdjacencyMatrixGraph : public Graph {
private:
    struct EdgeRecord {
        Edge endpoints;
        std::size_t pos_u;
        std::size_t pos_v;
    };
    std::vector<VertexId> vertices_;
    std::unordered_map<VertexId, std::size_t> index_;
    std::vector<std::vector<std::size_t>> matrix_;
    std::vector<std::vector<EdgeId>> incident_;
    std::vector<std::size_t> degrees_;
    std::unordered_map<EdgeId, EdgeRecord> edges_;
    EdgeId next_edge_id_ = 0;
    std::size_t index_of(VertexId v) const {
        auto it = index_.find(v);
        if (it == index_.end()) throw std::out_of_range( "vertex does not exist" );        
        return it->second;
    }
    //从指定顶点的关联边表中删除一个记录
    void erase_incidence( std::size_t vi, std::size_t pos ) {
        auto& ids = incident_[vi];
        EdgeId moved = ids.back();
        ids[pos] = moved;
        ids.pop_back();
        if (pos < ids.size()) {
            auto& record = edges_.at(moved);
            VertexId v = vertices_[vi];
            if (record.endpoints.u == v) {
                record.pos_u = pos;
                if (record.endpoints.v == v) record.pos_v = pos;
            } else record.pos_v = pos;
        }
    }
public:
    AdjacencyMatrixGraph() = default;
    //图的基本信息
    std::size_t vertex_count() const noexcept override { return vertices_.size(); }
    std::size_t edge_count() const noexcept override { return edges_.size(); }
    bool has_vertex(VertexId v) const noexcept override { return index_.contains(v); }
    bool has_edge_id(EdgeId id) const noexcept override { return edges_.contains(id); }
    bool has_edge( VertexId u, VertexId v ) const override {
        auto it_u = index_.find(u);
        auto it_v = index_.find(v);
        return it_u != index_.end() && it_v != index_.end() &&
               matrix_[it_u->second][it_v->second] != 0;
    }
    std::vector<VertexId> vertices() const override { return vertices_; }
    std::vector<EdgeId> edge_ids() const override {
        std::vector<EdgeId> result;
        result.reserve(edges_.size());
        for (const auto& item : edges_) result.push_back(item.first);
        return result;
    }
    Edge edge(EdgeId id) const override { return edges_.at(id).endpoints; }
    std::vector<EdgeId> incident_edges(VertexId v) const override { return incident_.at(index_of(v)); }
    std::size_t edge_multiplicity( VertexId u, VertexId v ) const override {
        auto it_u = index_.find(u);
        auto it_v = index_.find(v);
        if (it_u == index_.end() || it_v == index_.end()) return 0;
        return matrix_[it_u->second][it_v->second];
    }
    std::size_t degree(VertexId v) const override { return degrees_.at(index_of(v)); }
    std::vector<VertexId> neighbors(VertexId v) const override {
        std::size_t i = index_of(v);
        std::vector<VertexId> result;
        for (std::size_t j = 0; j < vertices_.size(); ++j) if (matrix_[i][j] != 0) result.push_back(vertices_[j]);
        return result;
    }
    //图修改
    bool remove_vertex(VertexId v) override {
        auto it = index_.find(v);
        if (it == index_.end()) return false;
        std::size_t i = it->second;
        while (!incident_[i].empty()) do_remove_edge(incident_[i].back());        
        do_remove_vertex(v);
        return true;
    }
    void clear() override {
        vertices_.clear();
        index_.clear();
        matrix_.clear();
        incident_.clear();
        degrees_.clear();
        edges_.clear();
        next_edge_id_=0;        
    }
    //子图
    void vertex_induced_subgraph_into( const std::vector<VertexId>& selected, Graph& out ) const override {
        if (&out == this) throw std::invalid_argument( "output graph must differ from input" );
        std::vector<VertexId> chosen;
        chosen.reserve(selected.size());
        std::unordered_set<VertexId> seen;
        for (VertexId v : selected) {
            if (!has_vertex(v)) throw std::out_of_range( "selected vertex does not exist" );            
            if (seen.insert(v).second) chosen.push_back(v);            
        }
        out.clear();
        for (VertexId v : chosen) out.add_vertex(v);
        for (std::size_t i = 0; i < chosen.size(); ++i) {
            for (std::size_t j = i; j < chosen.size(); ++j) {
                std::size_t count = matrix_[index_of(chosen[i])] [index_of(chosen[j])];
                for (std::size_t t = 0; t < count; ++t) out.add_edge(chosen[i], chosen[j]);                
            }
        }
    }
protected:
    //底层图修改
    //添加点
    void do_add_vertex(VertexId v) override {
        std::size_t n = vertices_.size();
        if (n == std::numeric_limits<std::size_t>::max()) throw std::length_error("too many vertices");
        vertices_.reserve(n + 1);
        degrees_.reserve(n + 1);
        incident_.reserve(n + 1);
        matrix_.reserve(n + 1);
        for (auto& row : matrix_) row.reserve(n + 1);
        std::vector<std::size_t> new_row(n + 1, 0);
        index_.emplace(v, n);
        vertices_.push_back(v);
        degrees_.push_back(0);
        incident_.emplace_back();
        for (auto& row : matrix_) row.push_back(0);
        matrix_.push_back(std::move(new_row));
    }
    //添加边
    EdgeId do_add_edge( VertexId u, VertexId v ) override {
        std::size_t i = index_of(u);
        std::size_t j = index_of(v);

        const auto max_count = std::numeric_limits<std::size_t>::max();
        if (next_edge_id_ == std::numeric_limits<EdgeId>::max()) throw std::overflow_error("edge IDs exhausted");
        if (matrix_[i][j] == max_count || degrees_[i] > max_count - (i == j ? 2U : 1U) ||
            (i != j && degrees_[j] == max_count)) throw std::overflow_error( "degree or multiplicity overflow" );
            
        EdgeId id = next_edge_id_;
        EdgeRecord record{
            {u, v},
            incident_[i].size(),
            incident_[j].size()
        };
        auto [it, inserted] = edges_.emplace(id, record);
        (void)inserted;
        bool added_to_u = false;
        try {
            incident_[i].push_back(id);
            added_to_u = true;
            if (i != j) incident_[j].push_back(id);            
        } catch (...) {
            if (added_to_u) incident_[i].pop_back();
            edges_.erase(it);
            throw;
        }
        ++matrix_[i][j];
        if (i != j) ++matrix_[j][i];
        ++degrees_[i];
        ++degrees_[j];
        ++next_edge_id_;
        return id;
    }
    void do_remove_edge(EdgeId id) override {
        auto it = edges_.find(id);
        if (it == edges_.end()) throw std::out_of_range( "edge ID does not exist" );        
        EdgeRecord record = it->second;
        std::size_t i = index_of(record.endpoints.u);
        std::size_t j = index_of(record.endpoints.v);
        erase_incidence(i, record.pos_u);
        if (i != j) erase_incidence(j, record.pos_v);
        --matrix_[i][j];
        if (i != j) --matrix_[j][i];
        --degrees_[i];
        --degrees_[j];
        edges_.erase(it);
    }
    //删除顶点
    void do_remove_vertex(VertexId v) override {
        std::size_t i = index_of(v);
        if (!incident_[i].empty()) throw std::logic_error( "cannot erase vertex with incident edges" );
        index_.erase(v);
        vertices_.erase(vertices_.begin() + i);
        degrees_.erase(degrees_.begin() + i);
        incident_.erase(incident_.begin() + i);        
        matrix_.erase(matrix_.begin() + i);
        for (auto& row : matrix_) row.erase(row.begin() + i);
        for (std::size_t k = i; k < vertices_.size(); ++k) index_.at(vertices_[k]) = k;
    }
};
} // namespace graphlib