#include "global.h"
#include "lockManager.h"

namespace
{
enum TransactionOperationType
{
    TXN_BEGIN,
    TXN_READ,
    TXN_WRITE,
    TXN_COMMIT
};

enum TransactionState
{
    TXN_NOT_STARTED,
    TXN_ACTIVE,
    TXN_WAITING,
    TXN_ABORTED,
    TXN_COMMITTED
};

enum OperationResult
{
    OPERATION_EXECUTED,
    OPERATION_WAITING,
    OPERATION_ABORTED
};

struct TransactionOperation
{
    TransactionOperationType type = TXN_BEGIN;
    string transactionName = "";
    string tableName = "";
    int pageNumber = 0;
    int scheduleStep = 0;
};

struct TransactionContext
{
    string name = "";
    long long timestamp = 0;
    TransactionState state = TXN_NOT_STARTED;
    vector<TransactionOperation> fullSchedule;
    deque<TransactionOperation> readyQueue;
    bool restartQueued = false;
};

string trim(const string &value)
{
    size_t left = value.find_first_not_of(" \t\r\n");
    if (left == string::npos)
        return "";
    size_t right = value.find_last_not_of(" \t\r\n");
    return value.substr(left, right - left + 1);
}

vector<string> splitScheduleLine(const string &line)
{
    vector<string> tokens;
    string token;
    stringstream stream(line);
    while (stream >> token)
        tokens.emplace_back(token);
    return tokens;
}

string stripExtension(string fileName)
{
    size_t dotPosition = fileName.find_last_of('.');
    if (dotPosition == string::npos)
        return fileName;
    return fileName.substr(0, dotPosition);
}

string lockTypeToString(PageLockType lockType)
{
    if (lockType == PAGE_SHARED)
        return "shared";
    if (lockType == PAGE_EXCLUSIVE)
        return "exclusive";
    return "unlocked";
}

string joinTransactionNames(const vector<string> &transactionNames)
{
    string result = "";
    for (int index = 0; index < transactionNames.size(); index++)
    {
        if (index != 0)
            result += ", ";
        result += transactionNames[index];
    }
    return result;
}

class TransactionScheduler
{
    string inputFilePath;
    string outputFilePath;
    vector<string> executionLog;
    LockManager lockManager;
    unordered_map<string, TransactionContext> transactions;
    unordered_map<string, long long> transactionTimestamps;
    vector<string> transactionOrder;
    queue<string> restartQueue;

    void appendLog(string logLine)
    {
        this->executionLog.emplace_back(logLine);
    }

    TransactionContext &getTransaction(string transactionName)
    {
        if (!this->transactions.count(transactionName))
        {
            TransactionContext context;
            context.name = transactionName;
            this->transactions[transactionName] = context;
            this->transactionOrder.emplace_back(transactionName);
        }
        return this->transactions[transactionName];
    }

    void validatePageOperation(const TransactionOperation &operation)
    {
        if (!tableCatalogue.isTable(operation.tableName))
            throw runtime_error("SEMANTIC ERROR: Relation doesn't exist");

        Table *table = tableCatalogue.getTable(operation.tableName);
        if (operation.pageNumber < 0 || operation.pageNumber >= (int)table->blockCount)
            throw runtime_error("SEMANTIC ERROR: Page doesn't exist");
    }

    void simulateRead(const TransactionOperation &operation)
    {
        Cursor cursor(operation.tableName, operation.pageNumber);
        cursor.getNext();
    }

    void simulateWrite(const TransactionOperation &operation)
    {
        Page page = bufferManager.getPage(operation.tableName, operation.pageNumber);
        page.getRow(0);
    }

    void logUnlocks(string transactionName, const vector<UnlockOperation> &unlockOperations)
    {
        for (const UnlockOperation &unlockOperation : unlockOperations)
            this->appendLog("unlock(" + unlockOperation.tableName + " " + to_string(unlockOperation.pageNumber) + ") by " + transactionName);
    }

    void retryWaitingTransactions()
    {
        bool progress = true;
        while (progress)
        {
            progress = false;
            for (const string &transactionName : this->transactionOrder)
            {
                TransactionContext &transaction = this->transactions[transactionName];
                if (transaction.state != TXN_WAITING || transaction.readyQueue.empty())
                    continue;

                transaction.state = TXN_ACTIVE;
                this->processTransaction(transaction.name);
                if (transaction.state != TXN_WAITING)
                    progress = true;
            }
        }
    }

