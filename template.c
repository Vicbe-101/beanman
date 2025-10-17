#include <pthread.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h> // Required for intptr_t

#define MAX 10240
#define NUM_THREADS 10

// --- Global Variables ---
int n1, n2;
char *s1, *s2;
int totalNum = 0;
pthread_mutex_t mutex; // The lock for protecting totalNum

// Reads the two strings from "strings.txt"
int readf(FILE *fp) {
    if ((fp = fopen("strings.txt", "r")) == NULL) {
        printf("ERROR: can't open string.txt!\n");
        return 0;
    }
    s1 = (char *)malloc(sizeof(char) * MAX);
    if (s1 == NULL) {
        printf("ERROR: Out of memory!\n");
        return -1;
    }
    s2 = (char *)malloc(sizeof(char) * MAX);
    if (s2 == NULL) {
        printf("ERROR: Out of memory\n");
        return -1;
    }

    // Read s1 and s2 from the file
    s1 = fgets(s1, MAX, fp);
    s2 = fgets(s2, MAX, fp);
    n1 = strlen(s1);
    n2 = strlen(s2) - 1; // Subtract 1 to ignore the newline character

    if (s1 == NULL || s2 == NULL || n1 < n2) {
        return -1;
    }
    fclose(fp); // Good practice to close the file once done
    return 0;
}

// --- The function each thread will execute ---
void *calSubStringThread(void *threadid) {
    long tid = (intptr_t)threadid; // Safely cast the thread ID

    // 1. Calculate the workload for this thread
    int chunk_size = n1 / NUM_THREADS;
    int start_index = tid * chunk_size;
    // Each thread searches its chunk plus an overlap to catch edge cases
    int end_index = start_index + chunk_size + n2 - 1;

    // Make sure the last thread doesn't search past the end of the string
    if (tid == NUM_THREADS - 1) {
        end_index = n1 - n2 + 1;
    }

    int local_count = 0; // Each thread has its own private counter
    int i, j, k, match_counter;

    // 2. Search for substrings within the assigned chunk
    for (i = start_index; i < end_index; i++) {
        match_counter = 0;
        for (j = i, k = 0; k < n2; j++, k++) {
            if (*(s1 + j) != *(s2 + k)) {
                break; // Mismatch
            } else {
                match_counter++;
            }
        }
        if (match_counter == n2) {
            local_count++; // Found a match!
        }
    }

    printf("This is thread %ld, find num of is: %d\n", tid, local_count);

    // 3. Lock the mutex, update the global total, and unlock
    pthread_mutex_lock(&mutex);
    totalNum += local_count;
    pthread_mutex_unlock(&mutex);

    pthread_exit(NULL); // Terminate the thread
}

// --- The main program driver ---
int main(int argc, char *argv[]) {
    pthread_t threads[NUM_THREADS];
    int rc;
    long t;
    FILE *fp = NULL;

    readf(fp);

    // Initialize the mutex before creating threads
    pthread_mutex_init(&mutex, NULL);

    // Create the threads
    for (t = 0; t < NUM_THREADS; t++) {
        rc = pthread_create(&threads[t], NULL, calSubStringThread, (void *)t);
        if (rc) {
            printf("ERROR; return code from pthread_create() is %d\n", rc);
            exit(-1);
        }
    }

    // Wait for all threads to complete their work
    for (t = 0; t < NUM_THREADS; t++) {
        pthread_join(threads[t], NULL);
    }

    // Clean up
    pthread_mutex_destroy(&mutex);
    free(s1);
    free(s2);

    // Print the final result
    printf("The number of substrings is: %d\n", totalNum);

    return 0; // Use 0 for successful exit
}
