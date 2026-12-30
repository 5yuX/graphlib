#pragma once
#include <graphlib/graph.h>
#include <bit>
#include <numeric>
#include <limits>

namespace graphlib {
    inline std::optional<std::unordered_set<EdgeId>> Graph::perfect_matching() const {
        if(vertex_count()%2)return std::nullopt;
        auto M=maximum_matching_Blossom();
        if(M.size()!=vertex_count()/2)return std::nullopt;
        return M;
    }
    inline bool Graph::has_perfect_matching() const {
        return perfect_matching().has_value();
    }
    inline std::unordered_set<EdgeId> Graph::maximum_matching_Blossom() const {
        const auto vr=vertices();
        if(vr.size()>=std::numeric_limits<int>::max())throw std::length_error("too many vertices");
        int n=static_cast<int>(vr.size());
        std::unordered_map<VertexId,int> index;
        for(int i=1;i<=n;i++)index.emplace(vr[i-1],i);
        std::vector<std::vector<int>> adj(n+1);
        for(auto id:edge_ids()){
            auto ed=edge(id);
            if(ed.u==ed.v)continue;
            int u=index.at(ed.u),v=index.at(ed.v);
            adj[u].push_back(v);
            adj[v].push_back(u);
        }
        std::vector<int>mat(n+1);
        for(int i=1;i<=n;i++){
            if(adj[i].empty())continue;
            if(mat[i]!=0)continue;
            for(auto &it:adj[i]){
                if(mat[it]!=0)continue;
                mat[i]=it;
                mat[it]=i;
                break;
            }
        }

        std::vector<int>base(n+1);std::iota(base.begin(), base.end(), 0);
        std::vector<int>p(n+1,0);int end;
        std::function<int(int ,int )>find_base=[&](int u,int v){
            std::unordered_set<int>r;
            int i=0;int d[]={u,v};
            while (d[0] || d[1]) {
                if(d[i]){
                    if(r.count(base[d[i]])!=0) return base[d[i]];
                    r.insert(base[d[i]]);
                    if(mat[base[d[i]]]!=0)d[i]=p[mat[base[d[i]]]];
                    else d[i]=0;
                }
                i=1-i;
            }
            return 0;
        };
        std::vector<bool> mark_(n + 1);
        std::function<void(int,int,int)>mark=[&](int v,int b,int child){
            while (base[v]!=b) {
                mark_[base[v]] = true;
                mark_[base[mat[v]]] = true;
                p[v]=child;
                child=mat[v];
                v =p[mat[v]];
            }
        };
        for(int r=1;r<=n;r++) {
            if(mat[r]!=0)continue;
            bool flat=false;end=0;
            std::vector<int>vis(n+1,-1);
            std::queue<int>bfs;bfs.push(r);vis[r]=0;
            std::iota(base.begin(),base.end(),0);
            std::fill(p.begin(),p.end(),0);

            while (!bfs.empty() && !flat) {
                int cur=bfs.front();bfs.pop();vis[cur]=2;
                for(auto it :adj[cur]){
                    if(base[it]==base[cur] || mat[cur]==it) continue;
                    if(vis[it]==-1){
                        p[it]=cur;
                        if(mat[it]==0){end=it;flat=true;break;}
                        vis[it]=1;bfs.push(mat[it]);vis[mat[it]]=0;
                    }
                    if(vis[it]==1)continue;
                    if(vis[it]==2 || vis[it]==0){
                        int b = find_base(it,cur);
                        std::fill(mark_.begin(), mark_.end(), false);
                        mark(cur,b,it);
                        mark(it,b,cur);
                        for (int x = 1; x <= n; x++) {
                            if (mark_[base[x]]) {
                                base[x] = b;
                                if (vis[x]==1) {
                                    vis[x] = 0;
                                    bfs.push(x);
                                }
                            }
                        }
                    }
                }
            }

            if(flat){
                int pa;int pre;
                while (end!=0) {
                    pa=p[end];
                    pre=mat[pa];
                    mat[end]=pa;mat[pa]=end;
                    end=pre;
                }
            }
        }
        std::unordered_set<EdgeId> M;
        for(auto id:edge_ids()){
            auto ed=edge(id);
            int u=index.at(ed.u),v=index.at(ed.v);
            if(mat[u]!=v)continue;
            M.insert(id);
            mat[u]=mat[v]=0;
        }
        return M;
    }
    inline std::unordered_set<EdgeId> Graph::minimum_edge_cover() const {
        auto M=maximum_matching_Blossom();
        std::unordered_set<VertexId> saturated;
        for(auto id:M){
            auto ed=edge(id);
            saturated.insert(ed.u);
            saturated.insert(ed.v);
        }
        for(auto v:vertices()){
            if(saturated.contains(v))continue;
            auto adj=incident_edges(v);
            if(adj.empty())throw std::domain_error("isolated vertex has no edge cover");
            M.insert(adj.front());
        }
        return M;
    }
}

