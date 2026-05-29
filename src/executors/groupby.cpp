#include "global.h"

static bool parseBinaryOperatorToken(const string &token, BinaryOperator &binaryOperator)
{
    if (token == "<")
        binaryOperator = LESS_THAN;
    else if (token == ">")
        binaryOperator = GREATER_THAN;
    else if (token == ">=" || token == "=>")
        binaryOperator = GEQ;
    else if (token == "<=" || token == "=<")
        binaryOperator = LEQ;
    else if (token == "==")
        binaryOperator = EQUAL;
    else if (token == "!=")
        binaryOperator = NOT_EQUAL;
    else
        return false;
    return true;
}

static bool parseAggregateToken(const string &token, AggregateTerm &term)
{
    term = AggregateTerm();

    size_t openParen = token.find('(');
    size_t closeParen = token.find(')');
    if (openParen == string::npos || closeParen == string::npos || closeParen != token.size() - 1 || openParen == 0)
        return false;

    string functionName = token.substr(0, openParen);
    string argument = token.substr(openParen + 1, closeParen - openParen - 1);

    if (functionName == "MAX")
        term.type = AGG_MAX;
    else if (functionName == "MIN")
        term.type = AGG_MIN;
    else if (functionName == "COUNT")
        term.type = AGG_COUNT;
    else if (functionName == "SUM")
        term.type = AGG_SUM;
    else if (functionName == "AVG")
        term.type = AGG_AVG;
    else
        return false;

    if (term.type == AGG_COUNT && argument == "*")
    {
        term.isCountStar = true;
        term.columnName = "";
        return true;
    }

    if (argument.empty() || argument == "*")
        return false;

    term.columnName = argument;
    return true;
}

static string aggregateToString(AggregateType type)
{
    if (type == AGG_MAX)
        return "MAX";
    if (type == AGG_MIN)
        return "MIN";
    if (type == AGG_COUNT)
        return "COUNT";
    if (type == AGG_SUM)
        return "SUM";
    if (type == AGG_AVG)
        return "AVG";
    return "";
}

bool syntacticParseGROUPBY()
{
    logger.log("syntacticParseGROUPBY");

    int arrowPos = -1;
    for (int i = 0; i < (int)tokenizedQuery.size(); i++)
    {
        if (tokenizedQuery[i] == "<-")
        {
            arrowPos = i;
            break;
        }
    }

    if (arrowPos <= 0 || arrowPos + 2 >= (int)tokenizedQuery.size() || tokenizedQuery[arrowPos + 1] != "GROUP" || tokenizedQuery[arrowPos + 2] != "BY")
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }

    parsedQuery.queryType = GROUPBY;
    parsedQuery.groupByResultRelationNames.clear();
    parsedQuery.groupByColumns.clear();
    parsedQuery.groupByReturnAggregates.clear();

    for (int i = 0; i < arrowPos; i++)
        parsedQuery.groupByResultRelationNames.emplace_back(tokenizedQuery[i]);

    int fromPos = -1;
    int havingPos = -1;
    int returnPos = -1;

    for (int i = arrowPos + 3; i < (int)tokenizedQuery.size(); i++)
    {
        if (tokenizedQuery[i] == "FROM")
            fromPos = i;
        else if (tokenizedQuery[i] == "HAVING")
            havingPos = i;
        else if (tokenizedQuery[i] == "RETURN")
            returnPos = i;
    }

    if (fromPos == -1 || havingPos == -1 || returnPos == -1 || !(fromPos < havingPos && havingPos < returnPos))
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }

    for (int i = arrowPos + 3; i < fromPos; i++)
        parsedQuery.groupByColumns.emplace_back(tokenizedQuery[i]);

    if (parsedQuery.groupByColumns.empty() || fromPos + 1 >= (int)tokenizedQuery.size())
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }

    parsedQuery.groupByRelationName = tokenizedQuery[fromPos + 1];

    if (havingPos + 4 != returnPos)
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }

    if (!parseAggregateToken(tokenizedQuery[havingPos + 1], parsedQuery.groupByHavingLeft))
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }

    if (!parseBinaryOperatorToken(tokenizedQuery[havingPos + 2], parsedQuery.groupByHavingBinaryOperator))
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }

    regex numeric("[0-9]+");
    if (regex_match(tokenizedQuery[havingPos + 3], numeric))
    {
        parsedQuery.groupByHavingIsNumberComparison = true;
        parsedQuery.groupByHavingNumber = stoi(tokenizedQuery[havingPos + 3]);
        parsedQuery.groupByHavingRight = AggregateTerm();
    }
    else
    {
        parsedQuery.groupByHavingIsNumberComparison = false;
        if (!parseAggregateToken(tokenizedQuery[havingPos + 3], parsedQuery.groupByHavingRight))
        {
            cout << "SYNTAX ERROR" << endl;
            return false;
        }
    }

    for (int i = returnPos + 1; i < (int)tokenizedQuery.size(); i++)
    {
        AggregateTerm term;
        if (!parseAggregateToken(tokenizedQuery[i], term))
        {
            cout << "SYNTAX ERROR" << endl;
            return false;
        }
        parsedQuery.groupByReturnAggregates.emplace_back(term);
    }

    if (parsedQuery.groupByReturnAggregates.empty() ||
        parsedQuery.groupByResultRelationNames.size() != parsedQuery.groupByColumns.size() ||
        parsedQuery.groupByColumns.size() != parsedQuery.groupByReturnAggregates.size())
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }

    return true;
}

