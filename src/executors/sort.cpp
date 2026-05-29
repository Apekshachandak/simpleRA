#include "global.h"

static int sortTempCounter = 0;

static string makeSortTempName(const string &prefix)
{
    return "__TMP_SORT_" + prefix + "_" + to_string(sortTempCounter++);
}

static int compareRowsByKeys(const vector<int> &leftRow, const vector<int> &rightRow, const vector<int> &columnIndices, const vector<SortingStrategy> &strategies)
{
    for (size_t i = 0; i < columnIndices.size(); i++)
    {
        int leftValue = leftRow[columnIndices[i]];
        int rightValue = rightRow[columnIndices[i]];
        if (leftValue == rightValue)
            continue;

        bool ascending = (strategies[i] == ASC);
        if (ascending)
            return (leftValue < rightValue) ? -1 : 1;
        return (leftValue > rightValue) ? -1 : 1;
    }
    return 0;
}

static bool parseSortInternal(int keywordIndex, bool inPlace)
{
    if (keywordIndex + 3 >= (int)tokenizedQuery.size() || tokenizedQuery[keywordIndex + 2] != "BY")
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }

    parsedQuery.queryType = SORT;
    parsedQuery.sortInPlace = inPlace;
    parsedQuery.sortRelationName = tokenizedQuery[keywordIndex + 1];
    if (!inPlace)
        parsedQuery.sortResultRelationName = tokenizedQuery[0];

    int inPos = -1;
    for (int i = keywordIndex + 3; i < (int)tokenizedQuery.size(); i++)
    {
        if (tokenizedQuery[i] == "IN")
        {
            inPos = i;
            break;
        }
    }

    if (inPos == -1 || inPos == keywordIndex + 3)
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }

    parsedQuery.sortColumnNames.clear();
    for (int i = keywordIndex + 3; i < inPos; i++)
        parsedQuery.sortColumnNames.emplace_back(tokenizedQuery[i]);

    int topOrBottomStart = tokenizedQuery.size();
    for (int i = inPos + 1; i < (int)tokenizedQuery.size(); i++)
    {
        if (tokenizedQuery[i] == "TOP" || tokenizedQuery[i] == "BOTTOM")
        {
            topOrBottomStart = i;
            break;
        }
    }

    parsedQuery.sortStrategies.clear();
    for (int i = inPos + 1; i < topOrBottomStart; i++)
    {
        if (tokenizedQuery[i] == "ASC")
            parsedQuery.sortStrategies.emplace_back(ASC);
        else if (tokenizedQuery[i] == "DESC")
            parsedQuery.sortStrategies.emplace_back(DESC);
        else
        {
            cout << "SYNTAX ERROR" << endl;
            return false;
        }
    }

    if (parsedQuery.sortColumnNames.empty() || parsedQuery.sortStrategies.size() != parsedQuery.sortColumnNames.size())
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }

    parsedQuery.sortHasTop = false;
    parsedQuery.sortHasBottom = false;
    parsedQuery.sortTopCount = 0;
    parsedQuery.sortBottomCount = 0;

    for (int i = topOrBottomStart; i < (int)tokenizedQuery.size();)
    {
        if (i + 1 >= (int)tokenizedQuery.size())
        {
            cout << "SYNTAX ERROR" << endl;
            return false;
        }

        regex numeric("[0-9]+");
        if (!regex_match(tokenizedQuery[i + 1], numeric))
        {
            cout << "SYNTAX ERROR" << endl;
            return false;
        }

        int value = stoi(tokenizedQuery[i + 1]);
        if (tokenizedQuery[i] == "TOP")
        {
            if (parsedQuery.sortHasTop)
            {
                cout << "SYNTAX ERROR" << endl;
                return false;
            }
            parsedQuery.sortHasTop = true;
            parsedQuery.sortTopCount = value;
        }
        else if (tokenizedQuery[i] == "BOTTOM")
        {
            if (parsedQuery.sortHasBottom)
            {
                cout << "SYNTAX ERROR" << endl;
                return false;
            }
            parsedQuery.sortHasBottom = true;
            parsedQuery.sortBottomCount = value;
        }
        else
        {
            cout << "SYNTAX ERROR" << endl;
            return false;
        }
        i += 2;
    }

    return true;
}

