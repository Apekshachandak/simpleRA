# Phase 3 Evaluation Script: Concurrency Control with 2PL + Wait-Die

## OPENING STATEMENT (30 seconds)

"We implemented **Strict Two-Phase Locking (2PL) with Wait-Die deadlock prevention** to ensure **serializability** in concurrent transactions. Our implementation operates at **page granularity** and maintains serializability by enforcing lock-based mutual exclusion and preventing deadlocks through the wait-die protocol."

---

## SECTION 1: PROBLEM & SOLUTION (1 minute)

### The Problem
"When multiple transactions run concurrently on the same page, conflicts arise:
- Two transactions reading the same page? ✅ OK (both can read)
- One reading, one writing the same page? ❌ CONFLICT (need to order them)
- Two writing the same page? ❌ CONFLICT (only one can write at a time)

Without concurrency control, these conflicts cause:
- **Dirty reads** - Reading uncommitted data
- **Lost updates** - One transaction overwrites another's changes
- Non-serializable schedules - Results depend on execution order, not logic"

### Our Solution
"We use **locks** to enforce mutual exclusion:
1. Before reading a page → acquire a **Shared Lock (S-lock)**
2. Before writing a page → acquire an **Exclusive Lock (X-lock)**
3. Locks prevent conflicting operations from executing simultaneously
4. **Wait-Die protocol** prevents deadlocks by forcing younger transactions to abort"

---

## SECTION 2: LOCK TYPES EXPLAINED (1 minute)

### Shared Lock (S-lock)
"Used for **READ operations**. Multiple transactions can hold S-locks on the same page simultaneously:
- T1 reads page 5 → gets S-lock
- T2 reads page 5 → also gets S-lock (no conflict, both can read)
- Result: Both operations execute immediately"

### Exclusive Lock (X-lock)
"Used for **WRITE operations**. Only one transaction can hold an X-lock on a page:
- T1 writes page 5 → gets X-lock (T1 is the only owner)
- T2 tries to read page 5 → needs S-lock BUT T1 has X-lock → CONFLICT
- T2 tries to write page 5 → needs X-lock BUT T1 has X-lock → CONFLICT
- Result: T2 must wait or die (based on wait-die rules)"

### Lock Compatibility Table
```
        |  UNLOCKED  | S-lock holder | X-lock holder
--------|------------|---------------|---------------
READ    |    YES     |      YES       |      NO
WRITE   |    YES     |      NO        |      NO
```

---

## SECTION 3: WAIT-DIE PROTOCOL (2 minutes)

### The Core Idea
"To prevent deadlock, we assign each transaction a **timestamp** based on when it starts:
- First transaction (T1) → timestamp = 1 (OLDEST, most privileged)
- Second transaction (T2) → timestamp = 2
- Third transaction (T3) → timestamp = 3 (YOUNGEST)

**Simple rule**: When a younger transaction wants a lock held by an older transaction:
- **Older waiting for younger** → WAIT (older has priority)
- **Younger waiting for older** → DIE (abort and retry later)"

### Why This Prevents Deadlock
"Consider two transactions:
- T1 (older, timestamp=1) wants lock on page A, held by T2 (younger)
- T2 (younger, timestamp=2) wants lock on page B, held by T1

With wait-die:
- T1 waits for T2? YES (T1 is older, allowed to wait)
- T2 waits for T1? NO (T2 is younger, must die)
- Result: T2 aborts, no circular wait, no deadlock ✅"

### Transaction Restart
"When a younger transaction dies:
1. It aborts (ABORT, ROLLBACK)
2. All its locks are released (so waiting transactions proceed)
3. It's queued for restart with a new timestamp
4. New timestamp makes it even 'older' than before
5. On restart, it has higher priority → eventually succeeds"

---

## SECTION 4: IMPLEMENTATION ARCHITECTURE (2 minutes)

### Three Main Components

#### 1. **LockManager** (manages lock state)
"Maintains a map where:
- **Key**: `tableName|pageNumber` (e.g., "student|3")
- **Value**: Lock state = {lock type, set of owner transactions}

Two critical methods:
- `requestSharedLock(T, tableName, pageNumber)` → Can T get S-lock?
- `requestExclusiveLock(T, tableName, pageNumber)` → Can T get X-lock?

For each request, three possible outcomes:
1. **GRANTED** → Lock given immediately
2. **WAIT** → Lock denied, but requester is older (wait allowed)
3. **DIE** → Lock denied, and requester is younger (must abort)"

