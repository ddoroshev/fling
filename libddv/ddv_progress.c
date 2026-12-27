#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "ddv_progress.h"

#define BARS "########################################"
#define PROGRESS_BAR_WIDTH  40
#define FMT_BUF_SIZE 32

#define SIZE_KB  1024
#define SIZE_MB (1024*1024)
#define SIZE_GB (1024*1024*1024)

static bool g_progressBarActive;

static struct timespec g_startTime = {0};
static struct timespec g_lastUpdate = {0};

static void HumanReadableSize(char *buf, usize bytes);
static void CalculateSpeed(char *buf, usize bytes, double elapsed);
static void CalculateETA(char *buf, double totalElapsed, int percentage);
static double GetElapsedTime(struct timespec start, struct timespec end);
static void PrintProgress(usize sent, usize total);

void DDV_ProgressBarStart(void)
{
    clock_gettime(CLOCK_MONOTONIC, &g_startTime);
    g_lastUpdate = g_startTime;
    g_progressBarActive = true;
}

void DDV_ProgressBarUpdate(usize current, usize total)
{
    if (g_progressBarActive) {
        PrintProgress(current, total);
    }
}

void DDV_ProgressBarStop(usize total)
{
    double elapsed;
    struct timespec endTime;
    char speedStr[FMT_BUF_SIZE];

    if (!g_progressBarActive) {
        return;
    }

    /* Print the progress bar with "100%" */
    PrintProgress(total, total);

    /* Print final stats */
    clock_gettime(CLOCK_MONOTONIC, &endTime);
    elapsed = GetElapsedTime(g_startTime, endTime);

    CalculateSpeed(speedStr, total, elapsed);

    printf("\nDone in %.2f seconds (%s avg)\n", elapsed, speedStr);

    g_progressBarActive = false;
}

void DDV_ProgressBarCancel(void)
{
    if (g_progressBarActive) {
        printf("\n");
        g_progressBarActive = false;
    }
}

static void HumanReadableSize(char *buf, usize bytes)
{
    if (bytes >= SIZE_GB) {
        snprintf(buf, FMT_BUF_SIZE, "%.2f GB", (double)bytes / SIZE_GB);
    } else if (bytes >= SIZE_MB) {
        snprintf(buf, FMT_BUF_SIZE, "%.2f MB", (double)bytes / SIZE_MB);
    } else if (bytes >= SIZE_KB) {
        snprintf(buf, FMT_BUF_SIZE, "%.2f KB", (double)bytes / SIZE_KB);
    } else {
        snprintf(buf, FMT_BUF_SIZE, "%zu bytes", bytes);
    }
}

static void CalculateSpeed(char *buf, usize bytes, double elapsed)
{
    double speed = 0.0;
    if (elapsed > 0) {
        speed = (double)bytes / elapsed;
    }
    HumanReadableSize(buf, (usize)speed);
    strcat(buf, "/s");
}

static double GetElapsedTime(struct timespec start, struct timespec end)
{
    return (double)(end.tv_sec - start.tv_sec) + (double)(end.tv_nsec - start.tv_nsec) / 1e9;
}

static void CalculateETA(char *buf, double totalElapsed, int percentage)
{
    double eta;

    if (percentage > 0) {
        eta = (totalElapsed / percentage) * (100 - percentage);
        snprintf(buf, FMT_BUF_SIZE, " - ETA: %.1f s", eta);
    } else {
        buf[0] = '\0';
    }
}

static void PrintProgress(usize sent, usize total)
{
    struct timespec now = {0, 0};
    double elapsed, totalElapsed;
    bool done;
    int percentage, bars;
    char sentStr[FMT_BUF_SIZE];
    char totalStr[FMT_BUF_SIZE];
    char speedStr[FMT_BUF_SIZE];
    char etaStr[FMT_BUF_SIZE] = "";

    done = total == 0 || sent >= total;
    clock_gettime(CLOCK_MONOTONIC, &now);

    elapsed = GetElapsedTime(g_lastUpdate, now);
    if (!done && elapsed < 0.2) {
        return;
    }
    g_lastUpdate = now;

    totalElapsed = GetElapsedTime(g_startTime, now);
    percentage = done ? 100 : (int)((sent * 100) / total);
    bars = (percentage * PROGRESS_BAR_WIDTH) / 100;

    HumanReadableSize(sentStr, sent);
    HumanReadableSize(totalStr, total);
    CalculateSpeed(speedStr, sent, totalElapsed);

    if (percentage > 0 && percentage < 100) {
        CalculateETA(etaStr, totalElapsed, percentage);
    }

    printf("\r\033[K[%.*s%*s] %d%%", bars, BARS, PROGRESS_BAR_WIDTH - bars, "", percentage);
    printf(" (%s / %s) %s %s", sentStr, totalStr, speedStr, etaStr);
    fflush(stdout);
}
