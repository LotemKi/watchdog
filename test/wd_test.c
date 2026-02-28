/*************************
 Exercise: Watch Dog
 Date: 05/10/25
 Developer: Lotem Kitaroo
 Reviewer: Ben Dabush
 Status: Approved
*************************/

#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <unistd.h>
#include <string.h>

#include "wd_client.h"

#define COLOR_RESET "\033[0m"
#define COLOR_GREEN "\033[1;32m"
#define COLOR_RED "\033[1;31m"

static void PrintValidity(wd_status_e result, wd_status_e expected, const char* test_name);
static void SafeSleep(unsigned int sec);
static void TestPingPong(int argc, char* argv[]);

int main(int argc, char* argv[])
{
    printf("User process PID: %d\n", getpid());

    TestPingPong(argc, argv);

    printf("\nAll tests finished.\n");
    return 0;
}

static void PrintValidity(wd_status_e result, wd_status_e expected, const char* test_name)
{
    if (result == expected)
    {
        printf(COLOR_GREEN "GOOD" COLOR_RESET " for: %s\n", test_name);
    }
    else
    {
        printf(COLOR_RED "BAD" COLOR_RESET " for: %s (expected %d, got %d)\n",
               test_name, expected, result);
    }
}

static void SafeSleep(unsigned int sec)
{
    unsigned int remaining = sec;
    while (remaining > 0)
    {
        remaining = sleep(remaining);
    }
}

static void TestPingPong(int argc, char* argv[])
{
    wd_status_e status = WD_SUCCESS;

    printf("\nTestPingPong\n");
    printf("------------\n");

    status = WDStart(10, 1, argc, (const char**)argv);
    PrintValidity(status, WD_SUCCESS, "WDStart ping-pong");

    printf("Observe 10 seconds of ping-pong...\n");
    SafeSleep(50);

    status = WDStop();
    PrintValidity(status, WD_SUCCESS, "WDStop ping-pong");
}
