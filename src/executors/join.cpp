#include "global.h"

static int joinTempCounter = 0;

static string makeJoinTempName(const string &prefix)
{
    return "__TMP_JOIN_" + prefix + "_" + to_string(joinTempCounter++);
}

static bool parseQualifiedColumn(const string &token, string &relationName, string &columnName)
{
    size_t dotPos = token.find('.');
    if (dotPos == string::npos || dotPos == 0 || dotPos == token.size() - 1 || token.find('.', dotPos + 1) != string::npos)
        return false;
    relationName = token.substr(0, dotPos);
    columnName = token.substr(dotPos + 1);
    return true;
}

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

bool syntacticParseJOIN()
{
    logger.log("syntacticParseJOIN");

    if (tokenizedQuery.size() < 8 || tokenizedQuery[1] != "<-")
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }

    parsedQuery.queryType = JOIN;
    parsedQuery.joinResultRelationName = tokenizedQuery[0];

    if (tokenizedQuery[2] != "JOIN" || tokenizedQuery[5] != "ON")
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }

    parsedQuery.joinFirstRelationName = tokenizedQuery[3];
    parsedQuery.joinSecondRelationName = tokenizedQuery[4];

    int wherePos = -1;
    int projectPos = -1;
    for (int i = 6; i < (int)tokenizedQuery.size(); i++)
    {
        if (tokenizedQuery[i] == "WHERE")
        {
            wherePos = i;
            break;
        }
        if (tokenizedQuery[i] == "PROJECT")
        {
            projectPos = i;
            break;
        }
    }
    if (wherePos == -1)
    {
        for (int i = 6; i < (int)tokenizedQuery.size(); i++)
        {
            if (tokenizedQuery[i] == "PROJECT")
            {
                projectPos = i;
                break;
            }
        }
    }
    else
    {
        for (int i = wherePos + 1; i < (int)tokenizedQuery.size(); i++)
        {
            if (tokenizedQuery[i] == "PROJECT")
            {
                projectPos = i;
                break;
            }
        }
    }

    int conditionEnd = (wherePos != -1) ? wherePos : ((projectPos != -1) ? projectPos : tokenizedQuery.size());
    vector<string> conditionTokens;
    for (int i = 6; i < conditionEnd; i++)
        conditionTokens.emplace_back(tokenizedQuery[i]);

    if (conditionTokens.size() == 3)
    {
        if (conditionTokens[1] != "==")
        {
            cout << "SYNTAX ERROR" << endl;
            return false;
        }

        string firstRelation, firstColumn, secondRelation, secondColumn;
        if (!parseQualifiedColumn(conditionTokens[0], firstRelation, firstColumn) || !parseQualifiedColumn(conditionTokens[2], secondRelation, secondColumn))
        {
            cout << "SYNTAX ERROR" << endl;
            return false;
        }

        parsedQuery.joinConditionType = JOIN_ATTR_EQUALITY;
        parsedQuery.joinFirstColumnName = conditionTokens[0];
        parsedQuery.joinSecondColumnName = conditionTokens[2];
        parsedQuery.joinArithmeticOperator = ARITH_NONE;
        parsedQuery.joinArithmeticNumber = 0;
    }
    else if (conditionTokens.size() == 5)
    {
        if (conditionTokens[3] != "==")
        {
            cout << "SYNTAX ERROR" << endl;
            return false;
        }

        string firstRelation, firstColumn, secondRelation, secondColumn;
        if (!parseQualifiedColumn(conditionTokens[0], firstRelation, firstColumn) || !parseQualifiedColumn(conditionTokens[2], secondRelation, secondColumn))
        {
            cout << "SYNTAX ERROR" << endl;
            return false;
        }

        regex numeric("[0-9]+");
        if (!regex_match(conditionTokens[4], numeric))
        {
            cout << "SYNTAX ERROR" << endl;
            return false;
        }

        parsedQuery.joinConditionType = JOIN_ARITHMETIC;
        parsedQuery.joinFirstColumnName = conditionTokens[0];
        parsedQuery.joinSecondColumnName = conditionTokens[2];
        parsedQuery.joinArithmeticNumber = stoi(conditionTokens[4]);

        if (conditionTokens[1] == "+")
            parsedQuery.joinArithmeticOperator = ARITH_PLUS;
        else if (conditionTokens[1] == "-")
            parsedQuery.joinArithmeticOperator = ARITH_MINUS;
        else
        {
            cout << "SYNTAX ERROR" << endl;
            return false;
        }
    }
    else
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }

    parsedQuery.joinHasWhereClause = false;
    if (wherePos != -1)
    {
        int whereEnd = (projectPos != -1) ? projectPos : tokenizedQuery.size();
        if (whereEnd - wherePos != 4)
        {
            cout << "SYNTAX ERROR" << endl;
            return false;
        }

        string whereRelation, whereColumn;
        if (!parseQualifiedColumn(tokenizedQuery[wherePos + 1], whereRelation, whereColumn))
        {
            cout << "SYNTAX ERROR" << endl;
            return false;
        }

        regex numeric("[-]?[0-9]+");
        if (!regex_match(tokenizedQuery[wherePos + 3], numeric))
        {
            cout << "SYNTAX ERROR" << endl;
            return false;
        }

        BinaryOperator whereOperator;
        if (!parseBinaryOperatorToken(tokenizedQuery[wherePos + 2], whereOperator))
        {
            cout << "SYNTAX ERROR" << endl;
            return false;
        }

        parsedQuery.joinHasWhereClause = true;
        parsedQuery.joinWhereRelationName = whereRelation;
        parsedQuery.joinWhereColumnName = whereColumn;
        parsedQuery.joinWhereBinaryOperator = whereOperator;
        parsedQuery.joinWhereNumber = stoi(tokenizedQuery[wherePos + 3]);
    }

    parsedQuery.joinHasProjectClause = false;
    parsedQuery.joinProjectColumns.clear();
    if (projectPos != -1)
    {
        if (projectPos + 1 >= (int)tokenizedQuery.size())
        {
            cout << "SYNTAX ERROR" << endl;
            return false;
        }

        parsedQuery.joinHasProjectClause = true;
        for (int i = projectPos + 1; i < (int)tokenizedQuery.size(); i++)
        {
            string relationName, columnName;
            if (!parseQualifiedColumn(tokenizedQuery[i], relationName, columnName))
            {
                cout << "SYNTAX ERROR" << endl;
                return false;
            }
            parsedQuery.joinProjectColumns.emplace_back(relationName, columnName);
        }
    }

    return true;
}

