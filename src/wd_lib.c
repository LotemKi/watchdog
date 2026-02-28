/*************************
 Exercise: Watch Dog
 Date: 05/10/25
 Developer: Lotem Kitaroo
 Reviewer: Ben Dabush
 Status: Approved
*************************/

#define _POSIX_C_SOURCE (200809L)

#include <signal.h> /* SIGUSR1 */
#include <stdatomic.h> /* sig_atomic_t */
#include <unistd.h> /* getpid */
#include <stdlib.h> /* malloc */
#include <stdio.h>   /* snprintf */
#include <sys/wait.h> /* waitpid */
#include <semaphore.h> /* sem_t */
#include <fcntl.h> /* O_CREAT */
#include <string.h> /* O_CREAT */

#include "wd_lib.h" /* wd_context_t */
#include "uid.h" /* UIDbadUID */

static wd_context_t* g_context = { 0 };
volatile sig_atomic_t g_is_stopped = 0;

static void Sigusr1Handler(int sig, siginfo_t* info, void* ucontext);
static ssize_t PingTask(void *op_param);
static ssize_t ToleranceCheckTask(void *op_param);
static void CleanUpDoNothing(void* op_param);
static int Resuscitate(wd_t* sched);
static ssize_t IsStoppedTask(void* op_param);
static int SyncCliententWD(wd_t* sched);

wd_t* WDLibCreation(size_t tolerance, size_t interval_sec, char** argv, int argc, pid_t peer_pid, int is_wd)
{
    wd_t* sched = NULL;
    ilrd_uid_t uid_ping_task = {0};
    ilrd_uid_t uid_tolerance_task = {0};
    ilrd_uid_t uid_stopped_task = {0};

    sched = SchedCreate();
    if (!sched)
    {
        return NULL;
    }

    g_context = WDLibCotextSetup(peer_pid, interval_sec, tolerance, argv, argc, is_wd);
    if (!g_context)
    {
        SchedDestroy(sched);
        return NULL;
    }

    uid_ping_task = SchedAdd(sched, PingTask, NULL, g_context->interval, CleanUpDoNothing, NULL);
    uid_tolerance_task = SchedAdd(sched, ToleranceCheckTask, sched, g_context->interval, CleanUpDoNothing, NULL);
    uid_stopped_task = SchedAdd(sched, IsStoppedTask, sched, g_context->interval, CleanUpDoNothing, NULL);

    if(UIDIsSame(UIDBadUID, uid_ping_task) || UIDIsSame(UIDBadUID, uid_tolerance_task) || UIDIsSame(UIDBadUID, uid_stopped_task))
    {
        SchedDestroy(sched);
        free(g_context);
        return NULL;   
    }
   
    return sched;
}

wd_context_t* WDLibCotextSetup(pid_t peer_pid, size_t interval, size_t tolerance, char** argv, int argc, int is_wd)
{
    struct sigaction sa_usr1 = { 0 };    
    wd_context_t* context = NULL;

    sa_usr1.sa_sigaction = Sigusr1Handler;
    sigemptyset(&sa_usr1.sa_mask);
    sa_usr1.sa_flags = 0;

    if (sigaction(SIGUSR1, &sa_usr1, NULL))
    {
        perror("sigaction SIGUSR1 failed");
        return NULL;
    }

    context = (wd_context_t*)malloc(sizeof(wd_context_t));
    if (!context)
    {
        return NULL;
    }

    context->peer_pid = peer_pid;
    context->interval = interval;
    context->tolerance = tolerance;
    context->argv = argv;
    context->argc = argc;
    context->is_wd = is_wd;

    return context;
}

char** WDlibBuildArgv(wd_context_t* context)
{
    size_t i = 0;
    char client_pid_str[STR_LEN] = {0};
    char interval_str[STR_LEN] = {0};
    char tolerance_str[STR_LEN] = {0};
    char** child_argv = NULL;

    child_argv = (char**)malloc((4 + context->argc + 2) * sizeof(char*));
    if (!child_argv)
    {
        perror("allocation failed for child_argv");
        return NULL;
    }

    snprintf(tolerance_str, sizeof(tolerance_str), "%ld", context->tolerance);
    snprintf(interval_str, sizeof(interval_str), "%ld", context->interval);
    snprintf(client_pid_str, sizeof(client_pid_str), "%d", getppid());

    child_argv[0] = (char*)malloc(strlen("wd") + 1);
    if (!child_argv[0])
    {
        perror("malloc failed for argv[0]");
        free(child_argv);
        return NULL;
    }

    child_argv[1] = (char*)malloc(strlen(client_pid_str) + 1);
    if (!child_argv[1])
    {
        perror("malloc failed for argv[1]");
        free(child_argv[0]);
        free(child_argv);
        return NULL;
    }

    child_argv[2] = (char*)malloc(strlen(interval_str) + 1);
    if (!child_argv[2])
    {
        perror("malloc failed for argv[2]");
        free(child_argv[1]);
        free(child_argv[0]);
        free(child_argv);
        return NULL;
    }

    child_argv[3] = (char*)malloc(strlen(tolerance_str) + 1);
    if (!child_argv[3])
    {
        perror("malloc failed for argv[3]");
        free(child_argv[2]);
        free(child_argv[1]);
        free(child_argv[0]);
        free(child_argv);
        return NULL;
    }

    strcpy(child_argv[0], "wd");
    strcpy(child_argv[1], client_pid_str);
    strcpy(child_argv[2], interval_str);
    strcpy(child_argv[3], tolerance_str);

    for (i = 0; i < (size_t)context->argc; ++i)
    {
        child_argv[4 + i] = context->argv[i];
    }

    child_argv[4 + context->argc] = NULL;

    return child_argv;
}