namespace graphlib::detail {
    //边染色
    inline std::unordered_map<EdgeId,int> edge_coloring(const Graph& g,bool bipartite){
        auto vr=g.vertices();
        auto ids=g.edge_ids();
        if(vr.size()>=std::numeric_limits<int>::max() || ids.size()>=std::numeric_limits<int>::max()-64)
            throw std::length_error("graph too large for local numbering");
        int n=static_cast<int>(vr.size()),m=static_cast<int>(ids.size());
        std::unordered_map<VertexId,int> index;
        for(int i=1;i<=n;++i)index.emplace(vr[i-1],i);
        std::vector<std::vector<std::pair<int,int>>> adj(n+1);
        std::vector<std::pair<int,int>> Edge(m+1);
        for(int i=1;i<=m;++i){
            auto ed=g.edge(ids[i-1]);
            if(ed.u==ed.v)throw std::invalid_argument("edge coloring requires a loopless graph");
            if(!bipartite && g.edge_multiplicity(ed.u,ed.v)>1)
                throw std::invalid_argument("Misra-Gries requires a simple graph");
            int u=index.at(ed.u),v=index.at(ed.v);
            adj[u].push_back({v,i});
            adj[v].push_back({u,i});
            Edge[i]={u,v};
        }
        int detal=0;
        for(auto& it:adj)detal=std::max(detal,static_cast<int>(it.size()));
        std::vector<int> ed(m+1,0);
        if(bipartite){
            auto left=g.is_bipartite_graph();
            if(n && left.empty())throw std::invalid_argument("DCEC requires a bipartite graph");
            std::vector<int> X,Y;
            for(int i=1;i<=n;++i){
                if(left.contains(vr[i-1]))X.push_back(i);
                else Y.push_back(i);
            }
            int c=0;

            auto mat=[&](const std::vector<int>& X,const std::vector<int>& Y,const std::vector<bool>& in){
                std::vector<int>ans;
                std::vector<bool>visit(n+1,0);
                std::vector<std::pair<int, int>>match(n+1,{0,0});
                std::function<int (int )>dfs=[&](int s){
                    for(auto &it:adj[s]){
                        if(in[it.second]==false)continue;
                        if(visit[it.first])continue;
                        visit[it.first]=true;
                        if(match[it.first].first==0 || dfs(match[it.first].first)!=-1){
                            match[it.first]={s,it.second};
                            return it.second;
                        }
                    }
                    return -1;
                };
                for(auto & it:X){
                    std::fill(visit.begin(),visit.end(),0);
                    dfs(it);
                }
                for(auto&it:Y){if(match[it].first!=0)ans.push_back(match[it].second);}
                return ans;
            };
            // MDMatching
            auto md=[&](int detal,const std::vector<bool>& in){
                std::vector<int>X_;
                for(auto &it:X){
                    int d=0;
                    for(auto& ed_:adj[it])if(in[ed_.second])d++;
                    if(d==detal)X_.push_back(it);
                }
                std::vector<int>M1=mat(X_,Y,in);
                std::vector<int>Y_;
                for(auto &it:Y){
                    int d=0;
                    for(auto& ed_:adj[it])if(in[ed_.second])d++;
                    if(d==detal)Y_.push_back(it);
                }
                std::vector<int>M2=mat(Y_,X,in);
                std::vector<int> m1(n+1,0),m2(n+1,0);
                std::vector<bool> M(m+1,0);
                for(int id:M1){
                    auto [u,v]=Edge[id];
                    m1[u]=m1[v]=id;
                    M[id]=1;
                }
                for(int id:M2){
                    auto [u,v]=Edge[id];
                    m2[u]=m2[v]=id;
                }
                for(int y:Y_){
                    if(m1[y])continue;
                    int u=y;
                    bool b=1;
                    while(true){
                        int id=b?m2[u]:m1[u];
                        if(id==0)break;
                        M[id]=b;
                        auto [a,v]=Edge[id];
                        u=(a==u?v:a);
                        b=!b;
                    }
                }
                return M;
            };

            std::function<void(int ,std::vector<int>&)>dcec=[&](int detal,std::vector<int>&e){
                if(detal<1 || e.empty())return ;
                if(detal==1){
                    c=c+1;
                    for(auto &it:e)ed[it]=c;
                    return;
                }else {
                    std::vector<bool>in(m+1,0);
                    for(auto &it:e)in[it]=1;

                    if(detal%2==1){
                        std::vector<bool>M=md(detal,in);
                        c=c+1;
                        for(int i=1;i<=m;i++)if(M[i]){ed[i]=c;in[i]=0;}
                        detal--;
                    }

                    std::vector<int> deg(n + 1, 0);
                    std::vector<int>e1,e2;
                    for (int id : e) {
                       if (!in[id]) continue;
                        auto [u, v] = Edge[id];
                        deg[u]++; deg[v]++;
                    }

                    std::vector<std::size_t> pos(n+1,0);
                    // EulerPartition
                    auto walk = [&](int u) {
                        bool b = true;
                        while (true) {
                            while (pos[u] < adj[u].size() && !in[adj[u][pos[u]].second]) pos[u]++;
                            if (pos[u] == adj[u].size()) break;
                            auto [v,id] = adj[u][pos[u]++];
                            in[id] = false;
                            if (b) e1.push_back(id);
                            else e2.push_back(id);
                            b = !b;
                            deg[u]--; deg[v]--;
                            u = v;
                        }
                    };
                    for (int u = 1; u <= n; u++)  if (deg[u] % 2 == 1) walk(u);
                    for (int u = 1; u <= n; u++)  while (deg[u] > 0) walk(u);
                    dcec(detal/2,e1);dcec(detal/2,e2);
                }
            };

            std::vector<int>e0;for(int i=1;i<=m;i++)e0.push_back(i);
            dcec(detal,e0);
        }else {
            int K = detal + 1;
            std::vector<std::vector<int>> at(n+1, std::vector<int>(K+1, 0) );
            int blocks = (K+63)/64;
            std::vector<std::vector<std::uint64_t>> freeMask(n+1, std::vector<std::uint64_t>(blocks, 0));
            for(int v=1; v<=n; v++){
                for(int a=1; a<=K; a++){
                    freeMask[v][(a-1)/64] |= 1ULL << ((a-1)%64);
                }
            }
            auto idlecolor = [&](int v)->int {
                for(int b=0; b<blocks; b++){
                    if(freeMask[v][b]){
                        return b*64 + std::countr_zero(freeMask[v][b]) + 1;
                    }
                }
                return 0;
            };
            auto mark = [&](int v, int a, int id){
                at[v][a] = id;
                auto &w = freeMask[v][(a-1)/64];
                std::uint64_t bit = 1ULL << ((a-1)%64);
                if(id) w &= ~bit;
                else w |= bit;
            };
            auto paint = [&](int id, int a){
                auto [u,v] = Edge[id];
                int old = ed[id];
                if(old){
                    mark(u,old,0);
                    mark(v,old,0);
                }
                ed[id] = a;
                if(a){
                    mark(u,a,id);
                    mark(v,a,id);
                }
            };
            auto other = [&](int id, int v){
                auto [a,b] = Edge[id];
                return a==v ? b : a;
            };
            for(int i=1;i<=m;++i){
                if(ed[i])continue;
                std::vector<int> y{Edge[i].second},e{i};
                int x=Edge[i].first;
                int beta=0,repeat=-1;
                while(true){
                    beta=idlecolor(y.back());
                    int id=at[x][beta];
                    if(!id)break;
                    int v=other(id,x);
                    for(int j=0;j<static_cast<int>(y.size());++j){
                        if(y[j]==v){repeat=j;break;}
                    }
                    if(repeat!=-1)break;
                    y.push_back(v);
                    e.push_back(id);
                }
                auto rotate = [&](int p,int a){
                    for(int j=0; j<p; j++){
                        int color = ed[e[j+1]];

                        paint(e[j+1],0);
                        paint(e[j],color);
                    }

                    paint(e[p],a);
                };
                if(repeat==-1){
                    rotate(static_cast<int>(y.size())-1,beta);
                    continue;
                }
                if(repeat==0)throw std::logic_error("invalid fan");
                int alpha = idlecolor(x);
                // 从 x 出发构造 alpha-beta 交错链
                // {边编号,交换后的颜色}
                std::vector<std::pair<int,int>> path;
                int u = x;
                int cur = beta;
                while(int id = at[u][cur]){
                    int nxt = alpha ^ beta ^ cur;
                    path.push_back({id,nxt});
                    u = other(id,u);
                    cur = nxt;
                }

                // 全部撤销，再重新染色
                for(auto [id,a]:path) paint(id,0);
                for(auto [id,a]:path) paint(id,a);

                int p = repeat-1;
                // 如果 y[p] 不再缺失 beta，
                // 则旋转整个扇形
                if(at[y[p]][beta])p = (int)y.size()-1;
                rotate(p,beta);
            }
        }
        std::unordered_map<EdgeId,int> color;
        for(int i=1;i<=m;i++)color.emplace(ids[i-1],ed[i]);
        return color;
    }
}
namespace graphlib {
    inline std::unordered_map<EdgeId,int> Graph::edge_coloring_DCEC() const {
        return detail::edge_coloring(*this,true);
    }
    inline std::unordered_map<EdgeId,int> Graph::edge_coloring_Misra_Gries() const {
        return detail::edge_coloring(*this,false);
    }
}