static bool semanticCheckJoinColumn(const string &qualifiedColumnToken)
{
    string relationName, columnName;
    if (!parseQualifiedColumn(qualifiedColumnToken, relationName, columnName))
        return false;

    if (relationName != parsedQuery.joinFirstRelationName && relationName != parsedQuery.joinSecondRelationName)
        return false;

    return tableCatalogue.isColumnFromTable(columnName, relationName);
}

bool semanticParseJOIN()
{
    logger.log("semanticParseJOIN");

    if (tableCatalogue.isTable(parsedQuery.joinResultRelationName))
    {
        cout << "SEMANTIC ERROR: Resultant relation already exists" << endl;
        return false;
    }

    if (!tableCatalogue.isTable(parsedQuery.joinFirstRelationName) || !tableCatalogue.isTable(parsedQuery.joinSecondRelationName))
    {
        cout << "SEMANTIC ERROR: Relation doesn't exist" << endl;
        return false;
    }

    if (!semanticCheckJoinColumn(parsedQuery.joinFirstColumnName) || !semanticCheckJoinColumn(parsedQuery.joinSecondColumnName))
    {
        cout << "SEMANTIC ERROR: Column doesn't exist in relation" << endl;
        return false;
    }

    if (parsedQuery.joinHasWhereClause)
    {
        if ((parsedQuery.joinWhereRelationName != parsedQuery.joinFirstRelationName && parsedQuery.joinWhereRelationName != parsedQuery.joinSecondRelationName) ||
            !tableCatalogue.isColumnFromTable(parsedQuery.joinWhereColumnName, parsedQuery.joinWhereRelationName))
        {
            cout << "SEMANTIC ERROR: Column doesn't exist in relation" << endl;
            return false;
        }
    }

    if (parsedQuery.joinHasProjectClause)
    {
        for (const auto &projectColumn : parsedQuery.joinProjectColumns)
        {
            if ((projectColumn.first != parsedQuery.joinFirstRelationName && projectColumn.first != parsedQuery.joinSecondRelationName) ||
                !tableCatalogue.isColumnFromTable(projectColumn.second, projectColumn.first))
            {
                cout << "SEMANTIC ERROR: Column doesn't exist in relation" << endl;
                return false;
            }
        }
    }

    return true;
}

