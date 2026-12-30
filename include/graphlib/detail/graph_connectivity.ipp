#pragma once
#include <graphlib/graph.h>
#include <algorithm>
#include <queue>

namespace graphlib {
namespace detail {
    // 单位容量增广
    struct CutNetwork {
        struct Arc {
            std::size_t to,rev;
            bool available;
        };
        std::vector<std::vector<Arc>> adj;
        explicit CutNetwork(std::size_t n):adj(n) {}
        void add_arc(std::size_t u,std::size_t v) {
            auto i=adj[u].size(),j=adj[v].size();
            adj[u].push_back({v,j,true});
            adj[v].push_back({u,i,false});
        }
        std::size_t cut(std::size_t s,std::size_t t,std::size_t limit) const {
            auto a=adj;
            const auto n=a.size();
            std::vector<std::size_t> pre(n),id(n);
            for(std::size_t flow=0;flow<limit;flow++){
                std::fill(pre.begin(),pre.end(),n);
                std::queue<std::size_t> q;
                pre[s]=s;
                q.push(s);
                while(!q.empty() && pre[t]==n){
                    auto u=q.front();q.pop();
                    for(std::size_t i=0;i<a[u].size();i++){
                        auto& e=a[u][i];
                        if(!e.available || pre[e.to]!=n)continue;
                        pre[e.to]=u;
                        id[e.to]=i;
                        q.push(e.to);
                    }
                }
                if(pre[t]==n)return flow;
                for(auto v=t;v!=s;v=pre[v]){
                    auto& e=a[pre[v]][id[v]];
                    e.available=false;
                    a[v][e.rev].available=true;
                }
            }
            return limit;
        }
    };
}
    inline std::size_t Graph::vertex_connectivity() const {
        auto vr=vertices();
        auto n=vr.size();
        if(n<2 || !is_connected())return 0;
        std::unordered_map<VertexId,std::size_t> index;
        for(std::size_t i=0;i<n;i++)index.emplace(vr[i],i);
        // 拆点限流。仅考察不相邻点对，每条路径至少经过一个内部顶点。
        detail::CutNetwork net(2*n);
        for(std::size_t i=0;i<n;i++){
            net.add_arc(i,i+n);
            for(auto v:neighbors(vr[i]))if(v!=vr[i])net.add_arc(i+n,index.at(v));
        }
        std::size_t ans=n-1;
        for(std::size_t i=0;i<n && ans>1;i++){
            for(std::size_t j=i+1;j<n && ans>1;j++){
                if(!has_edge(vr[i],vr[j]))ans=net.cut(i+n,j,ans);
            }
        }
        return ans;
    }
    inline std::size_t Graph::edge_connectivity() const {
        auto vr=vertices();
        auto n=vr.size();
        if(n<2 || !is_connected())return 0;
        std::unordered_map<VertexId,std::size_t> index;
        for(std::size_t i=0;i<n;i++)index.emplace(vr[i],i);
        detail::CutNetwork net(n);
        for(auto id:edge_ids()){
            auto [u,v]=edge(id);
            if(u==v)continue;
            net.add_arc(index.at(u),index.at(v));
            net.add_arc(index.at(v),index.at(u));
        }
        auto ans=edge_count();
        for(std::size_t i=1;i<n && ans>1;i++)ans=net.cut(0,i,ans);
        return ans;
    }
}
