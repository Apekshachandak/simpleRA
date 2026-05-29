# Phase 3 Report

## Detailed Explanation of the Implementation

### Chosen technique
This phase implements **Strict Two-Phase Locking (Strict 2PL)** with the **wait-die deadlock prevention protocol** at **page granularity**.

### Parser and executor integration
- Added a new top-level command:
  - `TRANSACTION <input_file>`
- Extended the existing parser, semantic parser, and executor dispatch so transaction schedules are executed through the same overall control flow already used by the project.
- The schedule file is read from `data/`, and the execution log is written back to `data/` as:
  - `<input filename without extension> output.txt`

### Lock manager
- Added a dedicated `LockManager` that maintains in-memory metadata for each page:
  - lock type: `shared` / `exclusive`
  - owning transaction set
- Locks are tracked using a page key derived from:
  - relation name
  - page number

### Page-level validation and access
- Before a `READ` or `WRITE` is executed, the simulator validates:
  - the relation exists
  - the requested page exists in that relation
- Errors are reported exactly as required:
  - `SEMANTIC ERROR: Relation doesn't exist`
  - `SEMANTIC ERROR: Page doesn't exist`
- Successful accesses preserve the existing page flow:
  - `READ` uses `Cursor`
  - `WRITE` uses `BufferManager::getPage`
- Actual page contents are not modified, which matches the phase requirement that this is only a concurrency-control simulation.

### Strict 2PL behavior
- Shared locks are taken before reads.
- Exclusive locks are taken before writes.
- A transaction that already holds the only shared lock on a page can upgrade to exclusive.
- No lock is released until the transaction:
  - commits, or
  - aborts

### Wait-die protocol
- Each transaction gets a timestamp when its original `BEGIN` is processed.
- On conflict:
  - if the requester is older than all conflicting holders, it waits
  - otherwise it dies (aborts immediately)
- This avoids deadlock without implementing deadlock detection.

### Schedule processing
- The schedule file is processed in input order.
- Per-transaction order is preserved using an internal ready queue.
- If a transaction waits on an operation:
  - later operations for that same transaction are deferred
  - the blocked operation is retried when lock releases may make progress possible
- If a transaction dies:
  - it is aborted
  - rollback is logged
  - all its locks are released
  - it is placed in a restart queue

### Restart handling
- Aborted transactions are restarted after the original input schedule has been processed.
- On restart:
  - the transaction is re-executed from the start of its transactional actions
  - its original `BEGIN` is not replayed as a separate schedule line
  - a `RESTART <txn>` log entry is emitted

### Output logging
The output file records all important concurrency-control events, including:
- transaction starts
- lock requests
- lock grants
- waits
- deaths due to wait-die
- aborts and rollbacks
- unlock operations
- restarts
- final commits

## Reasoning for Choosing Strict 2PL Over Strict Timestamp Ordering

Strict 2PL was chosen because it fits the current SimpleRA codebase more naturally.

- The existing system already works around page access through `Cursor`, `Page`, and `BufferManager`, so adding lock checks before those accesses is a clean extension.
- Strict 2PL requires only page ownership metadata in memory and does not require changes to page contents or tuple versions.
- The logging requirements in the specification align very naturally with lock requests, waits, grants, unlocks, aborts, and restarts.
- Wait-die is straightforward to simulate in a single-threaded schedule executor while still matching the required concurrency-control decisions.

Strict timestamp ordering is also valid, but it would require read/write timestamp bookkeeping on every page access and a different restart model. For this codebase, strict 2PL produced a simpler and lower-risk integration.

## Assumptions

- Page numbers in the transaction schedule are interpreted using the same **zero-based page indexing** used internally by SimpleRA page files.
- Restarted transactions in the wait-die protocol retain their **original timestamp**, which is the standard starvation-avoidance interpretation of wait-die.
- Aborted transactions are restarted **after the original input schedule finishes**, in the order in which they were aborted.
- Transaction schedule files contain only the required commands:
  - `BEGIN`
  - `READ`
  - `WRITE`
  - `COMMIT`
- The transaction schedule is assumed to be well-formed with respect to transactional intent (for example, `BEGIN` appears before the transaction's data operations).
- Since the phase requires only a simulation, successful `WRITE` operations do not alter page contents.

## Contribution of Each Team Member

- Apeksha: Parser/executor integration for the `TRANSACTION` command and schedule-file handling.
- Jai: `LockManager` implementation and strict 2PL + wait-die conflict handling.
- Radha: Restart flow, execution logging, testing, and report preparation.

