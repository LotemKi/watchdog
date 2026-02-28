/*************************
 Exercise: Watch Dog
 Date: 05/10/25
 Developer: Lotem Kitaroo
 Reviewer: Ben Dabush
 Status: Approved
*************************/

#ifndef __ILRD_WD_CLIENT_H__
#define __ILRD_WD_CLIENT_H__

#include <stddef.h>     /* size_t */

typedef enum wd_status
{
    WD_SUCCESS,
    WD_FAIL
} wd_status_e;

/**
 * Start the Watchdog monitoring system.
 *
 * This function creates and initializes a watchdog process that monitors
 * the calling (client) process. The watchdog and the client will exchange
 * heartbeat signals at a fixed interval. If one process fails to respond
 * for `tolerance` intervals, the other process will attempt to revive it
 * using the provided argv arguments.
 *
 * Typical usage is from within the client’s `main()` function.
 *
 * param: tolerance Number of missed signals tolerated before a restart is attempted.
 *        interval  Time interval (in seconds) between heartbeat signals.
 *        argc      The argument count of the monitored client process.
 *        argv      The argument vector (argv) of the monitored client process.
 *
 * return WD_SUCCESS if the watchdog process is successfully started,
 *         WD_FAIL otherwise (e.g., fork/exec/semaphore error).
 */
wd_status_e WDStart(size_t tolerance, size_t interval, int argc, const char **argv);

/**
 * Stop the Watchdog monitoring system.
 *
 * Terminates the watchdog process that is monitoring the client.
 * This is done gracefully by sending a SIGUSR2 signal to the watchdog,
 * which causes it to stop its scheduler loop and exit cleanly.
 *
 * All semaphores and synchronization resources are released.
 *
 * return WD_SUCCESS if the watchdog was stopped successfully,
 *         WD_FAIL if an error occurred (e.g., watchdog not running).
 */
wd_status_e WDStop();

#endif /* __ILRD_WD_CLIENT_H__ */