static bool aggregateColumnExists(const AggregateTerm &term, Table *table)
{
    if (term.type == AGG_NONE)
        return false;
    if (term.isCountStar)
        return true;
    return table->isColumn(term.columnName);
}

bool semanticParseGROUPBY()
{
    logger.log("semanticParseGROUPBY");

    if (!tableCatalogue.isTable(parsedQuery.groupByRelationName))
    {
        cout << "SEMANTIC ERROR: Relation doesn't exist" << endl;
        return false;
    }

    Table *table = tableCatalogue.getTable(parsedQuery.groupByRelationName);

    for (const string &resultName : parsedQuery.groupByResultRelationNames)
    {
        if (tableCatalogue.isTable(resultName))
        {
            cout << "SEMANTIC ERROR: Resultant relation already exists" << endl;
            return false;
        }
    }

    for (const string &column : parsedQuery.groupByColumns)
    {
        if (!table->isColumn(column))
        {
            cout << "SEMANTIC ERROR: Group By column doesn't exist in relation" << endl;
            return false;
        }
    }

    if (!aggregateColumnExists(parsedQuery.groupByHavingLeft, table) ||
        (!parsedQuery.groupByHavingIsNumberComparison && !aggregateColumnExists(parsedQuery.groupByHavingRight, table)))
    {
        cout << "SEMANTIC ERROR: Having column doesn't exist in relation" << endl;
        return false;
    }

    for (const AggregateTerm &term : parsedQuery.groupByReturnAggregates)
    {
        if (!aggregateColumnExists(term, table))
        {
            cout << "SEMANTIC ERROR: Return column doesn't exist in relation" << endl;
            return false;
        }
    }

    return true;
}

struct GroupStats
{
    long long count = 0;
    unordered_map<int, long long> sums;
    unordered_map<int, int> mins;
    unordered_map<int, int> maxs;
};

static int evaluateAggregate(const AggregateTerm &term, const GroupStats &stats, const unordered_map<string, int> &columnIndexMap)
{
    if (term.type == AGG_COUNT)
        return (int)stats.count;

    int columnIndex = columnIndexMap.at(term.columnName);
    if (term.type == AGG_SUM)
        return (int)stats.sums.at(columnIndex);
    if (term.type == AGG_MIN)
        return stats.mins.at(columnIndex);
    if (term.type == AGG_MAX)
        return stats.maxs.at(columnIndex);

    long long sum = stats.sums.at(columnIndex);
    return (int)llround((double)sum / (double)stats.count);
}

static string getReturnColumnName(const AggregateTerm &term)
{
    if (term.type == AGG_COUNT && term.isCountStar)
        return "COUNT";
    return aggregateToString(term.type) + term.columnName;
}

void executeGROUPBY()
{
    logger.log("executeGROUPBY");

    Table *source = tableCatalogue.getTable(parsedQuery.groupByRelationName);

    unordered_map<string, int> sourceColumnIndex;
    for (int i = 0; i < (int)source->columns.size(); i++)
        sourceColumnIndex[source->columns[i]] = i;

    for (int i = 0; i < (int)parsedQuery.groupByColumns.size(); i++)
    {
        string groupColumn = parsedQuery.groupByColumns[i];
        AggregateTerm returnTerm = parsedQuery.groupByReturnAggregates[i];

        int groupColumnIndex = source->getColumnIndex(groupColumn);

        unordered_map<int, GroupStats> groupedStats;
        vector<int> groupOrder;

        Cursor cursor = source->getCursor();
        vector<int> row = cursor.getNext();

        while (!row.empty())
        {
            int key = row[groupColumnIndex];
            if (!groupedStats.count(key))
                groupOrder.emplace_back(key);

            GroupStats &stats = groupedStats[key];
            stats.count++;

            for (int col = 0; col < (int)row.size(); col++)
            {
                stats.sums[col] += row[col];
                if (!stats.mins.count(col))
                {
                    stats.mins[col] = row[col];
                    stats.maxs[col] = row[col];
                }
                else
                {
                    stats.mins[col] = min(stats.mins[col], row[col]);
                    stats.maxs[col] = max(stats.maxs[col], row[col]);
                }
            }

            row = cursor.getNext();
        }

        vector<string> columns = {groupColumn, getReturnColumnName(returnTerm)};
        Table *resultTable = new Table(parsedQuery.groupByResultRelationNames[i], columns);
        long long outputRows = 0;

        for (int key : groupOrder)
        {
            GroupStats &stats = groupedStats[key];
            int leftValue = evaluateAggregate(parsedQuery.groupByHavingLeft, stats, sourceColumnIndex);
            int rightValue;
            if (parsedQuery.groupByHavingIsNumberComparison)
                rightValue = parsedQuery.groupByHavingNumber;
            else
                rightValue = evaluateAggregate(parsedQuery.groupByHavingRight, stats, sourceColumnIndex);

            if (!evaluateBinOp(leftValue, rightValue, parsedQuery.groupByHavingBinaryOperator))
                continue;

            int returnValue = evaluateAggregate(returnTerm, stats, sourceColumnIndex);
            resultTable->writeRow<int>({key, returnValue});
            outputRows++;
        }

        if (outputRows == 0 || !resultTable->blockify())
        {
            resultTable->unload();
            delete resultTable;
        }
        else
        {
            tableCatalogue.insertTable(resultTable);
        }
    }
}
