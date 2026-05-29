#include "global.h"
#include "lockManager.h"

string LockManager::makePageKey(string tableName, int pageNumber) const
{
    return tableName + "|" + to_string(pageNumber);
}

bool LockManager::canGrantShared(string transactionName, const PageLockState &state, vector<string> &blockers, PageLockType &blockerType) const
{
    blockers.clear();
    blockerType = PAGE_UNLOCKED;

    if (state.lockType == PAGE_UNLOCKED || state.lockType == PAGE_SHARED)
        return true;

    if (state.owners.count(transactionName))
        return true;

    blockerType = PAGE_EXCLUSIVE;
    for (const string &owner : state.owners)
        blockers.emplace_back(owner);
    return false;
}

bool LockManager::canGrantExclusive(string transactionName, const PageLockState &state, vector<string> &blockers, PageLockType &blockerType) const
{
    blockers.clear();
    blockerType = PAGE_UNLOCKED;

    if (state.lockType == PAGE_UNLOCKED)
        return true;

    for (const string &owner : state.owners)
        if (owner != transactionName)
            blockers.emplace_back(owner);

    if (blockers.empty())
        return true;

    blockerType = state.lockType;
    return false;
}

bool LockManager::isRequesterOlder(long long requesterTimestamp, const vector<string> &blockers, const unordered_map<string, long long> &transactionTimestamps) const
{
    for (const string &blocker : blockers)
    {
        auto it = transactionTimestamps.find(blocker);
        if (it == transactionTimestamps.end() || requesterTimestamp >= it->second)
            return false;
    }
    return true;
}

LockRequestResult LockManager::requestSharedLock(string transactionName, long long requesterTimestamp, string tableName, int pageNumber, const unordered_map<string, long long> &transactionTimestamps)
{
    LockRequestResult result;
    string pageKey = this->makePageKey(tableName, pageNumber);
    PageLockState &state = this->pageLocks[pageKey];

    if (this->canGrantShared(transactionName, state, result.blockers, result.blockerType))
    {
        result.granted = true;
        if (!(state.lockType == PAGE_EXCLUSIVE && state.owners.count(transactionName)))
            state.lockType = PAGE_SHARED;
        state.owners.insert(transactionName);
        return result;
    }

    sort(result.blockers.begin(), result.blockers.end());
    result.shouldWait = this->isRequesterOlder(requesterTimestamp, result.blockers, transactionTimestamps);
    return result;
}

LockRequestResult LockManager::requestExclusiveLock(string transactionName, long long requesterTimestamp, string tableName, int pageNumber, const unordered_map<string, long long> &transactionTimestamps)
{
    LockRequestResult result;
    string pageKey = this->makePageKey(tableName, pageNumber);
    PageLockState &state = this->pageLocks[pageKey];

    if (this->canGrantExclusive(transactionName, state, result.blockers, result.blockerType))
    {
        result.granted = true;
        state.lockType = PAGE_EXCLUSIVE;
        state.owners.clear();
        state.owners.insert(transactionName);
        return result;
    }

    sort(result.blockers.begin(), result.blockers.end());
    result.shouldWait = this->isRequesterOlder(requesterTimestamp, result.blockers, transactionTimestamps);
    return result;
}

vector<UnlockOperation> LockManager::releaseLocks(string transactionName)
{
    vector<pair<string, UnlockOperation>> releasedLocks;

    for (auto it = this->pageLocks.begin(); it != this->pageLocks.end();)
    {
        if (!it->second.owners.count(transactionName))
        {
            ++it;
            continue;
        }

        string pageKey = it->first;
        size_t separator = pageKey.find('|');
        UnlockOperation unlockOperation;
        unlockOperation.tableName = pageKey.substr(0, separator);
        unlockOperation.pageNumber = stoi(pageKey.substr(separator + 1));
        releasedLocks.push_back({pageKey, unlockOperation});

        it->second.owners.erase(transactionName);
        if (it->second.owners.empty())
            it = this->pageLocks.erase(it);
        else
        {
            it->second.lockType = PAGE_SHARED;
            ++it;
        }
    }

    sort(releasedLocks.begin(), releasedLocks.end(),
         [](const pair<string, UnlockOperation> &left, const pair<string, UnlockOperation> &right)
         {
             return left.first < right.first;
         });

    vector<UnlockOperation> result;
    for (const auto &entry : releasedLocks)
        result.emplace_back(entry.second);
    return result;
}
