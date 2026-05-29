#include "global.h"
#include <queue>
#include <functional>

struct PathFilter {
    unordered_map<string, int> nodeValues;
    unordered_map<string, int> edgeValues;
};

static bool parsePathTargetToken(const string &token, string &attribute, char &scope) {
    size_t openPos = token.find('(');
    size_t closePos = token.find(')');
    if (openPos == string::npos || closePos == string::npos || closePos <= openPos + 1)
        return false;
    if (closePos != token.size() - 1)
        return false;
    attribute = token.substr(0, openPos);
    string scopeStr = token.substr(openPos + 1, closePos - openPos - 1);
    if (scopeStr.size() != 1)
        return false;
    scope = scopeStr[0];
    return scope == 'N' || scope == 'E';
}

bool syntacticParsePATH() {
    logger.log("syntacticParsePATH");

    parsedQuery.queryType = PATH;
    parsedQuery.pathConditions.clear();

    int pathIdx = -1;
    if (tokenizedQuery.size() >= 6 && tokenizedQuery[1] == "<-" && tokenizedQuery[2] == "PATH")
        pathIdx = 2;
    else if (tokenizedQuery.size() >= 7 && tokenizedQuery[1] == "GRAPH" && tokenizedQuery[2] == "<-" && tokenizedQuery[3] == "PATH")
        pathIdx = 3;

    if (pathIdx == -1)
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }

    parsedQuery.pathResultGraphName = tokenizedQuery[0];
    parsedQuery.pathGraphName = tokenizedQuery[pathIdx + 1];
    parsedQuery.srcNodeID = tokenizedQuery[pathIdx + 2];
    parsedQuery.destNodeID = tokenizedQuery[pathIdx + 3];

    int i = pathIdx + 4;
    if (i >= (int)tokenizedQuery.size())
        return true;

    if (tokenizedQuery[i] != "WHERE")
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }
    i++;

    while (i < (int)tokenizedQuery.size())
    {
        string attribute;
        char scope = 'N';
        if (!parsePathTargetToken(tokenizedQuery[i], attribute, scope))
        {
            cout << "SYNTAX ERROR" << endl;
            return false;
        }

        PathCondition condition;
        condition.attribute = attribute;
        condition.scope = scope;
        condition.isAny = (attribute == "ANY");

        i++;
        if (i < (int)tokenizedQuery.size() && tokenizedQuery[i] == "==")
        {
            if (i + 1 >= (int)tokenizedQuery.size())
            {
                cout << "SYNTAX ERROR" << endl;
                return false;
            }
            if (tokenizedQuery[i + 1] != "0" && tokenizedQuery[i + 1] != "1")
            {
                cout << "SYNTAX ERROR" << endl;
                return false;
            }
            condition.hasValue = true;
            condition.value = stoi(tokenizedQuery[i + 1]);
            i += 2;
        }

        parsedQuery.pathConditions.push_back(condition);

        if (i < (int)tokenizedQuery.size())
        {
            if (tokenizedQuery[i] != "AND")
            {
                cout << "SYNTAX ERROR" << endl;
                return false;
            }
            i++;
        }
    }

    return true;
}

bool semanticParsePATH() {
    logger.log("semanticParsePATH");

    if (!graphCatalogue.isGraph(parsedQuery.pathGraphName)) {
        cout << "SEMANTIC ERROR: Graph doesn't exist" << endl;
        return false;
    }

    if (graphCatalogue.isGraph(parsedQuery.pathResultGraphName)) {
        cout << "SEMANTIC ERROR: Graph already exists" << endl;
        return false;
    }

    Graph* graph = graphCatalogue.getGraph(parsedQuery.pathGraphName);
    if (!graph) return false;

    vector<string> nodeAttrNames;
    for (uint i = 1; i < graph->nodeColumns.size(); i++)
        nodeAttrNames.push_back(graph->nodeColumns[i]);

    int weightIndex = -1;
    for (uint i = 0; i < graph->edgeColumns.size(); i++)
    {
        if (graph->edgeColumns[i] == "Weight")
        {
            weightIndex = (int)i;
            break;
        }
    }
    if (weightIndex == -1)
        weightIndex = 2;

    vector<string> edgeAttrNames;
    for (uint i = 0; i < graph->edgeColumns.size(); i++)
    {
        if ((int)i == 0 || (int)i == 1 || (int)i == weightIndex)
            continue;
        edgeAttrNames.push_back(graph->edgeColumns[i]);
    }

    unordered_map<string, bool> nodeAttrSet;
    for (const auto &name : nodeAttrNames)
        nodeAttrSet[name] = true;
    unordered_map<string, bool> edgeAttrSet;
    for (const auto &name : edgeAttrNames)
        edgeAttrSet[name] = true;

    for (const auto &condition : parsedQuery.pathConditions)
    {
        if (condition.isAny)
            continue;
        if (condition.scope == 'N')
        {
            if (nodeAttrSet.find(condition.attribute) == nodeAttrSet.end())
            {
                cout << "SEMANTIC ERROR: Attribute doesn't exist" << endl;
                return false;
            }
        }
        else
        {
            if (edgeAttrSet.find(condition.attribute) == edgeAttrSet.end())
            {
                cout << "SEMANTIC ERROR: Attribute doesn't exist" << endl;
                return false;
            }
        }
    }

    return true;
}