bool syntacticParseSORT()
{
    logger.log("syntacticParseSORT");

    if (tokenizedQuery[0] == "SORT")
        return parseSortInternal(0, true);

    if (tokenizedQuery.size() >= 4 && tokenizedQuery[1] == "<-" && tokenizedQuery[2] == "SORT")
        return parseSortInternal(2, false);

    cout << "SYNTAX ERROR" << endl;
    return false;
}

bool semanticParseSORT()
{
    logger.log("semanticParseSORT");

    if (!tableCatalogue.isTable(parsedQuery.sortRelationName))
    {
        cout << "SEMANTIC ERROR: Relation doesn't exist" << endl;
        return false;
    }

    if (!parsedQuery.sortInPlace && tableCatalogue.isTable(parsedQuery.sortResultRelationName))
    {
        cout << "SEMANTIC ERROR: Resultant relation already exists" << endl;
        return false;
    }

    Table *table = tableCatalogue.getTable(parsedQuery.sortRelationName);
    for (const string &column : parsedQuery.sortColumnNames)
    {
        if (!table->isColumn(column))
        {
            cout << "SEMANTIC ERROR: Column doesn't exist in relation" << endl;
            return false;
        }
    }

    if (parsedQuery.sortHasTop && parsedQuery.sortTopCount > table->rowCount)
    {
        cout << "SEMANTIC ERROR" << endl;
        return false;
    }

    if (parsedQuery.sortHasBottom && parsedQuery.sortBottomCount > table->rowCount)
    {
        cout << "SEMANTIC ERROR" << endl;
        return false;
    }

    if (parsedQuery.sortHasTop && parsedQuery.sortHasBottom && (parsedQuery.sortTopCount + parsedQuery.sortBottomCount > table->rowCount))
    {
        cout << "SEMANTIC ERROR" << endl;
        return false;
    }

    return true;
}

static void cleanupTempTables(const vector<string> &tableNames)
{
    for (const string &name : tableNames)
    {
        if (tableCatalogue.isTable(name))
            tableCatalogue.deleteTable(name);
    }
}

static vector<int> getSortColumnIndices(Table *table)
{
    vector<int> indices;
    indices.reserve(parsedQuery.sortColumnNames.size());
    for (const string &column : parsedQuery.sortColumnNames)
        indices.emplace_back(table->getColumnIndex(column));
    return indices;
}

static vector<string> createInitialRuns(Table *table, const vector<int> &columnIndices)
{
    vector<string> runNames;
    int pagesPerRun = max(1, (int)BLOCK_COUNT - 1);

    for (int pageStart = 0; pageStart < (int)table->blockCount; pageStart += pagesPerRun)
    {
        vector<vector<int>> runRows;
        int pageEnd = min((int)table->blockCount, pageStart + pagesPerRun);
        for (int pageIndex = pageStart; pageIndex < pageEnd; pageIndex++)
        {
            Page page = bufferManager.getPage(table->tableName, pageIndex);
            int rowCount = table->rowsPerBlockCount[pageIndex];
            for (int rowIdx = 0; rowIdx < rowCount; rowIdx++)
                runRows.emplace_back(page.getRow(rowIdx));
        }

        stable_sort(runRows.begin(), runRows.end(), [&](const vector<int> &leftRow, const vector<int> &rightRow)
                    { return compareRowsByKeys(leftRow, rightRow, columnIndices, parsedQuery.sortStrategies) < 0; });

        string runName = makeSortTempName("RUN0");
        Table *runTable = new Table(runName, table->columns);
        for (const vector<int> &row : runRows)
            runTable->writeRow<int>(row);
        runTable->blockify();
        tableCatalogue.insertTable(runTable);
        runNames.emplace_back(runName);
    }

    return runNames;
}

struct MergeNode
{
    vector<int> row;
    int runPosition;
};

