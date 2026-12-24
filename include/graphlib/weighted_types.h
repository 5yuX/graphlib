#pragma once

#include <graphlib/adjacency_list_graph.h>
#include <graphlib/adjacency_matrix_graph.h>
#include <graphlib/directed_adjacency_list_graph.h>
#include <graphlib/directed_adjacency_matrix_graph.h>
#include <graphlib/weighted_graph.h>

namespace graphlib {

template<class W>
using WeightedAdjacencyListGraph = WeightedGraph<AdjacencyListGraph,W>;

template<class W>
using WeightedAdjacencyMatrixGraph = WeightedGraph<AdjacencyMatrixGraph,W>;

template<class W>
using WeightedDirectedAdjacencyListGraph = WeightedGraph<DirectedAdjacencyListGraph,W>;

template<class W>
using WeightedDirectedAdjacencyMatrixGraph = WeightedGraph<DirectedAdjacencyMatrixGraph,W>;

} // namespace graphlib