static bool mergeFilter(PathFilter &base, const string &attr, int value, bool isNode) {
    if (isNode) {
        auto it = base.nodeValues.find(attr);
        if (it != base.nodeValues.end() && it->second != value)
            return false;
        base.nodeValues[attr] = value;
    } else {
        auto it = base.edgeValues.find(attr);
        if (it != base.edgeValues.end() && it->second != value)
            return false;
        base.edgeValues[attr] = value;
    }
    return true;
}

static vector<PathFilter> expandFilters(const vector<PathFilter> &filters,
                                        const PathCondition &condition,
                                        const vector<string> &nodeAttrNames,
                                        const vector<string> &edgeAttrNames) {
    vector<PathFilter> next;

    const vector<string> &attrNames = (condition.scope == 'N') ? nodeAttrNames : edgeAttrNames;
    if (attrNames.empty())
        return next;

    vector<pair<string, int>> options;
    if (condition.isAny) {
        for (const auto &attr : attrNames) {
            if (condition.hasValue) {
                options.push_back({attr, condition.value});
            } else {
                options.push_back({attr, 0});
                options.push_back({attr, 1});
            }
        }
    } else {
        if (condition.hasValue) {
            options.push_back({condition.attribute, condition.value});
        } else {
            options.push_back({condition.attribute, 0});
            options.push_back({condition.attribute, 1});
        }
    }

    for (const auto &base : filters) {
        for (const auto &option : options) {
            PathFilter candidate = base;
            if (mergeFilter(candidate, option.first, option.second, condition.scope == 'N'))
                next.push_back(candidate);
        }
    }

    return next;
}

struct EdgeInfo {
    int to = -1;
    int weight = 0;
    vector<int> row;
};

struct DijkstraResult {
    bool found = false;
    long long distance = 0;
    vector<int> prev;
    vector<vector<int>> prevEdgeRow;
};

static DijkstraResult runDijkstra(
    int startIdx,
    int destIdx,
    const vector<vector<EdgeInfo>> &adj,
    const vector<int> &indexToNodeId,
    const unordered_map<int, vector<int>> &nodeRows,
    const unordered_map<string, int> &nodeColumnIndex,
    const unordered_map<string, int> &edgeColumnIndex,
    const PathFilter &filter
) {
    const long long INF = 1e18;
    int n = (int)adj.size();
    vector<long long> dist(n, INF);
    vector<int> prev(n, -1);
    vector<vector<int>> prevEdgeRow(n);

    auto isNodeAllowed = [&](int nodeId) {
        auto rowIt = nodeRows.find(nodeId);
        if (rowIt == nodeRows.end())
            return false;
        const auto &row = rowIt->second;
        for (const auto &kv : filter.nodeValues) {
            auto idxIt = nodeColumnIndex.find(kv.first);
            if (idxIt == nodeColumnIndex.end())
                return false;
            int idx = idxIt->second;
            if (idx < 0 || idx >= (int)row.size())
                return false;
            if (row[idx] != kv.second)
                return false;
        }
        return true;
    };

    auto isEdgeAllowed = [&](const vector<int> &row) {
        for (const auto &kv : filter.edgeValues) {
            auto idxIt = edgeColumnIndex.find(kv.first);
            if (idxIt == edgeColumnIndex.end())
                return false;
            int idx = idxIt->second;
            if (idx < 0 || idx >= (int)row.size())
                return false;
            if (row[idx] != kv.second)
                return false;
        }
        return true;
    };

    if (!isNodeAllowed(indexToNodeId[startIdx]) || !isNodeAllowed(indexToNodeId[destIdx]))
        return {};

    using State = pair<long long, int>;
    priority_queue<State, vector<State>, greater<State>> pq;
    dist[startIdx] = 0;
    pq.push({0, startIdx});

    while (!pq.empty()) {
        auto [d, u] = pq.top();
        pq.pop();
        if (d != dist[u])
            continue;
        if (u == destIdx)
            break;
        for (const auto &edge : adj[u]) {
            if (!isEdgeAllowed(edge.row))
                continue;
            if (!isNodeAllowed(indexToNodeId[edge.to]))
                continue;
            long long nd = d + edge.weight;
            if (nd < dist[edge.to]) {
                dist[edge.to] = nd;
                prev[edge.to] = u;
                prevEdgeRow[edge.to] = edge.row;
                pq.push({nd, edge.to});
            }
        }
    }

    if (dist[destIdx] == INF)
        return {};

    DijkstraResult result;
    result.found = true;
    result.distance = dist[destIdx];
    result.prev = prev;
    result.prevEdgeRow = prevEdgeRow;
    return result;
}