static string mergeRunChunk(const vector<string> &chunkRunNames, const vector<int> &columnIndices)
{
    vector<Cursor> cursors;
    cursors.reserve(chunkRunNames.size());
    for (const string &name : chunkRunNames)
        cursors.emplace_back(tableCatalogue.getTable(name)->getCursor());

    auto cmp = [&](const MergeNode &leftNode, const MergeNode &rightNode)
    {
        int cmpResult = compareRowsByKeys(leftNode.row, rightNode.row, columnIndices, parsedQuery.sortStrategies);
        if (cmpResult != 0)
            return cmpResult > 0;
        return leftNode.runPosition > rightNode.runPosition;
    };

    priority_queue<MergeNode, vector<MergeNode>, decltype(cmp)> minHeap(cmp);

    for (int i = 0; i < (int)cursors.size(); i++)
    {
        vector<int> row = cursors[i].getNext();
        if (!row.empty())
            minHeap.push({row, i});
    }

    string mergedRunName = makeSortTempName("RUNM");
    Table *mergedRun = new Table(mergedRunName, tableCatalogue.getTable(chunkRunNames[0])->columns);

    while (!minHeap.empty())
    {
        MergeNode topNode = minHeap.top();
        minHeap.pop();

        mergedRun->writeRow<int>(topNode.row);

        vector<int> nextRow = cursors[topNode.runPosition].getNext();
        if (!nextRow.empty())
            minHeap.push({nextRow, topNode.runPosition});
    }

    mergedRun->blockify();
    tableCatalogue.insertTable(mergedRun);
    return mergedRunName;
}

static string externalSortTable(Table *table)
{
    vector<int> columnIndices = getSortColumnIndices(table);
    vector<string> runNames = createInitialRuns(table, columnIndices);

    int fanIn = max(1, (int)BLOCK_COUNT - 1);
    while (runNames.size() > 1)
    {
        vector<string> nextPhaseRuns;
        for (int i = 0; i < (int)runNames.size(); i += fanIn)
        {
            int end = min((int)runNames.size(), i + fanIn);
            vector<string> chunk(runNames.begin() + i, runNames.begin() + end);
            string merged = mergeRunChunk(chunk, columnIndices);
            nextPhaseRuns.emplace_back(merged);
            cleanupTempTables(chunk);
        }
        runNames = nextPhaseRuns;
    }

    return runNames[0];
}

static Table *buildSegmentTable(Table *source, long long startRow, long long rowCount)
{
    string segmentName = makeSortTempName("SEG");
    Table *segment = new Table(segmentName, source->columns);
    Cursor cursor = source->getCursor();

    vector<int> row;
    for (long long rowIndex = 0; rowIndex < source->rowCount; rowIndex++)
    {
        row = cursor.getNext();
        if (rowIndex >= startRow && rowIndex < startRow + rowCount)
            segment->writeRow<int>(row);
    }

    if (!segment->blockify())
    {
        segment->unload();
        delete segment;
        return nullptr;
    }
    tableCatalogue.insertTable(segment);
    return segment;
}

static Table *materializeSortedOutput(Table *source, Table *sortedTop, Table *sortedBottom, bool fullSort)
{
    string outputName = makeSortTempName("OUT");
    Table *output = new Table(outputName, source->columns);

    if (fullSort)
    {
        Cursor sortedCursor = sortedTop->getCursor();
        vector<int> row = sortedCursor.getNext();
        while (!row.empty())
        {
            output->writeRow<int>(row);
            row = sortedCursor.getNext();
        }
    }
    else
    {
        Cursor sourceCursor = source->getCursor();
        Cursor topCursor = sortedTop ? sortedTop->getCursor() : source->getCursor();
        Cursor bottomCursor = sortedBottom ? sortedBottom->getCursor() : source->getCursor();

        long long topCount = parsedQuery.sortHasTop ? parsedQuery.sortTopCount : 0;
        long long bottomCount = parsedQuery.sortHasBottom ? parsedQuery.sortBottomCount : 0;
        long long middleStart = topCount;
        long long middleEnd = source->rowCount - bottomCount;

        for (long long rowIndex = 0; rowIndex < source->rowCount; rowIndex++)
        {
            vector<int> row;
            if (rowIndex < topCount)
            {
                row = topCursor.getNext();
                sourceCursor.getNext();
            }
            else if (rowIndex >= middleStart && rowIndex < middleEnd)
                row = sourceCursor.getNext();
            else
                row = bottomCursor.getNext();

            output->writeRow<int>(row);
        }
    }

    output->blockify();
    return output;
}

