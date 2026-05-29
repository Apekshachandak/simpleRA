#include "global.h"

/**
 * @brief Syntactic parser for DEGREE command
 * Syntax: DEGREE <graph_name> <node_id>
 * Example: DEGREE A 3
 */
bool syntacticParseDEGREE() {
    logger.log("syntacticParseDEGREE");
    
    // Tokens: [0]DEGREE, [1]<graph_name>, [2]<node_id>
    if (tokenizedQuery.size() != 3) {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }
    
    parsedQuery.queryType = DEGREE;
    parsedQuery.degreeGraphName = tokenizedQuery[1];
    parsedQuery.nodeID = tokenizedQuery[2];
    return true;
}

/**
 * @brief Semantic parser for DEGREE command
 * Verifies that the graph exists in the catalogue
 */
bool semanticParseDEGREE() {
    logger.log("semanticParseDEGREE");
    
    if (!graphCatalogue.isGraph(parsedQuery.degreeGraphName)) {
        cout << "SEMANTIC ERROR: Graph doesn't exist" << endl;
        return false;
    }
    return true;
}

/**
 * @brief Executor for DEGREE command
 * Computes and outputs the degree of the specified node in the graph.
 * 
 * For undirected graph: degree = number of edges incident on the node
 * For directed graph: degree = in-degree + out-degree
 */
void executeDEGREE() {
    logger.log("executeDEGREE");

    Graph* graph = graphCatalogue.getGraph(parsedQuery.degreeGraphName);
    if (!graph) {
        cout << "SEMANTIC ERROR: Graph doesn't exist" << endl;
        return;
    }

    // Parse the node ID from string to int
    int targetNode;
    try {
        targetNode = stoi(parsedQuery.nodeID);
    } catch (...) {
        cout << "Node does not exist" << endl;
        return;
    }

    // Step 1: Check if the node exists in the Node blocks
    bool nodeExists = false;
    
    for (uint blockIdx = 0; blockIdx < graph->nodeBlockCount && !nodeExists; blockIdx++) {
        Cursor nodeCursor(graph->graphName + "_Nodes", blockIdx);
        
        uint rowsInBlock = graph->rowsPerNodeBlock[blockIdx];
        for (uint r = 0; r < rowsInBlock; r++) {
            vector<int> row = nodeCursor.getNext();
            
            if (!row.empty() && row[0] == targetNode) {
                nodeExists = true;
                break;
            }
        }
    }

    if (!nodeExists) {
        cout << "Node does not exist" << endl;
        return;
    }

    // Step 2: Count in-degree and out-degree by scanning Edge blocks
    int inDegree = 0;
    int outDegree = 0;

    for (uint blockIdx = 0; blockIdx < graph->edgeBlockCount; blockIdx++) {
        Cursor edgeCursor(graph->graphName + "_Edges", blockIdx);
        
        uint rowsInBlock = graph->rowsPerEdgeBlock[blockIdx];
        for (uint r = 0; r < rowsInBlock; r++) {
            vector<int> row = edgeCursor.getNext();
            
            // row should have at least 2 elements: [source, destination]
            if (row.size() >= 2) {
                int source = row[0];
                int destination = row[1];
                
                // Check if this edge is incident on the target node
                if (source == targetNode) {
                    outDegree++;
                }
                if (destination == targetNode) {
                    inDegree++;
                }
            }
        }
    }

    // Step 3: Output the degree
    // For undirected graphs, edges are stored once, so both in and out count
    // For directed graphs, we sum in-degree and out-degree
    cout << (inDegree + outDegree) << endl;
}
