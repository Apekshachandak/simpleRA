#pragma once

#include "logger.h"

enum PageLockType
{
    PAGE_UNLOCKED,
    PAGE_SHARED,
    PAGE_EXCLUSIVE
};

struct LockRequestResult
{
    bool granted = false;
    bool shouldWait = false;
    vector<string> blockers;
    PageLockType blockerType = PAGE_UNLOCKED;
};

struct UnlockOperation
{
    string tableName = "";
    int pageNumber = 0;
};

class LockManager
{
    struct PageLockState
    {
        PageLockType lockType = PAGE_UNLOCKED;
        unordered_set<string> owners;
    };

    unordered_map<string, PageLockState> pageLocks;

    string makePageKey(string tableName, int pageNumber) const;
    bool canGrantShared(string transactionName, const PageLockState &state, vector<string> &blockers, PageLockType &blockerType) const;
    bool canGrantExclusive(string transactionName, const PageLockState &state, vector<string> &blockers, PageLockType &blockerType) const;
    bool isRequesterOlder(long long requesterTimestamp, const vector<string> &blockers, const unordered_map<string, long long> &transactionTimestamps) const;

public:
    LockRequestResult requestSharedLock(string transactionName, long long requesterTimestamp, string tableName, int pageNumber, const unordered_map<string, long long> &transactionTimestamps);
    LockRequestResult requestExclusiveLock(string transactionName, long long requesterTimestamp, string tableName, int pageNumber, const unordered_map<string, long long> &transactionTimestamps);
    vector<UnlockOperation> releaseLocks(string transactionName);
};
