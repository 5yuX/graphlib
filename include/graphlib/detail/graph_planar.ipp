#pragma once

#include <graphlib/graph.h>

#include <algorithm>
#include <cstddef>
#include <functional>
#include <queue>
#include <set>
#include <limits>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace graphlib::detail {
inline bool planar_block_DMP(
    const Graph& g,
    const std::vector<EdgeId>& block,
    PlanarEmbedding* out = nullptr
) {
    if (!out && block.size() <= 1) return true;
    if (block.size() >= std::numeric_limits<int>::max()-1)
        throw std::length_error("block too large for local numbering");

    //把一个块重新编号为局部图。
    std::unordered_map<VertexId, int> id;
    std::vector<std::vector<std::pair<int, int>>> adj(1);
    std::vector<std::pair<int, int>> edge;
    auto get = [&](VertexId u) {
        if (!id.count(u)) {
            id[u] = static_cast<int>(adj.size());
            adj.emplace_back();
        }
        return id[u];
    };
    std::set<std::pair<VertexId, VertexId>> seen;
    for (EdgeId eid : block) {
        Edge e = g.edge(eid);
        if (e.u == e.v || !seen.insert(std::minmax(e.u, e.v)).second) continue;
        int u = get(e.u);
        int v = get(e.v);
        int k = static_cast<int>(edge.size());
        adj[u].push_back({v, k});
        adj[v].push_back({u, k});
        edge.push_back({u, v});
    }

    int n = static_cast<int>(adj.size()) - 1;
    int m = static_cast<int>(edge.size());
    if (m <= 1) {
        if (out && m == 1) out->push_back({{seen.begin()->first, seen.begin()->second}});
        return true;
    }
    int r = edge[0].first;
    std::vector<int> p(n + 1, -1);
    std::function<bool(int)> dfs = [&](int s) {
        for (auto& it : adj[s]) {
            if (p[it.first] != -1) continue;
            if (p[s] == it.second) continue;
            p[it.first] = it.second;
            if (it.first == r) return true;
            if (dfs(it.first)) return true;
        }
        return false;
    };
    auto other = [](int u, const std::pair<int, int>& p) { return p.first == u ? p.second : p.first; };
    std::vector<int> H;
    std::vector<bool> hv(n + 1, 0), he(m, 0);
    std::unordered_map<int, int> mian;
    if (!dfs(r)) return true;
    hv[r] = 1;
    int cur = other(r, edge[p[r]]);
    H.push_back(p[r]);
    he[p[r]] = 1;
    mian.insert({r, p[r]});
    while (cur != r) {
        H.push_back(p[cur]);
        he[p[cur]] = 1;
        hv[cur] = 1;
        mian.insert({cur, p[cur]});
        cur = other(cur, edge[p[cur]]);
    }
    std::vector<std::unordered_map<int, int>> f;
    std::unordered_map<int, int> outer;
    for (auto& [u, eid] : mian) outer[other(u, edge[eid])] = eid;
    f.push_back(std::move(mian));
    f.push_back(std::move(outer));
    while (H.size() != static_cast<std::size_t>(m)) {
        std::vector<std::vector<int>> B;
        std::vector<bool> vis(m, 0);
        for (int i = 0; i < m; i++) {
            if (vis[i]) continue;
            vis[i] = 1;
            if (he[i]) continue;
            if (hv[edge[i].first] && hv[edge[i].second]) {
                B.push_back({i});
                continue;
            }
            std::queue<int> bfs;
            std::vector<int> b;
            b.push_back(i);
            if (!hv[edge[i].first]) bfs.push(edge[i].first);
            if (!hv[edge[i].second]) bfs.push(edge[i].second);
            while (!bfs.empty()) {
                int u = bfs.front();
                bfs.pop();
                for (auto& it : adj[u]) {
                    if (vis[it.second]) continue;
                    vis[it.second] = 1;
                    b.push_back(it.second);
                    int v = it.first;
                    if (!hv[v]) bfs.push(v);
                }
            }
            B.push_back(std::move(b));
        }
        std::vector<std::vector<int>> F(B.size());
        int ptr = -1;
        for (int i = 0; i < static_cast<int>(B.size()); i++) {
            for (int j = 0; j < static_cast<int>(f.size()); j++) {
                auto& it = f[j];
                bool flag = 1;
                for (auto& itt : B[i]) {
                    if (hv[edge[itt].first] && !it.count(edge[itt].first)) {
                        flag = 0;
                        break;
                    }
                    if (hv[edge[itt].second] && !it.count(edge[itt].second)) {
                        flag = 0;
                        break;
                    }
                }
                if (flag) F[i].push_back(j);
            }
            if (F[i].empty()) return false;
            if (F[i].size() == 1) ptr = i;
        }
        if (B.empty()) return false;
        if (ptr == -1) ptr = 0;
        auto& fragment = B[ptr];
        std::vector<int> P;
        int start = -1;
        for (auto& it : fragment) {
            if (hv[edge[it].first]) {
                start = edge[it].first;
                break;
            }
            if (hv[edge[it].second]) {
                start = edge[it].second;
                break;
            }
        }
        std::fill(p.begin(), p.end(), -1);
        std::unordered_set<int> e(fragment.begin(), fragment.end());
        std::function<int(int)> dfs_ = [&](int s) {
            for (auto& it : adj[s]) {
                if (p[it.first] != -1) continue;
                if (!e.count(it.second)) continue;
                p[it.first] = it.second;
                if (hv[it.first]) return it.first;
                int v = dfs_(it.first);
                if (v) return v;
            }
            return 0;
        };
        if (start < 0) return false;
        p[start] = -2;
        int end = dfs_(start);
        if (!end) return false;
        int tmp = end;
        while (tmp != start) {
            P.push_back(p[tmp]);
            tmp = other(tmp, edge[P.back()]);
        }
        int ff = F[ptr].front();
        std::unordered_map<int, int> X, Y;
        int current = start;
        while (current != end) {
            X.insert({current, f[ff].at(current)});
            current = other(current, edge[f[ff].at(current)]);
        }
        for (int i = 0; i < static_cast<int>(P.size()); i++) {
            X.insert({current, P[i]});
            current = other(current, edge[P[i]]);
        }
        current = end;
        while (current != start) {
            Y.insert({current, f[ff].at(current)});
            current = other(current, edge[f[ff].at(current)]);
        }
        for (int i = static_cast<int>(P.size()) - 1; i >= 0; i--) {
            Y.insert({current, P[i]});
            current = other(current, edge[P[i]]);
        }
        f[ff] = std::move(X);
        f.push_back(std::move(Y));
        for (auto& it : P) {
            H.push_back(it);
            he[it] = 1;
            hv[edge[it].first] = 1;
            hv[edge[it].second] = 1;
        }
    }
    if (out) {
        std::vector<VertexId> vr(n + 1);
        for (auto [v, i] : id) vr[i] = v;
        auto& faces = out->emplace_back();
        for (const auto& face : f) {
            auto& boundary = faces.emplace_back();
            int u = face.begin()->first;
            for (std::size_t i = 0; i < face.size(); i++) {
                boundary.push_back(vr[u]);
                u = other(u, edge[face.at(u)]);
            }
        }
    }
    return true;
}
} // namespace graphlib::detail

namespace graphlib {
inline bool Graph::is_planar_DMP() const {
    for (const auto& b : blocks()) {
        if (b.size() <= 1) continue;
        if (!detail::planar_block_DMP(*this, b)) return false;
    }
    return true;
}
inline std::optional<PlanarEmbedding> Graph::planar_embedding_DMP() const {
    PlanarEmbedding result;
    for (const auto& b : blocks()) {
        if (!detail::planar_block_DMP(*this, b, &result)) return std::nullopt;
    }
    return result;
}
} // namespace graphlib