void executePATH() {
    logger.log("executePATH");

    Graph* graph = graphCatalogue.getGraph(parsedQuery.pathGraphName);
    if (!graph) {
        cout << "SEMANTIC ERROR: Graph doesn't exist" << endl;
        return;
    }

    int srcNodeId;
    int destNodeId;
    try {
        srcNodeId = stoi(parsedQuery.srcNodeID);
        destNodeId = stoi(parsedQuery.destNodeID);
    } catch (...) {
        cout << "Node does not exist" << endl;
        return;
    }

    unordered_map<int, vector<int>> nodeRows;
    vector<int> indexToNodeId;
    unordered_map<int, int> nodeIdToIndex;

    for (uint blockIdx = 0; blockIdx < graph->nodeBlockCount; blockIdx++) {
        Cursor cursor(graph->graphName + "_Nodes", blockIdx);
        uint rowsInBlock = graph->rowsPerNodeBlock[blockIdx];
        for (uint r = 0; r < rowsInBlock; r++) {
            vector<int> row = cursor.getNext();
            if (row.size() < graph->nodeColumnCount)
                continue;
            int nodeId = row[0];
            if (nodeRows.find(nodeId) == nodeRows.end()) {
                nodeIdToIndex[nodeId] = (int)indexToNodeId.size();
                indexToNodeId.push_back(nodeId);
            }
            nodeRows[nodeId] = row;
        }
    }

    if (nodeRows.find(srcNodeId) == nodeRows.end() || nodeRows.find(destNodeId) == nodeRows.end()) {
        cout << "Node does not exist" << endl;
        return;
    }

    unordered_map<string, int> nodeColumnIndex;
    for (uint i = 0; i < graph->nodeColumns.size(); i++)
        nodeColumnIndex[graph->nodeColumns[i]] = (int)i;

    unordered_map<string, int> edgeColumnIndex;
    for (uint i = 0; i < graph->edgeColumns.size(); i++)
        edgeColumnIndex[graph->edgeColumns[i]] = (int)i;

    int weightIndex = -1;
    auto weightIt = edgeColumnIndex.find("Weight");
    if (weightIt != edgeColumnIndex.end())
        weightIndex = weightIt->second;
    if (weightIndex == -1)
        weightIndex = 2;

    vector<string> nodeAttrNames;
    for (uint i = 1; i < graph->nodeColumns.size(); i++)
        nodeAttrNames.push_back(graph->nodeColumns[i]);

    vector<string> edgeAttrNames;
    for (uint i = 0; i < graph->edgeColumns.size(); i++) {
        if ((int)i == 0 || (int)i == 1 || (int)i == weightIndex)
            continue;
        edgeAttrNames.push_back(graph->edgeColumns[i]);
    }

    vector<PathFilter> filters(1);
    for (const auto &condition : parsedQuery.pathConditions) {
        filters = expandFilters(filters, condition, nodeAttrNames, edgeAttrNames);
        if (filters.empty())
            break;
    }

    if (filters.empty()) {
        cout << "FALSE" << endl;
        return;
    }

    vector<vector<EdgeInfo>> adj(indexToNodeId.size());
    for (uint blockIdx = 0; blockIdx < graph->edgeBlockCount; blockIdx++) {
        Cursor cursor(graph->graphName + "_Edges", blockIdx);
        uint rowsInBlock = graph->rowsPerEdgeBlock[blockIdx];
        for (uint r = 0; r < rowsInBlock; r++) {
            vector<int> row = cursor.getNext();
            if (row.size() < graph->edgeColumnCount)
                continue;
            int src = row[0];
            int dest = row[1];
            if (nodeIdToIndex.find(src) == nodeIdToIndex.end() || nodeIdToIndex.find(dest) == nodeIdToIndex.end())
                continue;
            int weight = row[weightIndex];

            EdgeInfo edge;
            edge.to = nodeIdToIndex[dest];
            edge.weight = weight;
            edge.row = row;
            adj[nodeIdToIndex[src]].push_back(edge);

            if (graph->type == UNDIRECTED) {
                EdgeInfo reverseEdge = edge;
                reverseEdge.to = nodeIdToIndex[src];
                reverseEdge.row = row;
                if (reverseEdge.row.size() >= 2) {
                    reverseEdge.row[0] = dest;
                    reverseEdge.row[1] = src;
                }
                adj[nodeIdToIndex[dest]].push_back(reverseEdge);
            }
        }
    }

    int startIdx = nodeIdToIndex[srcNodeId];
    int destIdx = nodeIdToIndex[destNodeId];

    long long bestDistance = -1;
    vector<int> bestPrev;
    vector<vector<int>> bestPrevEdgeRow;

    for (const auto &filter : filters) {
        DijkstraResult result = runDijkstra(startIdx, destIdx, adj, indexToNodeId, nodeRows,
                                            nodeColumnIndex, edgeColumnIndex, filter);
        if (result.found) {
            if (bestDistance == -1 || result.distance < bestDistance) {
                bestDistance = result.distance;
                bestPrev = result.prev;
                bestPrevEdgeRow = result.prevEdgeRow;
            }
        }
    }

    if (bestDistance == -1) {
        cout << "FALSE" << endl;
        return;
    }

    vector<int> pathNodeIds;
    vector<vector<int>> pathEdges;
    int curr = destIdx;
    while (curr != -1 && curr != startIdx) {
        pathNodeIds.push_back(indexToNodeId[curr]);
        pathEdges.push_back(bestPrevEdgeRow[curr]);
        curr = bestPrev[curr];
    }
    if (curr == -1) {
        cout << "FALSE" << endl;
        return;
    }
    pathNodeIds.push_back(indexToNodeId[startIdx]);

    reverse(pathNodeIds.begin(), pathNodeIds.end());
    reverse(pathEdges.begin(), pathEdges.end());

    vector<int> uniqueNodeIds;
    unordered_map<int, bool> seen;
    for (int nodeId : pathNodeIds) {
        if (!seen[nodeId]) {
            uniqueNodeIds.push_back(nodeId);
            seen[nodeId] = true;
        }
    }

    string suffix = (graph->type == DIRECTED) ? "D" : "U";
    string nodeFile = "../data/" + parsedQuery.pathResultGraphName + "_Nodes_" + suffix + ".csv";
    string edgeFile = "../data/" + parsedQuery.pathResultGraphName + "_Edges_" + suffix + ".csv";

    ofstream nodeOut(nodeFile, ios::trunc);
    for (uint i = 0; i < graph->nodeColumns.size(); i++) {
        if (i) nodeOut << ",";
        nodeOut << graph->nodeColumns[i];
    }
    nodeOut << "\n";
    for (int nodeId : uniqueNodeIds) {
        const auto &row = nodeRows[nodeId];
        for (uint i = 0; i < row.size(); i++) {
            if (i) nodeOut << ",";
            nodeOut << row[i];
        }
        nodeOut << "\n";
    }
    nodeOut.close();

    ofstream edgeOut(edgeFile, ios::trunc);
    for (uint i = 0; i < graph->edgeColumns.size(); i++) {
        if (i) edgeOut << ",";
        edgeOut << graph->edgeColumns[i];
    }
    edgeOut << "\n";
    for (const auto &row : pathEdges) {
        for (uint i = 0; i < row.size(); i++) {
            if (i) edgeOut << ",";
            edgeOut << row[i];
        }
        edgeOut << "\n";
    }
    edgeOut.close();

    Graph* resultGraph = new Graph(parsedQuery.pathResultGraphName, graph->type);
    if (resultGraph->load())
        graphCatalogue.insertGraph(resultGraph);
    else
        delete resultGraph;

    cout << "TRUE " << bestDistance << endl;
}