static int transformedJoinKey(bool isLeftSide, int rawValue)
{
    if (parsedQuery.joinConditionType == JOIN_ATTR_EQUALITY)
        return rawValue;

    if (isLeftSide)
        return rawValue;

    if (parsedQuery.joinArithmeticOperator == ARITH_PLUS)
        return parsedQuery.joinArithmeticNumber - rawValue;

    return parsedQuery.joinArithmeticNumber + rawValue;
}

static vector<Table *> createJoinPartitions(Table *table, bool isLeftSide, int keyColumnIndex, int partitionCount)
{
    vector<Table *> partitions(partitionCount, nullptr);

    for (int i = 0; i < partitionCount; i++)
    {
        string partName = makeJoinTempName((isLeftSide ? "L" : "R") + to_string(i));
        partitions[i] = new Table(partName, table->columns);
    }

    Cursor cursor = table->getCursor();
    vector<int> row = cursor.getNext();

    while (!row.empty())
    {
        int key = transformedJoinKey(isLeftSide, row[keyColumnIndex]);
        int partitionIndex = abs(key) % partitionCount;
        partitions[partitionIndex]->writeRow<int>(row);
        row = cursor.getNext();
    }

    for (int i = 0; i < partitionCount; i++)
    {
        if (partitions[i]->blockify())
            tableCatalogue.insertTable(partitions[i]);
        else
        {
            partitions[i]->unload();
            delete partitions[i];
            partitions[i] = nullptr;
        }
    }

    return partitions;
}

static void cleanupJoinPartitions(vector<Table *> &partitions)
{
    for (Table *partition : partitions)
    {
        if (partition == nullptr)
            continue;

        if (tableCatalogue.isTable(partition->tableName))
            tableCatalogue.deleteTable(partition->tableName);
        else
            delete partition;
    }
}

static vector<string> buildOutputColumns(const Table *leftTable, const Table *rightTable)
{
    vector<string> outputColumns;

    if (!parsedQuery.joinHasProjectClause)
    {
        outputColumns.insert(outputColumns.end(), leftTable->columns.begin(), leftTable->columns.end());
        outputColumns.insert(outputColumns.end(), rightTable->columns.begin(), rightTable->columns.end());
        return outputColumns;
    }

    for (const auto &projectColumn : parsedQuery.joinProjectColumns)
        outputColumns.emplace_back(projectColumn.second);

    return outputColumns;
}

