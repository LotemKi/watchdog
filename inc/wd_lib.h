/*************************
 Exercise: Watch Dog
 Date: 05/10/25
 Developer: Lotem Kitaroo
 Reviewer: Ben Dabush
 Status: Approved
*************************/

#ifndef __ILRD_WD_LIB_H__
#define __ILRD_WD_LIB_H__

#include <stddef.h> /* size_t */
#include <sys/types.h>  /* pid_t */

#include "sched.h"  /* sched_t */

#define PATH_WD_TEST ("../bin/debug/wd_test")
#define PATH_WD ("../bin/debug/wd")
#define MIN_ARG (4)
#define BASE_DEC (10)
#define STR_LEN (32)
#define SEM_WD ("/wd_ready_sem")
#define SEM_WD_CLIENT ("/client_wd_ready_sem")

typedef struct wd_context
{
    pid_t peer_pid;
    size_t interval;
    size_t tolerance;
    volatile sig_atomic_t counter;
    char** argv;
    int argc;
    int is_wd;
} wd_context_t;

typedef sched_t wd_t;

extern volatile sig_atomic_t g_is_stopped; 

/**
 * Creates a watchdog scheduler instance.
 *
 * Initializes and configures a scheduler for monitoring the peer process.
 *
 * Param tolerance    Number of missed signals tolerated before restart.
 *       interval_sec Time interval (in seconds) between signals.
 *       argv         Argument vector used to restart the process if needed.
 *       argc         Argument count for argv.
 *       peer_pid     PID of the process to monitor.
 *       is_wd        1 if called from watchdog process, 0 if from client.
 *
 * Return Pointer to the initialized wd_t type (scheduler instance), or NULL on failure.
 */
wd_t* WDLibCreation(size_t tolerance, size_t interval_sec, char** argv, int argc, pid_t peer_pid, int is_wd);

/**
 * Allocates and sets up a watchdog context.
 *
 * Prepares a wd_context_t structure with the provided parameters.
 *
 * Param peer_pid     PID of the process to monitor.
 *       interval     Time interval between heartbeats.
 *       tolerance    Allowed number of missed signals before restart.
 *       argv         Arguments for restarting the monitored process.
 *       argc         Number of arguments in argv.
 *       is_wd        1 if called from watchdog process, 0 if from client.
 *
 * Return Pointer to an allocated wd_context_t structure, or NULL on failure.
 */
wd_context_t* WDLibCotextSetup(pid_t peer_pid, size_t interval, size_t tolerance, char** argv, int argc, int is_wd);

/**
 * Builds a duplicated argv array for process restart.
 *
 * Creates a deep copy of argv so the watchdog can respawn the process
 * independently of the original arguments.
 *
 * Param context  Pointer to the watchdog context.
 *
 * Return Newly allocated argv array, or NULL on failure.
 */
char** WDlibBuildArgv(wd_context_t* context);


/**
 * Frees an argv array allocated by WDlibBuildArgv.
 *
 * Param argv   Argument array to free.
 *       argc   Number of elements in argv.
 */
void FreeArgv(char** argv, int argc);

/**
 * Starts execution of the watchdog scheduler.
 *
 * Runs the watchdog’s scheduler loop, sending periodic signals and monitoring
 * the peer process.
 *
 * Param sched  Pointer to the watchdog scheduler instance.
 *
 * Return 0 on success, non-zero on failure.
 */
int WDlibRunWD(wd_t* sched);

/**
 * Destroys a watchdog scheduler instance.
 *
 * Cleans up resources associated with the scheduler.
 *
 * Param sched  Pointer to the watchdog scheduler instance.
 */
void WDlibDestroyWD(wd_t* sched);

/**
 * Handles SIGUSR2 signal to stop monitoring.
 * Sets the global flag `g_is_stopped` to 1,
 * signaling the watchdog/client loop to exit.
 *
 * Parameters:
 *  sig, info, ucontext - Unused.
 **/
void WDLibSigusr2Handler(int sig, siginfo_t* info, void* ucontext);

#endif /* __ILRD_WD_LIB_H__ */  