#### 2. **TransactionScheduler** (orchestrates execution)
"Processes the input schedule step-by-step:
1. **Parse** each line (BEGIN T1, READ T1 student 0, etc.)
2. **Assign timestamps** as transactions begin (T1→t=1, T2→t=2, etc.)
3. **For each operation**:
   - Request appropriate lock from LockManager
   - If granted → execute (log READ/WRITE)
   - If wait → pause transaction, retry later
   - If die → abort, queue for restart
4. **Retry mechanism** → After a commit/abort, try unblocking transactions
5. **Restart aborted** transactions after all initial operations finish"

#### 3. **TransactionContext** (per-transaction state)
"Each transaction has:
- `name` (T1, T2, ...)
- `timestamp` (when it started)
- `state` (ACTIVE, WAITING, ABORTED, COMMITTED)
- `readyQueue` (pending operations)
- Full execution log"

---

## SECTION 5: EXECUTION FLOW (2 minutes)

### Step-by-Step Example: schedule2.txt

**Input:**
```
BEGIN T1
BEGIN T2
READ T1 student 0
WRITE T2 student 0
COMMIT T1
COMMIT T2
```

**Line 1: `BEGIN T1`**
```
Timeline: t=1
→ Create T1, assign timestamp=1 (OLDEST)
→ State: ACTIVE
→ Log: "BEGIN T1"
→ Proceed to next operation
```

**Line 2: `BEGIN T2`**
```
Timeline: t=2
→ Create T2, assign timestamp=2
→ State: ACTIVE
→ Log: "BEGIN T2"
→ Proceed to next operation
```

**Line 3: `READ T1 student 0`**
```
Timeline: t=3
→ T1 needs S-lock on (student, 0)
→ LockManager check: Is page free? YES
→ canGrantShared() → returns true
→ requestSharedLock() → granted=true
→ Log: "T1 requests shared lock(student 0)"
→ Log: "Lock granted"
→ Execute: cursor reads page
→ Log: "READ T1 student 0"
→ Page state: SHARED lock (owner: T1)
→ Proceed to next operation
```

**Line 4: `WRITE T2 student 0`**
```
Timeline: t=4
→ T2 needs X-lock on (student, 0)
→ LockManager check: Is page free? NO (has S-lock by T1)
→ canGrantExclusive() → returns false, blockers=[T1]
→ Apply wait-die:
     - requesterTimestamp = 2 (T2)
     - blockerTimestamp = 1 (T1)
     - isRequesterOlder(2, [T1]) → is 2 < 1? NO
     - shouldWait = false → T2 is YOUNGER
→ Log: "T2 requests exclusive lock(student 0)"
→ Log: "T2 dies (younger than T1, wait-die aborts)"
→ abortTransaction(T2):
     - State: ABORTED
     - Clear remaining operations
     - Log: "ABORT T2"
     - Log: "ROLLBACK T2"
     - Release locks (none for T2 currently)
     - Queue T2 for restart
→ retryWaitingTransactions() → none waiting
```

**Line 5: `COMMIT T1`**
```
Timeline: t=5
→ T1 commits (no conflicts now)
→ commitTransaction(T1):
     - State: COMMITTED
     - Log: "COMMIT T1"
     - Release all locks:
       ✓ T1 releases S-lock on (student, 0)
       ✓ Log: "unlock(student 0) by T1"
     - Page state: UNLOCKED
→ retryWaitingTransactions() → none waiting (T2 already aborted)
```

**Line 6: `COMMIT T2`**
```
Timeline: t=6
→ T2 state is ABORTED
→ Skip execution
→ T2 still in restartQueue
```

**Restart Phase:**
```
→ Restart T2 (from restartQueue)
→ Reset: state=ACTIVE, clear readyQueue
→ Log: "RESTART T2"
→ Re-add operations: [WRITE T2 student 0, COMMIT T2]

→ WRITE T2 student 0 (retry):
     - Request X-lock on (student, 0)
     - Page is now FREE (T1 released it)
     - granted = true
     - Log: "T2 requests exclusive lock(student 0)"
     - Log: "Lock granted"
     - Execute write simulation
     - Log: "WRITE T2 student 0"

→ COMMIT T2:
     - commitTransaction(T2):
       - State: COMMITTED
       - Log: "COMMIT T2"
       - Release locks: unlock(student 0) by T2
```