    void abortTransaction(TransactionContext &transaction)
    {
        transaction.state = TXN_ABORTED;
        transaction.readyQueue.clear();
        this->appendLog("ABORT " + transaction.name);
        this->appendLog("ROLLBACK " + transaction.name);
        this->logUnlocks(transaction.name, this->lockManager.releaseLocks(transaction.name));

        if (!transaction.restartQueued)
        {
            transaction.restartQueued = true;
            this->restartQueue.push(transaction.name);
        }

        this->retryWaitingTransactions();
    }

    void commitTransaction(TransactionContext &transaction)
    {
        transaction.state = TXN_COMMITTED;
        this->appendLog("COMMIT " + transaction.name);
        this->logUnlocks(transaction.name, this->lockManager.releaseLocks(transaction.name));
        this->retryWaitingTransactions();
    }

    string buildWaitMessage(const TransactionOperation &operation, const LockRequestResult &result)
    {
        return operation.transactionName + " waits (blocked by " + joinTransactionNames(result.blockers) + " on " + lockTypeToString(result.blockerType) + " lock)";
    }

    string buildDieMessage(const TransactionOperation &operation, const LockRequestResult &result)
    {
        return operation.transactionName + " dies (younger than " + joinTransactionNames(result.blockers) + ", wait-die aborts the request)";
    }

    OperationResult executeOperation(TransactionContext &transaction, const TransactionOperation &operation)
    {
        if (operation.type == TXN_BEGIN)
        {
            if (transaction.state != TXN_NOT_STARTED)
                throw runtime_error("SCHEDULE ERROR");

            transaction.state = TXN_ACTIVE;
            transaction.timestamp = operation.scheduleStep;
            this->transactionTimestamps[transaction.name] = transaction.timestamp;
            this->appendLog("BEGIN " + transaction.name);
            return OPERATION_EXECUTED;
        }

        if (transaction.state != TXN_ACTIVE)
            throw runtime_error("SCHEDULE ERROR");

        if (operation.type == TXN_READ || operation.type == TXN_WRITE)
            this->validatePageOperation(operation);

        if (operation.type == TXN_READ)
        {
            this->appendLog(operation.transactionName + " requests shared lock(" + operation.tableName + " " + to_string(operation.pageNumber) + ")");
            LockRequestResult result = this->lockManager.requestSharedLock(operation.transactionName, transaction.timestamp, operation.tableName, operation.pageNumber, this->transactionTimestamps);
            if (result.granted)
            {
                this->appendLog("Lock granted");
                this->simulateRead(operation);
                this->appendLog("READ " + operation.transactionName + " " + operation.tableName + " " + to_string(operation.pageNumber));
                return OPERATION_EXECUTED;
            }

            if (result.shouldWait)
            {
                transaction.state = TXN_WAITING;
                this->appendLog(this->buildWaitMessage(operation, result));
                return OPERATION_WAITING;
            }

            this->appendLog(this->buildDieMessage(operation, result));
            this->abortTransaction(transaction);
            return OPERATION_ABORTED;
        }

        if (operation.type == TXN_WRITE)
        {
            this->appendLog(operation.transactionName + " requests exclusive lock(" + operation.tableName + " " + to_string(operation.pageNumber) + ")");
            LockRequestResult result = this->lockManager.requestExclusiveLock(operation.transactionName, transaction.timestamp, operation.tableName, operation.pageNumber, this->transactionTimestamps);
            if (result.granted)
            {
                this->appendLog("Lock granted");
                this->simulateWrite(operation);
                this->appendLog("WRITE " + operation.transactionName + " " + operation.tableName + " " + to_string(operation.pageNumber));
                return OPERATION_EXECUTED;
            }

            if (result.shouldWait)
            {
                transaction.state = TXN_WAITING;
                this->appendLog(this->buildWaitMessage(operation, result));
                return OPERATION_WAITING;
            }

            this->appendLog(this->buildDieMessage(operation, result));
            this->abortTransaction(transaction);
            return OPERATION_ABORTED;
        }

        if (operation.type == TXN_COMMIT)
        {
            this->commitTransaction(transaction);
            return OPERATION_EXECUTED;
        }

        throw runtime_error("SCHEDULE ERROR");
    }

    void processTransaction(string transactionName)
    {
        TransactionContext &transaction = this->transactions[transactionName];
        if (transaction.state == TXN_ABORTED || transaction.state == TXN_COMMITTED)
            return;

        while (!transaction.readyQueue.empty())
        {
            if (transaction.state == TXN_WAITING)
                return;

            TransactionOperation operation = transaction.readyQueue.front();
            OperationResult result = this->executeOperation(transaction, operation);
            if (result != OPERATION_EXECUTED)
                return;

            transaction.readyQueue.pop_front();
        }
    }