void FreeArgv(char** argv, int argc)
{
    size_t i = 0;

    if (argv == NULL)
    {
        return;
    }

    for (i = 0; i < (size_t)argc; ++i)
    {
        if (argv[i] != NULL)
        {
            free(argv[i]);
        }
    }

    free(g_context);

    free(argv);
}

int WDlibRunWD(wd_t* sched)
{
    return (0 == SchedRun(sched)) ? 0 : 1;
}

void WDlibDestroyWD(wd_t* sched)
{
    SchedDestroy(sched);
}

void WDLibSigusr2Handler(int sig, siginfo_t* info, void* ucontext)
{
    (void)sig;
    (void)info;
    (void)ucontext;
    
    atomic_store(&g_is_stopped, 1);
}

static void Sigusr1Handler(int sig, siginfo_t* info, void* ucontext)
{
    (void)sig;
    (void)info;
    (void)ucontext;

    if(g_context)
    {
        printf("Reset counter ⟲ peer PID: %d\n", getpid());
        atomic_store(&g_context->counter, 0);
    }
}

static ssize_t PingTask(void *op_param)
{
    (void)op_param;

    printf(" ✉ : %d signaled %d\n", (int)getpid(), (int)g_context->peer_pid);

    kill(g_context->peer_pid, SIGUSR1);
    atomic_fetch_add(&g_context->counter, 1);

    return (ssize_t)g_context->interval;
}

static ssize_t ToleranceCheckTask(void* op_param)
{
    wd_t* sched = (wd_t*)op_param;

    printf("Tolerance check: pid = %d, counter = %d\n", getpid() ,g_context->counter);

    if((size_t)atomic_load(&g_context->counter) > g_context->tolerance)
    {
        printf("Tolerance exceeded. Restarting peer (old pid=%d)\n Counter = %d > tolerance = %ld\n", (int)g_context->peer_pid, g_context->counter ,g_context->tolerance);
        kill(g_context->peer_pid, SIGKILL);

        if ((int)atomic_load(&g_is_stopped))
        {
            printf("WDStop called ▶ NOT resuscitating \n💫 Goodbye 💫\n");

            free(g_context);

            return 0;
        }

        if (Resuscitate(sched))
        {
            perror("Resuscitate failed");
            return -1;
        }
    }

    return (ssize_t)g_context->interval;
}

static void CleanUpDoNothing(void* op_param)
{
    (void)op_param;
}

static int Resuscitate(wd_t* sched)
{    
    char wd_pid_str[STR_LEN] = {0};

    atomic_store(&g_context->counter, 0);

    if (g_context->is_wd)
    {
        printf("Resuscitating user process with PID: %d\n", getpid());

        execvp(PATH_WD_TEST, g_context->argv);
        perror("execvp failed");
        _exit(1);
    }
    else
    {
        pid_t pid = 0;

        printf("Resuscitating watchdog process\n");
        
        pid = fork();
        if (pid < 0)
        {
            perror("fork failed");
            return 1;
        }
        else if (!pid)
        {
            char** new_argv = WDlibBuildArgv(g_context);
            if (!new_argv)
            {
                perror("malloc failed");
                _exit(1);
            }

            execvp(PATH_WD, new_argv);

            perror("execvp for watchdog process failed");
            FreeArgv(new_argv, 4 + g_context->argc + 2);
            _exit(1);
        }

        g_context->peer_pid = pid;
        snprintf(wd_pid_str, sizeof(wd_pid_str), "%d", pid);
        setenv("WD_PID", wd_pid_str, 1);
        write(STDOUT_FILENO, "Waiting for watchdog to be ready ◧\n", strlen("Waiting for watchdog to be ready ◧\n"));

        if (SyncCliententWD(sched))
        {
            perror("SyncCliententWD failed");
            return -1;
        }
    }

    return 0;
}

static int SyncCliententWD(wd_t* sched)
{
    sem_t* wd_ready_sem = NULL;
    sem_t* client_wd_ready_sem = NULL;
    int status = 0;

    wd_ready_sem = sem_open(SEM_WD, O_CREAT, 0600, 0);
    if(SEM_FAILED == wd_ready_sem)
    {
        perror("sem_open failed");
        SchedDestroy(sched);
        return -1;
    }

    client_wd_ready_sem = sem_open(SEM_WD_CLIENT, O_CREAT, 0600, 0);
    if(SEM_FAILED == client_wd_ready_sem)
    {
        perror("sem_open failed");
        sem_close(wd_ready_sem);
        sem_unlink(SEM_WD);
        SchedDestroy(sched);
        return -1;
    }

    SchedStop(sched);

    if (-1 == sem_wait(wd_ready_sem))
    {
        perror("sem_wait(wd_ready_sem) failed");
        status = 1;
    }

    if (-1 == sem_post(client_wd_ready_sem))
    {
        perror("sem_post(client_wd_ready_sem) failed");
        status = 1;
    }

    SchedRun(sched);
    
    sem_close(wd_ready_sem);
    sem_close(client_wd_ready_sem);

    return status;
}

static ssize_t IsStoppedTask(void* op_param)
{
    wd_t* sched = (wd_t*)op_param;

    printf(" ✉ : %d signaled %d\n", (int)getpid(), (int)g_context->peer_pid);
    
    if((int)atomic_load(&g_is_stopped))
    {
       SchedStop(sched);
       return -1;
    }

    return g_context->interval;
}
