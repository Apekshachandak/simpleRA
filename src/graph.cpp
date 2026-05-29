#include "global.h"

/**
 * @brief Construct a new Graph object
 */
Graph::Graph(string graphName, GraphType type) {
    this->graphName = graphName;
    this->type = type;
}

/**
 * @brief Load graph: parse headers, blockify CSVs, register temp tables for cursor traversal
 */
bool Graph::load() {

    string suffix = (this->type == DIRECTED) ? "_D" : "_U";
    string nodeFileName = "../data/" + this->graphName + "_Nodes" + suffix + ".csv";
    string edgeFileName = "../data/" + this->graphName + "_Edges" + suffix + ".csv";

    /* ---------------- PARSE NODE HEADER ---------------- */
    ifstream nodeFile(nodeFileName);
    if (!nodeFile.is_open()) {
        cout << "SEMANTIC ERROR: Cannot open node file at " << nodeFileName << endl;
        return false;
    }

    string header, word;
    getline(nodeFile, header);
    stringstream ss(header);

    while (getline(ss, word, ',')) {
        word.erase(remove_if(word.begin(), word.end(), ::isspace), word.end());
        if (!word.empty())
            this->nodeColumns.push_back(word);
    }

    this->nodeColumnCount = this->nodeColumns.size();
    nodeFile.close();

    /* ---------------- PARSE EDGE HEADER ---------------- */
    ifstream edgeFile(edgeFileName);
    if (!edgeFile.is_open()) {
        cout << "SEMANTIC ERROR: Cannot open edge file at " << edgeFileName << endl;
        return false;
    }

    getline(edgeFile, header);
    stringstream ss2(header);

    while (getline(ss2, word, ',')) {
        word.erase(remove_if(word.begin(), word.end(), ::isspace), word.end());
        if (!word.empty())
            this->edgeColumns.push_back(word);
    }

    this->edgeColumnCount = this->edgeColumns.size();
    edgeFile.close();

    /* ---------------- BLOCKIFY CSV FILES ---------------- */
    bool status = this->blockify();
    if (!status) return false;

    /* ---------------- REGISTER TEMP TABLES FOR CURSOR ---------------- */

    // NODE TEMP TABLE
    Table *nodeTable = new Table(this->graphName + "_Nodes");

nodeTable->tableName = this->graphName + "_Nodes";
nodeTable->sourceFileName = this->graphName + "_Nodes";

nodeTable->columns = this->nodeColumns;
nodeTable->columnCount = this->nodeColumnCount;

nodeTable->blockCount = this->nodeBlockCount;
nodeTable->rowsPerBlockCount = this->rowsPerNodeBlock;
nodeTable->rowCount = this->nodeCount;

nodeTable->maxRowsPerBlock =
    (BLOCK_SIZE * 1024) / (sizeof(int) * nodeTable->columnCount);

tableCatalogue.insertTable(nodeTable);

    // EDGE TEMP TABLE
 Table *edgeTable = new Table(this->graphName + "_Edges");

edgeTable->tableName = this->graphName + "_Edges";
edgeTable->sourceFileName = this->graphName + "_Edges";

edgeTable->columns = this->edgeColumns;
edgeTable->columnCount = this->edgeColumnCount;

edgeTable->blockCount = this->edgeBlockCount;
edgeTable->rowsPerBlockCount = this->rowsPerEdgeBlock;
edgeTable->rowCount = this->edgeCount;

edgeTable->maxRowsPerBlock =
    (BLOCK_SIZE * 1024) / (sizeof(int) * edgeTable->columnCount);

tableCatalogue.insertTable(edgeTable);

    return true;
}


/**
 * @brief Converts CSV data into binary pages stored in /data/temp
 */
bool Graph::blockify() {

    string suffix = (this->type == DIRECTED) ? "_D" : "_U";

    uint maxRowsNode = (BLOCK_SIZE * 1024) / (sizeof(int) * this->nodeColumnCount);
    uint maxRowsEdge = (BLOCK_SIZE * 1024) / (sizeof(int) * this->edgeColumnCount);

    /* ---------------- NODE BLOCKIFY ---------------- */

    ifstream nFile("../data/" + this->graphName + "_Nodes" + suffix + ".csv");
    string line, word;
    getline(nFile, line); // skip header

    vector<vector<int>> rows;

    while (getline(nFile, line)) {

        if (!line.empty() && line.back() == '\r') line.pop_back();

        stringstream ss(line);
        vector<int> row;

        while (getline(ss, word, ',')) {
            try { row.push_back(stoi(word)); }
            catch (...) { continue; }
        }

        if (row.empty()) continue;

        rows.push_back(row);
        this->nodeCount++;

        if (rows.size() == maxRowsNode) {
            bufferManager.writePage(this->graphName + "_Nodes", this->nodeBlockCount, rows, rows.size());
            this->rowsPerNodeBlock.push_back(rows.size());
            this->nodeBlockCount++;
            rows.clear();
        }
    }

    if (!rows.empty()) {
        bufferManager.writePage(this->graphName + "_Nodes", this->nodeBlockCount, rows, rows.size());
        this->rowsPerNodeBlock.push_back(rows.size());
        this->nodeBlockCount++;
    }

    nFile.close();

    /* ---------------- EDGE BLOCKIFY ---------------- */

    rows.clear();
    ifstream eFile("../data/" + this->graphName + "_Edges" + suffix + ".csv");
    getline(eFile, line); // skip header

    while (getline(eFile, line)) {

        if (!line.empty() && line.back() == '\r') line.pop_back();

        stringstream ss(line);
        vector<int> row;

        while (getline(ss, word, ',')) {
            try { row.push_back(stoi(word)); }
            catch (...) { continue; }
        }

        if (row.empty()) continue;

        rows.push_back(row);
        this->edgeCount++;

        if (rows.size() == maxRowsEdge) {
            bufferManager.writePage(this->graphName + "_Edges", this->edgeBlockCount, rows, rows.size());
            this->rowsPerEdgeBlock.push_back(rows.size());
            this->edgeBlockCount++;
            rows.clear();
        }
    }

    if (!rows.empty()) {
        bufferManager.writePage(this->graphName + "_Edges", this->edgeBlockCount, rows, rows.size());
        this->rowsPerEdgeBlock.push_back(rows.size());
        this->edgeBlockCount++;
    }

    eFile.close();

    return true;
}


/**
 * @brief Deletes temp graph pages
 */
void Graph::unload() {

    for (uint i = 0; i < this->nodeBlockCount; i++)
        bufferManager.deleteFile(this->graphName + "_Nodes", i);

    for (uint i = 0; i < this->edgeBlockCount; i++)
        bufferManager.deleteFile(this->graphName + "_Edges", i);
}