static void replaceTableInCatalogue(const string &originalName, Table *replacement)
{
    Table *oldTable = tableCatalogue.getTable(originalName);
    string oldSource = oldTable->sourceFileName;

    tableCatalogue.deleteTable(originalName);

    for (int pageIndex = 0; pageIndex < (int)replacement->blockCount; pageIndex++)
    {
        string oldFile = "../data/temp/" + replacement->tableName + "_Page" + to_string(pageIndex);
        string newFile = "../data/temp/" + originalName + "_Page" + to_string(pageIndex);
        rename(oldFile.c_str(), newFile.c_str());
    }

    bufferManager.deleteFile(replacement->sourceFileName);
    replacement->tableName = originalName;
    replacement->sourceFileName = oldSource;
    tableCatalogue.insertTable(replacement);
    bufferManager.resetPool();
}

void executeSORT()
{
    logger.log("executeSORT");

    Table *source = tableCatalogue.getTable(parsedQuery.sortRelationName);

    bool fullSort = !parsedQuery.sortHasTop && !parsedQuery.sortHasBottom;
    Table *sortedTop = nullptr;
    Table *sortedBottom = nullptr;
    vector<string> cleanupNames;

    if (fullSort)
    {
        Table *segment = buildSegmentTable(source, 0, source->rowCount);
        string finalRun = externalSortTable(segment);
        sortedTop = tableCatalogue.getTable(finalRun);
        cleanupNames.emplace_back(segment->tableName);
        if (segment->tableName != finalRun)
            cleanupNames.emplace_back(finalRun);
    }
    else
    {
        if (parsedQuery.sortHasTop && parsedQuery.sortTopCount > 0)
        {
            Table *topSegment = buildSegmentTable(source, 0, parsedQuery.sortTopCount);
            string finalTopRun = externalSortTable(topSegment);
            sortedTop = tableCatalogue.getTable(finalTopRun);
            cleanupNames.emplace_back(topSegment->tableName);
            if (topSegment->tableName != finalTopRun)
                cleanupNames.emplace_back(finalTopRun);
        }

        if (parsedQuery.sortHasBottom && parsedQuery.sortBottomCount > 0)
        {
            long long bottomStart = source->rowCount - parsedQuery.sortBottomCount;
            Table *bottomSegment = buildSegmentTable(source, bottomStart, parsedQuery.sortBottomCount);
            string finalBottomRun = externalSortTable(bottomSegment);
            sortedBottom = tableCatalogue.getTable(finalBottomRun);
            cleanupNames.emplace_back(bottomSegment->tableName);
            if (bottomSegment->tableName != finalBottomRun)
                cleanupNames.emplace_back(finalBottomRun);
        }
    }

    Table *output = materializeSortedOutput(source, sortedTop, sortedBottom, fullSort);

    if (parsedQuery.sortInPlace)
    {
        replaceTableInCatalogue(parsedQuery.sortRelationName, output);
    }
    else
    {
        for (int pageIndex = 0; pageIndex < (int)output->blockCount; pageIndex++)
        {
            string oldFile = "../data/temp/" + output->tableName + "_Page" + to_string(pageIndex);
            string newFile = "../data/temp/" + parsedQuery.sortResultRelationName + "_Page" + to_string(pageIndex);
            rename(oldFile.c_str(), newFile.c_str());
        }
        bufferManager.deleteFile(output->sourceFileName);
        output->tableName = parsedQuery.sortResultRelationName;
        output->sourceFileName = "../data/temp/" + parsedQuery.sortResultRelationName + ".csv";
        tableCatalogue.insertTable(output);
        bufferManager.resetPool();
    }

    for (const string &name : cleanupNames)
    {
        if (tableCatalogue.isTable(name))
            tableCatalogue.deleteTable(name);
    }
}
