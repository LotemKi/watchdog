# Watchdog

A robust inter-process watchdog mechanism implemented in C/C++, designed to ensure high availability by automatically restarting a monitored process upon unexpected termination.

The system guarantees mutual supervision between two cooperating processes using POSIX signals, semaphores, and process control primitives.

---

## Overview

The Watchdog module provides:

* Automatic process resurrection on crash
* Bidirectional monitoring (client ↔ watchdog)
* Heartbeat-based liveness detection
* Graceful shutdown protocol
* Fault tolerance against unexpected termination
* Deterministic synchronization during startup

The design ensures that if either process terminates unexpectedly, the surviving process respawns it.

---

## Architecture

### Process Model

The system consists of:

* **Client Process** – The original application.
* **Watchdog Process** – A forked/exec companion process responsible for monitoring.

Both processes:

* Periodically send heartbeat signals.
* Monitor missed heartbeats.
* Respawn the peer if liveness fails.

---

## Core Mechanisms

### 1. Heartbeat

* Implemented via POSIX signals (e.g., `SIGUSR1`).
* Sent at fixed intervals.
* Receipt updates an atomic liveness counter.

---

### 2. Liveness Detection

Each process maintains:

* A counter of missed heartbeats.
* A threshold limit.

If threshold exceeded:

* Peer process is considered dead.
* Respawn sequence begins.

---

### 3. Respawn Strategy

Respawn is performed using:

* `fork()`
* `exec()` (re-executing the original binary)
* Environment variables or arguments to distinguish roles

Ensures full process isolation.

---

### 4. Synchronization

Startup synchronization uses:

* Named semaphores (`sem_open`)
* Shared environment signaling
* Blocking until both processes are ready

Prevents race conditions during initialization.

---

## Public API (Typical Interface)

Example conceptual API:

```c
int WatchdogStart(char *argv[]);
int WatchdogStop(void);
```

### WatchdogStart

* Forks watchdog process if not already running.
* Registers signal handlers.
* Initializes heartbeat scheduler.
* Blocks until synchronization complete.

### WatchdogStop

* Sends termination signal.
* Cleans up semaphores.
* Prevents further respawn.

---

## Execution Flow

1. Client starts.
2. WatchdogStart is invoked.
3. Watchdog process is forked.
4. Both processes:

   * Register signal handlers.
   * Begin heartbeat loop.
5. If one process dies:

   * The other detects missed heartbeats.
   * Respawns peer.

---

## Failure Handling

Handled Scenarios:

* `SIGKILL`
* Crash (segmentation fault)
* Unexpected exit
* Manual termination of one side

Not handled:

* Kernel panic
* Machine power failure
* Simultaneous failure of both processes

---

## Build Requirements

* POSIX-compliant OS (Linux recommended)
* GCC or Clang
* `-pthread`
* `<signal.h>`
* `<semaphore.h>`
* `<unistd.h>`

Example:

```bash
gcc -std=c99 watchdog.c -pthread -o watchdog
```
## Concurrency Guarantees

* Heartbeat interval is deterministic.
* Signal handlers are minimal and async-safe.
* Respawn is atomic relative to detection.
* Semaphore ensures safe startup ordering.

---

## Design Characteristics

### Strengths

* Fully autonomous supervision
* No shared memory required
* Low runtime overhead
* Deterministic failure detection
* Process isolation

### Tradeoffs

* Signal-based approach requires careful async-safe code
* Requires POSIX environment
* Does not support Windows without adaptation
* External scheduler required for heartbeat timing

---

## Testing Strategy

Typical tests include:

* Killing client manually → watchdog respawns
* Killing watchdog → client respawns
* Stress testing rapid termination cycles
* Verifying semaphore cleanup
* Validating no zombie processes remain

---

## Security Considerations

* Ensure signal sources are trusted.
* Validate PID handling.
* Avoid race conditions during respawn.
* Clean semaphore names to avoid leakage.

---

## Use Cases

* High-availability services
* Embedded systems supervision
* Critical daemon protection
* Educational systems programming exercises
* Process fault-tolerance demonstration
