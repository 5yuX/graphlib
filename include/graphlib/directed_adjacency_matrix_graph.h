#pragma once
#include "graphlib/directed_graph.h"

namespace graphlib {

class DirectedAdjacencyMatrixGraph : public DirectedGraph {
private:
    std::vector<VertexId> vertices_;
    std::unordered_map<VertexId, std::size_t> index_;
    std::unordered_map<EdgeId, Edge> edges_;
    std::vector<std::vector<std::vector<EdgeId>>> matrix_;
    EdgeId next_id_ = 0;

public:
    std::size_t vertex_count() const noexcept override { return vertices_.size(); }
    std::size_t edge_count() const noexcept override { return edges_.size(); }
    bool has_vertex(VertexId v) const noexcept override { return index_.contains(v); }
    bool has_edge_id(EdgeId id) const noexcept override { return edges_.contains(id); }
    std::vector<VertexId> vertices() const override { return vertices_; }
    std::vector<EdgeId> edge_ids() const override {
        std::vector<EdgeId> result;
        result.reserve(edges_.size());
        for (const auto& [id,e] : edges_) result.push_back(id);
        return result;
    }
    Edge edge(EdgeId id) const override { return edges_.at(id); }
    std::vector<EdgeId> out_edges(VertexId v) const override {
        std::vector<EdgeId> result;
        for (const auto& cell : matrix_.at(index_.at(v)))
            result.insert(result.end(),cell.begin(),cell.end());
        return result;
    }
    std::vector<EdgeId> in_edges(VertexId v) const override {
        std::vector<EdgeId> result;
        std::size_t j = index_.at(v);
        for (const auto& row : matrix_)
            result.insert(result.end(),row[j].begin(),row[j].end());
        return result;
    }
    bool has_edge(VertexId u, VertexId v) const override {
        if (!has_vertex(u) || !has_vertex(v)) return false;
        return !matrix_[index_.at(u)][index_.at(v)].empty();
    }
    std::size_t edge_multiplicity(VertexId u, VertexId v) const override {
        if (!has_vertex(u) || !has_vertex(v)) return 0;
        return matrix_[index_.at(u)][index_.at(v)].size();
    }
    void clear() override {
        vertices_.clear(); index_.clear(); edges_.clear(); matrix_.clear();
        next_id_=0;
    }
protected:
    void do_add_vertex(VertexId v) override {
        std::size_t n = vertices_.size();
        std::size_t extended = 0;
        try {
            for (auto& row : matrix_) {
                row.emplace_back();
                ++extended;
            }
            matrix_.emplace_back(n+1);
        } catch (...) {
            for (std::size_t i=0;i<extended;++i) matrix_[i].pop_back();
            throw;
        }
        try { index_.emplace(v,n); }
        catch (...) {
            matrix_.pop_back();
            for (auto& row : matrix_) row.pop_back();
            throw;
        }
        try { vertices_.push_back(v); }
        catch (...) {
            index_.erase(v);
            matrix_.pop_back();
            for (auto& row : matrix_) row.pop_back();
            throw;
        }
    }
    EdgeId do_add_edge(VertexId u, VertexId v) override {
        if (next_id_ == std::numeric_limits<EdgeId>::max())
            throw std::overflow_error("EdgeId exhausted");
        EdgeId id = next_id_;
        auto& cell = matrix_[index_.at(u)][index_.at(v)];
        cell.push_back(id);
        try { edges_.emplace(id,Edge{u,v}); }
        catch (...) { cell.pop_back(); throw; }
        ++next_id_;
        return id;
    }
    void do_remove_edge(EdgeId id) override {
        Edge e = edges_.at(id);
        std::erase(matrix_[index_.at(e.u)][index_.at(e.v)],id);
        edges_.erase(id);
    }
    void do_remove_vertex(VertexId v) override {
        std::size_t i = index_.at(v);
        matrix_.erase(matrix_.begin()+static_cast<std::ptrdiff_t>(i));
        for (auto& row : matrix_)
            row.erase(row.begin()+static_cast<std::ptrdiff_t>(i));
        vertices_.erase(vertices_.begin()+static_cast<std::ptrdiff_t>(i));
        index_.erase(v);
        for (std::size_t j=i;j<vertices_.size();++j) index_.at(vertices_[j])=j;
    }
};
} // namespace graphlib