void executeJOIN()
{
    logger.log("executeJOIN");

    Table *leftTable = tableCatalogue.getTable(parsedQuery.joinFirstRelationName);
    Table *rightTable = tableCatalogue.getTable(parsedQuery.joinSecondRelationName);

    string leftJoinRelation, leftJoinColumn;
    string rightJoinRelation, rightJoinColumn;
    parseQualifiedColumn(parsedQuery.joinFirstColumnName, leftJoinRelation, leftJoinColumn);
    parseQualifiedColumn(parsedQuery.joinSecondColumnName, rightJoinRelation, rightJoinColumn);

    if (leftJoinRelation != parsedQuery.joinFirstRelationName)
    {
        swap(leftJoinRelation, rightJoinRelation);
        swap(leftJoinColumn, rightJoinColumn);
    }

    int leftJoinIndex = leftTable->getColumnIndex(leftJoinColumn);
    int rightJoinIndex = rightTable->getColumnIndex(rightJoinColumn);

    int partitionCount = max(1, (int)BLOCK_COUNT - 1);

    vector<Table *> leftPartitions = createJoinPartitions(leftTable, true, leftJoinIndex, partitionCount);
    vector<Table *> rightPartitions = createJoinPartitions(rightTable, false, rightJoinIndex, partitionCount);

    vector<string> outputColumns = buildOutputColumns(leftTable, rightTable);
    Table *resultantTable = new Table(parsedQuery.joinResultRelationName, outputColumns);

    int whereCombinedColumnIndex = -1;
    if (parsedQuery.joinHasWhereClause)
    {
        if (parsedQuery.joinWhereRelationName == parsedQuery.joinFirstRelationName)
            whereCombinedColumnIndex = leftTable->getColumnIndex(parsedQuery.joinWhereColumnName);
        else
            whereCombinedColumnIndex = leftTable->columnCount + rightTable->getColumnIndex(parsedQuery.joinWhereColumnName);
    }

    vector<int> projectIndices;
    if (parsedQuery.joinHasProjectClause)
    {
        for (const auto &projectColumn : parsedQuery.joinProjectColumns)
        {
            if (projectColumn.first == parsedQuery.joinFirstRelationName)
                projectIndices.emplace_back(leftTable->getColumnIndex(projectColumn.second));
            else
                projectIndices.emplace_back(leftTable->columnCount + rightTable->getColumnIndex(projectColumn.second));
        }
    }

    long long outputRowCount = 0;

    for (int i = 0; i < partitionCount; i++)
    {
        if (leftPartitions[i] == nullptr || rightPartitions[i] == nullptr)
            continue;

        Table *buildPartition = leftPartitions[i];
        Table *probePartition = rightPartitions[i];
        bool buildIsLeft = true;

        if (rightPartitions[i]->rowCount < leftPartitions[i]->rowCount)
        {
            buildPartition = rightPartitions[i];
            probePartition = leftPartitions[i];
            buildIsLeft = false;
        }

        int buildJoinIndex = buildIsLeft ? leftJoinIndex : rightJoinIndex;
        int probeJoinIndex = buildIsLeft ? rightJoinIndex : leftJoinIndex;

        unordered_map<int, vector<vector<int>>> hashTable;
        Cursor buildCursor = buildPartition->getCursor();
        vector<int> row = buildCursor.getNext();
        while (!row.empty())
        {
            int transformedKey = transformedJoinKey(buildIsLeft, row[buildJoinIndex]);
            hashTable[transformedKey].emplace_back(row);
            row = buildCursor.getNext();
        }

        Cursor probeCursor = probePartition->getCursor();
        row = probeCursor.getNext();
        while (!row.empty())
        {
            int transformedKey = transformedJoinKey(!buildIsLeft, row[probeJoinIndex]);
            auto it = hashTable.find(transformedKey);
            if (it != hashTable.end())
            {
                for (const vector<int> &buildRow : it->second)
                {
                    vector<int> leftRow = buildIsLeft ? buildRow : row;
                    vector<int> rightRow = buildIsLeft ? row : buildRow;

                    vector<int> combinedRow = leftRow;
                    combinedRow.insert(combinedRow.end(), rightRow.begin(), rightRow.end());

                    if (parsedQuery.joinHasWhereClause)
                    {
                        int value = combinedRow[whereCombinedColumnIndex];
                        if (!evaluateBinOp(value, parsedQuery.joinWhereNumber, parsedQuery.joinWhereBinaryOperator))
                            continue;
                    }

                    if (parsedQuery.joinHasProjectClause)
                    {
                        vector<int> projectedRow(projectIndices.size(), 0);
                        for (int col = 0; col < (int)projectIndices.size(); col++)
                            projectedRow[col] = combinedRow[projectIndices[col]];
                        resultantTable->writeRow<int>(projectedRow);
                    }
                    else
                    {
                        resultantTable->writeRow<int>(combinedRow);
                    }

                    outputRowCount++;
                }
            }
            row = probeCursor.getNext();
        }
    }

    cleanupJoinPartitions(leftPartitions);
    cleanupJoinPartitions(rightPartitions);

    if (outputRowCount == 0 || !resultantTable->blockify())
    {
        resultantTable->unload();
        delete resultantTable;
        return;
    }

    tableCatalogue.insertTable(resultantTable);
}
