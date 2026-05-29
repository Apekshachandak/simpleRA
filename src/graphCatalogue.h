#ifndef GRAPHCATALOGUE_H
#define GRAPHCATALOGUE_H

#include "graph.h"

class GraphCatalogue {
    unordered_map<string, Graph*> graphs;

public:
    GraphCatalogue() {}
    ~GraphCatalogue();
    void insertGraph(Graph* graph);
    Graph* getGraph(string graphName);
    bool isGraph(string graphName);
};

#endif