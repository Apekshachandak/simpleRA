#include "global.h"

bool syntacticParseLOAD_GRAPH() {
    if (tokenizedQuery.size() != 4) return false;
    parsedQuery.queryType = LOAD_GRAPH;
    parsedQuery.loadGraphName = tokenizedQuery[2];
    parsedQuery.loadGraphType = (tokenizedQuery[3] == "D") ? DIRECTED : UNDIRECTED;
    return true;
}

bool semanticParseLOAD_GRAPH() {
    if (graphCatalogue.isGraph(parsedQuery.loadGraphName)) {
        cout << "SEMANTIC ERROR: Graph already exists" << endl;
        return false;
    }
    return true;
}

void executeLOAD_GRAPH() {
    Graph* graph = new Graph(parsedQuery.loadGraphName, parsedQuery.loadGraphType);
    if (graph->load()) {
        graphCatalogue.insertGraph(graph);
        // Ensure both nodeCount and edgeCount are in the output string
        cout << "Loaded Graph. Node Count: " << graph->nodeCount 
             << ", Edge Count: " << graph->edgeCount << endl;
    } else {
        delete graph;
    }
}