    TransactionOperation parseOperation(string scheduleLine, int scheduleStep)
    {
        vector<string> tokens = splitScheduleLine(scheduleLine);
        if (tokens.empty())
            throw runtime_error("SYNTAX ERROR");

        TransactionOperation operation;
        operation.scheduleStep = scheduleStep;

        if (tokens[0] == "BEGIN" && tokens.size() == 2)
        {
            operation.type = TXN_BEGIN;
            operation.transactionName = tokens[1];
            return operation;
        }

        if (tokens[0] == "COMMIT" && tokens.size() == 2)
        {
            operation.type = TXN_COMMIT;
            operation.transactionName = tokens[1];
            return operation;
        }

        if ((tokens[0] == "READ" || tokens[0] == "WRITE") && tokens.size() == 4)
        {
            operation.type = (tokens[0] == "READ") ? TXN_READ : TXN_WRITE;
            operation.transactionName = tokens[1];
            operation.tableName = tokens[2];
            try
            {
                operation.pageNumber = stoi(tokens[3]);
            }
            catch (const exception &)
            {
                throw runtime_error("SYNTAX ERROR");
            }
            return operation;
        }

        throw runtime_error("SYNTAX ERROR");
    }

    void processScheduleFile()
    {
        ifstream scheduleFile(this->inputFilePath, ios::in);
        string scheduleLine;
        int scheduleStep = 0;

        while (getline(scheduleFile, scheduleLine))
        {
            scheduleLine = trim(scheduleLine);
            if (scheduleLine.empty())
                continue;

            scheduleStep++;
            TransactionOperation operation = this->parseOperation(scheduleLine, scheduleStep);
            TransactionContext &transaction = this->getTransaction(operation.transactionName);
            transaction.fullSchedule.emplace_back(operation);

            if (transaction.state != TXN_ABORTED && transaction.state != TXN_COMMITTED)
                transaction.readyQueue.push_back(operation);

            this->processTransaction(transaction.name);
        }
    }

    void restartTransactions()
    {
        while (!this->restartQueue.empty())
        {
            string transactionName = this->restartQueue.front();
            this->restartQueue.pop();

            TransactionContext &transaction = this->transactions[transactionName];
            transaction.restartQueued = false;
            transaction.state = TXN_ACTIVE;
            transaction.readyQueue.clear();

            this->appendLog("RESTART " + transaction.name);
            for (const TransactionOperation &operation : transaction.fullSchedule)
                if (operation.type != TXN_BEGIN)
                    transaction.readyQueue.push_back(operation);

            this->processTransaction(transaction.name);
        }
    }

    void writeOutput()
    {
        ofstream outputFile(this->outputFilePath, ios::trunc);
        for (const string &logLine : this->executionLog)
            outputFile << logLine << endl;
        outputFile.close();
    }

public:
    TransactionScheduler(string inputFileName)
    {
        this->inputFilePath = "../data/" + inputFileName;
        this->outputFilePath = "../data/" + stripExtension(inputFileName) + " output.txt";
    }

    bool run(string &errorMessage)
    {
        try
        {
            this->processScheduleFile();
            this->retryWaitingTransactions();
            this->restartTransactions();
        }
        catch (const exception &exception)
        {
            errorMessage = exception.what();
            this->appendLog(errorMessage);
            this->writeOutput();
            return false;
        }

        this->writeOutput();
        return true;
    }

    string getOutputFilePath() const
    {
        return this->outputFilePath;
    }
};
}

bool syntacticParseTRANSACTION()
{
    logger.log("syntacticParseTRANSACTION");
    if (tokenizedQuery.size() != 2)
    {
        cout << "SYNTAX ERROR" << endl;
        return false;
    }

    parsedQuery.queryType = TRANSACTION;
    parsedQuery.transactionFileName = tokenizedQuery[1];
    return true;
}

bool semanticParseTRANSACTION()
{
    logger.log("semanticParseTRANSACTION");
    if (!isTransactionFile(parsedQuery.transactionFileName))
    {
        cout << "SEMANTIC ERROR: Schedule file doesn't exist" << endl;
        return false;
    }
    return true;
}

void executeTRANSACTION()
{
    logger.log("executeTRANSACTION");
    TransactionScheduler scheduler(parsedQuery.transactionFileName);
    string errorMessage = "";

    if (!scheduler.run(errorMessage))
    {
        cout << errorMessage << endl;
        return;
    }

    cout << "Transaction log written to " << scheduler.getOutputFilePath() << endl;
}
