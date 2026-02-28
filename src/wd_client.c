/*************************
 Exercise: Watch Dog
 Date: 05/10/25
 Developer: Lotem Kitaroo
 Reviewer: Ben Dabush
 Status: Approved
*************************/

#define _POSIX_C_SOURCE (200809L)

#include <stdio.h> /* perror */
#include <stdlib.h> /* malloc */
#include <assert.h> /* assert */
#include <unistd.h> /* _exit */
#include <signal.h> /* SIGTERM */
#include <sys/wait.h> /* waitpid */
#include <pthread.h> /* thread_create */
#include <semaphore.h> /* sem_t */
#include <string.h> /* strlen */
#include <fcntl.h> /* O_CREAT */
#include <stdatomic.h>  /* atomic_store */

#include "wd_lib.h" /* WDLibPingPongSetup */
#include "wd_client.h" /* WDStart */

static void* ThreadHandler(void* arg);
static wd_status_e CreateWDProcess(wd_context_t* args);

pid_t g_wd_pid = 0;

wd_status_e WDStart(size_t tolerance, size_t interval, int argc, const char** argv)
{
    pthread_t thread = 0;
    int ret = 0;
    wd_context_t* arg = NULL;
    void* thread_ret = NULL;
    char thread_id_str[STR_LEN] = {0};

    assert(tolerance > 0);

    arg = WDLibCotextSetup(0, interval, tolerance, (char**)argv, argc, 0);
    if (!arg)
    {
        return WD_FAIL;
    }

    ret = pthread_create(&thread, NULL, ThreadHandler, arg);
    if (ret)
    {
        free(arg);
        return WD_FAIL;
    }

    if (thread_ret)
    {
        free(arg);
        return WD_FAIL;        
    }

    snprintf(thread_id_str, sizeof(thread_id_str), "%lu", (unsigned long)thread);
	if(setenv("THREAD_ID", thread_id_str, 1))
	{
        free(arg);
        return WD_FAIL;
    }

    return WD_SUCCESS;
}

wd_status_e WDStop(void)
{
    const char* msg = " ❌ STOP signal received ❌ \n";
    char* wd_pid_str = NULL;
    char* thread_id_str = NULL;
    pid_t wd_pid = 0;
    pthread_t thread_id = 0;

    write(STDOUT_FILENO, msg, strlen(msg));
    wd_pid_str = getenv("WD_PID");
    if(!wd_pid_str)
    {
        perror("getenv failed");
        return WD_FAIL;
    }

    thread_id_str = getenv("THREAD_ID");
	if (!thread_id_str)
	{
		perror("getenv failed");
        unsetenv("WD_PID");
		return WD_FAIL;		
	}

    wd_pid = (pid_t)(strtol(wd_pid_str, NULL, BASE_DEC));
    thread_id = (pthread_t)(strtol(thread_id_str, NULL, BASE_DEC));
    unsetenv("WD_PID");
	unsetenv("THREAD_ID");

    if (wd_pid > 0)
    {
        atomic_store(&g_is_stopped, 1);
        if (kill(wd_pid, SIGUSR2))
        {
            perror("kill failed");
            return WD_FAIL;

        }

        if (pthread_join(thread_id, NULL))
        {
            perror("pthread_join failed");
            sem_unlink(SEM_WD);
            sem_unlink(SEM_WD_CLIENT);
            return WD_FAIL;
        }
    }

    sem_unlink(SEM_WD);
    sem_unlink(SEM_WD_CLIENT);

    return WD_SUCCESS;
}

static void* ThreadHandler(void* args)
{
    wd_t* wd = NULL;
    wd_context_t* arg = (wd_context_t*)args;
    sem_t* wd_ready_sem = NULL;
    sem_t* client_wd_ready_sem = NULL;

    if (WD_SUCCESS != CreateWDProcess(arg))
    {
        perror("WDCreation failed in user process");
        return (void*)WD_FAIL;
    }

    wd = WDLibCreation(arg->tolerance, arg->interval, (char**)arg->argv, arg->argc, g_wd_pid, 0);
    if (!wd)
    {
        WDlibDestroyWD(wd);
        return (void*)WD_FAIL;
    }

    wd_ready_sem = sem_open(SEM_WD, O_CREAT, 0600, 0);
    if(SEM_FAILED == wd_ready_sem)
    {
        perror("sem_open failed");
        free(arg);
        WDlibDestroyWD(wd);
        return NULL;
    }

    client_wd_ready_sem =  sem_open(SEM_WD_CLIENT, O_CREAT, 0600, 0);
    if (SEM_FAILED == client_wd_ready_sem)
    {
        perror("sem_open failed");
        free(arg);
        sem_close(wd_ready_sem);
        WDlibDestroyWD(wd);
        sem_unlink(SEM_WD);
        return (void*)WD_FAIL;
    }

    printf("CLIENT id: %d ---Waiting for watchdog to be ready... ---\n\n", getpid());

    sem_post(client_wd_ready_sem);
    sem_wait(wd_ready_sem);

    if (WDlibRunWD(wd))
    {
        return (void*)WD_FAIL;
    }

    free(arg);
    WDlibDestroyWD(wd);
    sem_close(wd_ready_sem);
    sem_close(client_wd_ready_sem);

    return (void*)WD_SUCCESS;
}

static wd_status_e CreateWDProcess(wd_context_t* args)
{
    pid_t pid = 0;
    char wd_pid_str[STR_LEN] = {0};

    pid = fork();

    if (pid < 0)
    {
        perror("fork failed");  
        return WD_FAIL;
    }
    else if (0 == pid)
    {
        char** child_argv = NULL;
        child_argv =  WDlibBuildArgv(args);
        if (!child_argv)
        {
            perror("malloc failed");
            _exit(1);
        }

        printf("creating WD process\n");

        execvp(PATH_WD, child_argv);

        perror("execvp failed");
        FreeArgv(child_argv, 4 + args->argc + 2);
        _exit(1);
    }

    g_wd_pid = pid;

    snprintf(wd_pid_str, sizeof(wd_pid_str), "%d", pid);
    if(setenv("WD_PID", wd_pid_str, 1))
	{
        perror("setenv 'WD_PID' failed in user process");
        return WD_FAIL;
    }

    return WD_SUCCESS;
}

