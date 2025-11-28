#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

#define MAX_QUEUE 8   // Maximum drinks in queue

int queueCount = 0;   // Shared queue counter

pthread_mutex_t lock;             // Mutex for protecting shared data
pthread_cond_t cond_not_full;     // Condition: queue has space
pthread_cond_t cond_not_empty;    // Condition: queue has items
pthread_mutex_t log_lock;         // Mutex for log file access

// ------------------------------
//      LOGGING FUNCTION
// ------------------------------
void write_log(const char *message) {
    pthread_mutex_lock(&log_lock);

    FILE *logFile = fopen("activity.log", "a");
    if (logFile != NULL) {
        // Add timestamp
        time_t now = time(NULL);
        struct tm *t = localtime(&now);

        fprintf(logFile, "[%02d:%02d:%02d] %s\n",
                t->tm_hour, t->tm_min, t->tm_sec, message);

        fclose(logFile);
    }

    pthread_mutex_unlock(&log_lock);
}

// ------------------------------
//      BARISTA THREAD
// ------------------------------
void* barista(void* arg) {
    while (1) {
        sleep(4); // Takes 4 seconds to prepare a drink

        pthread_mutex_lock(&lock);

        while (queueCount == MAX_QUEUE) {
            printf("[Barista] Queue full! Waiting...\n");
            write_log("Barista waiting (queue full)");
            pthread_cond_wait(&cond_not_full, &lock);
        }

        // Add drink
        queueCount++;
        char log_msg[100];
        sprintf(log_msg, "Barista prepared a drink -> Queue: %d", queueCount);

        printf("[Barista] Prepared a drink → Queue size: %d\n", queueCount);
        write_log(log_msg);

        // Signal waiter
        pthread_cond_signal(&cond_not_empty);

        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

// ------------------------------
//      WAITER THREAD
// ------------------------------
void* waiter(void* arg) {
    while (1) {
        sleep(3); // Takes 3 seconds to serve a drink

        pthread_mutex_lock(&lock);

        while (queueCount == 0) {
            printf("[Waiter] Queue empty! Waiting...\n");
            write_log("Waiter waiting (queue empty)");
            pthread_cond_wait(&cond_not_empty, &lock);
        }

        // Remove drink
        queueCount--;
        char log_msg[100];
        sprintf(log_msg, "Waiter served a drink <- Queue: %d", queueCount);

        printf("[Waiter] Served a drink ← Queue size: %d\n", queueCount);
        write_log(log_msg);

        // Signal barista
        pthread_cond_signal(&cond_not_full);

        pthread_mutex_unlock(&lock);
    }
    return NULL;
}

// ------------------------------
//              MAIN
// ------------------------------
int main() {
    pthread_t baristaThread, waiterThread;

    pthread_mutex_init(&lock, NULL);
    pthread_mutex_init(&log_lock, NULL);
    pthread_cond_init(&cond_not_full, NULL);
    pthread_cond_init(&cond_not_empty, NULL);

    // Clear previous log file
    FILE *logFile = fopen("activity.log", "w");
    if (logFile) {
        fprintf(logFile, "=== Barista/Waiter Simulation Log ===\n");
        fclose(logFile);
    }

    pthread_create(&baristaThread, NULL, barista, NULL);
    pthread_create(&waiterThread, NULL, waiter, NULL);

    pthread_join(baristaThread, NULL);
    pthread_join(waiterThread, NULL);

    pthread_mutex_destroy(&lock);
    pthread_mutex_destroy(&log_lock);
    pthread_cond_destroy(&cond_not_full);
    pthread_cond_destroy(&cond_not_empty);

    return 0;
}

