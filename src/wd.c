/*************************
 Exercise: Watch Dog
 Date: 05/10/25
 Developer: Lotem Kitaroo
 Reviewer: Ben Dabush
 Status: Approved
*************************/


#define _POSIX_C_SOURCE (200809L)

#include <stdio.h> /* stderr */
#include <unistd.h> /* STDOUT_FILENO */
#include <stdlib.h> /* atoi*/
#include <semaphore.h> /* sem_t */
#include <string.h> /* strlen */
#include <signal.h> /* sigaction */
#include <stdatomic.h>  /* atomic_store */
#include <fcntl.h> /* O_CREAT */

#include "wd_lib.h" /* WDLibPingPongSetup */
#include "wd_client.h" /* wd_status_e */

int main(int argc, char** argv)
{
    wd_status_e status = WD_SUCCESS;
    size_t tolerance = 0;
    size_t interval_sec = 0;
    pid_t peer_pid = 0;
    char** user_argv = NULL;
    int user_argc = 0;
    wd_t* wd = NULL;
    struct sigaction sa = {0};
    sem_t* client_wd_ready_sem = NULL;
    sem_t* wd_ready_sem = NULL;

    if (argc < MIN_ARG)
    {
        fprintf(stderr, "Usage: %s <tolerance> <interval_sec> <parent_pid> [args...]\n", argv[0]);
        return 1;
    }

    sa.sa_sigaction = WDLibSigusr2Handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    if(sigaction(SIGUSR2, &sa, NULL))
    {
        perror("sigaction sigusr2 failed");
        return 1;
    }

    peer_pid = (pid_t)(strtol(argv[1], NULL, BASE_DEC));
    interval_sec = (size_t)(strtol(argv[2], NULL, BASE_DEC));
    tolerance = (size_t)(strtol(argv[3], NULL, BASE_DEC));

    user_argv = argv + MIN_ARG;
    user_argc = argc - MIN_ARG;

    printf("Creating sched for WD\n");
    
    wd = WDLibCreation(tolerance, interval_sec, user_argv, user_argc, peer_pid, 1);
    if (!wd)
    {
        fprintf(stderr, "WDCreation failed\n");
        return 1;
    }

    wd_ready_sem = sem_open(SEM_WD, 0);
    if (SEM_FAILED == wd_ready_sem)
    {
        perror("sem_open failed");
        WDlibDestroyWD(wd);
        return 1;
    }

    client_wd_ready_sem = sem_open(SEM_WD_CLIENT, 0);
    if (SEM_FAILED == client_wd_ready_sem)
    {
        perror("sem_open failed");
        WDlibDestroyWD(wd);
        sem_close(wd_ready_sem);
        return 1;
    }

    printf("WD - post then wait id: %d\n", getpid());
    if (-1 == sem_post(wd_ready_sem))
    {
        WDlibDestroyWD(wd);
        sem_close(wd_ready_sem);
        sem_close(client_wd_ready_sem);
        return 1;
    }

    printf("WD - after post id: %d\n", getpid());
    if(sem_wait(client_wd_ready_sem))
    {
        perror("sem_wait failed in watchdog");
        WDlibDestroyWD(wd);
        sem_close(wd_ready_sem);
        sem_close(client_wd_ready_sem);
        return 1;
    }
    printf("WD - after wait id: %d\n", getpid());
    printf("WD - after wait id: %d\n", wd ? 1 : 0);

    status = WDlibRunWD(wd);

    WDlibDestroyWD(wd);
    sem_close(wd_ready_sem);
    sem_close(client_wd_ready_sem);

    return status;
}