**Final Output:**
```
BEGIN T1
BEGIN T2
T1 requests shared lock(student 0)
Lock granted
READ T1 student 0
T2 requests exclusive lock(student 0)
T2 dies (younger than T1, wait-die aborts the request)
ABORT T2
ROLLBACK T2
COMMIT T1
unlock(student 0) by T1
RESTART T2
T2 requests exclusive lock(student 0)
Lock granted
WRITE T2 student 0
COMMIT T2
unlock(student 0) by T2
```

---

## SECTION 6: KEY CODE COMPONENTS (2 minutes)

### 1. canGrantExclusive() in LockManager
```cpp
bool canGrantExclusive(transactionName, pageState) {
    if (page is FREE)
        return true;
    
    if (only I own locks on this page)  // lock upgrade S→X
        return true;
    
    if (others own locks)
        return false;  // CONFLICT
}
```

"This checks if a transaction can get an X-lock:
- ✅ Free page? Yes
- ✅ Only I have locks? Yes (I can upgrade my S-lock to X)
- ❌ Others have locks? No (mutual exclusion)"

### 2. isRequesterOlder() in LockManager
```cpp
bool isRequesterOlder(requesterTS, blockersList) {
    for each blocker in blockersList {
        if (requesterTS >= blockerTimestamp)  // I'm not older
            return false;
    }
    return true;  // I'm older than ALL blockers
}
```

"This tells us if a requester can wait:
- If requester < blocker timestamp → requester is OLDER → return true (wait)
- If requester >= blocker timestamp → requester is YOUNGER → return false (die)"

### 3. executeOperation() in TransactionScheduler
```cpp
if (operation is READ) {
    result = lockManager.requestSharedLock();
    
    if (result.granted)
        → EXECUTE READ immediately
    else if (result.shouldWait)
        → WAIT (mark transaction as waiting, will retry later)
    else
        → DIE (abort and restart)
}
```

"This is the core decision logic:
1. Request lock
2. Check result
3. Execute, wait, or abort accordingly"

### 4. retryWaitingTransactions()
```cpp
while (progress == true) {
    for each waiting transaction {
        try to execute it again
        if it succeeds
            progress = true
    }
}
```

"After a commit/abort releases locks, this tries to unblock waiting transactions.
Loop until no more progress (all waiting transactions hit a wait condition again)."

---

## SECTION 7: WHY THIS ENSURES SERIALIZABILITY (1.5 minutes)

"Our implementation guarantees serializability through:

1. **Lock-based Mutual Exclusion**
   - S-locks prevent dirty writes (writers see committed data)
   - X-locks prevent lost updates (writers don't interfere)
   - Only one writer at a time on each page

2. **Wait-Die Prevents Deadlock**
   - Cycle-free waiting graph (younger never waits for older)
   - All transactions eventually complete
   - No circular hold-and-wait

3. **Timestamps Impose a Total Order**
   - T1 (t=1) always has priority over T2 (t=2)
   - This order is reflected in the output schedule
   - Output is serializable under this timestamp order

4. **Strict 2PL Preserves Isolation**
   - Locks held until COMMIT (not released early)
   - Other transactions see only committed effects
   - No intermediate/dirty state leaks

**Result**: The output schedule is **conflict-serializable** — it's equivalent to running transactions in some serial order (the timestamp order)."

---

## SECTION 8: COMPARISON WITH TIMESTAMP ORDERING (1 minute)

### Why We Chose 2PL + Wait-Die (if asked)

"The other option was **Timestamp Ordering (TO)**. Here's why 2PL is better:

| Feature | 2PL + Wait-Die | Timestamp Ordering |
|---------|---|---|
| **Deadlock Prevention** | Active (avoids cycles) | Reactive (aborts on conflict) |
| **Lock Overhead** | More locks, clearer protocol | No locks, but more aborts |
| **Intuition** | Natural mutual exclusion | Requires full history tracking |
| **Implementation** | Simpler state machine | More complex bookkeeping |
| **Performance** | Better for low-conflict workloads | Better for high-conflict workloads |

We chose 2PL because:
- Lock-based exclusion is intuitive (easier to reason about)
- Wait-die is elegant (simple timestamp comparison)
- Fewer aborts when conflicts are low (common case)
- Easier to debug via lock states"

---

## SECTION 9: ERROR HANDLING (30 seconds)

"We validate operations:

1. **Table Validation**
   ```cpp
   if (!tableCatalogue.isTable(tableName))
       throw "SEMANTIC ERROR: Relation doesn't exist"
   ```

2. **Page Validation**
   ```cpp
   if (pageNumber < 0 || pageNumber >= table.blockCount)
       throw "SEMANTIC ERROR: Page doesn't exist"
   ```

These errors are caught and logged to output file immediately."

---

## SECTION 10: STRICT 2PL PROPERTY (30 seconds)

"**Strict 2PL** means:
- **Growing Phase**: Transaction acquires locks as needed (READ → S-lock, WRITE → X-lock)
- **Lock Point**: All locks acquired before first COMMIT/ABORT
- **Shrinking Phase**: Locks released ONLY at COMMIT/ABORT, not before

Code proof:
```cpp
void commitTransaction(transaction) {
    state = COMMITTED;
    logUnlocks(lockManager.releaseLocks(transaction));
}

void abortTransaction(transaction) {
    state = ABORTED;
    logUnlocks(lockManager.releaseLocks(transaction));
}
```

Locks are released ONLY in these two functions, called when transaction ends. No early releases. ✅"

---

## SECTION 11: SIMULATION NATURE (30 seconds)

"This is a **simulation-based** implementation:
- No actual concurrent threads (single sequential processor)
- Operations don't modify page contents
- Focus is on lock decisions, not data effects
- Output log shows what WOULD happen if we truly parallelized

Example:
```cpp
void simulateRead(operation) {
    Cursor cursor(tableName, pageNumber);
    cursor.getNext();  // Just access, don't store result
}
```

This satisfies the requirement: 'Actual modification not required, focus on correct concurrency control decisions.'"

---

## CLOSING REMARKS (30 seconds)

"In summary:
1. We maintain **lock state** per page in LockManager
2. Transactions **request locks** before read/write
3. **Wait-die protocol** breaks ties (younger aborts)
4. **Timestamps** ensure fairness (older gets priority)
5. **Strict 2PL** ensures serializability (locks until commit)
6. Output log documents all decisions

The schedule is transformed from potentially non-serializable to **guaranteed serializable** under the timestamp order, while preventing any deadlock. Thank you!"

---

## QUICK DEFINITIONS (If asked quick questions)

**Q: What is serializability?**
A: "A schedule is serializable if its results are equivalent to some serial execution. Our 2PL ensures this by making the output equivalent to executing transactions in timestamp order."

**Q: Why do we need locks?**
A: "Without locks, conflicting operations can interfere. Locks enforce mutual exclusion: only one writer per page, readers don't see uncommitted writes."

**Q: How does wait-die prevent deadlock?**
A: "By ensuring that younger transactions never wait for older ones. This makes the wait graph cycle-free. Since we process sequentially, once a transaction waits, the older blocker will eventually commit and release."

**Q: What's the difference between S-lock and X-lock?**
A: "S-lock is for reads (shareable), X-lock is for writes (exclusive). S-locks don't block each other, but X-locks block both S and X. This prevents dirty reads and lost updates."

**Q: Why is it called 'Strict' 2PL?**
A: "Because locks are held until COMMIT/ABORT, not released early. This prevents cascading aborts and ensures recoverability."

**Q: How do you handle transaction restart?**
A: "Aborted transactions are queued in restartQueue. After initial schedule finishes, we restart them with re-added operations (except BEGIN, since transaction is already 'began'). They get a new higher timestamp on restart."

---

## MEMORY AIDS FOR INTERVIEW

1. **Timestamps = Birth order**: T1 born at t=1, T2 at t=2, etc. Older (smaller t) has priority.

2. **Wait-die = Age-based decision**: If younger wants lock from older → die. If older wants lock from younger → wait.

3. **Three outcomes per lock request**:
   - GRANTED ✅
   - WAIT ⏳ (for older)
   - DIE ☠️ (for younger)

4. **Lock release timing**: ONLY at COMMIT or ABORT. Nowhere else. (This is "Strict")

5. **Serializability achieved by**: Locks (mutual exclusion) + Wait-Die (deadlock prevention) + Timestamps (total order)

6. **Key insight**: We process sequentially but the LOG looks like concurrent execution with proper ordering guarantees.

---

**GOOD LUCK WITH YOUR EVALUATION! 🎯**
