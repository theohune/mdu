/*
 * Header file to program mdu.c
 *
 * Author: Theo Hunesjö
 * Version information:
 *   2023-09-29: v1.0. First version.
 */
#ifndef MDU
#define MDU

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/wait.h>
#include <stdbool.h>
#include <getopt.h>
#include <pthread.h>
#include <dirent.h>
#include <semaphore.h>
#include "queue.h"

#define MAX_PATH_LENGTH 4096

typedef struct ThreadData ThreadData;
typedef struct Task Task;

void create_threads(const int thread_count, pthread_t threads[], ThreadData *thread_data);
void wait_for_threads(const int thread_count, pthread_t threads[]);
void check_for_paths(ThreadData *thread_data, const int path_index, const int argc, char *argv[]);
void print_results(int argc, int dir_count, char *argv[], int path_index, ThreadData *thread_data);
void read_unopenable_dir(ThreadData *data, Task *task, struct stat statbuf);
Task *get_task_from_queue(ThreadData *data);
void *traverse(void *arg);
void handle_file_size(Task *task, ThreadData *data, struct stat statbuf);
ThreadData *create_thread_data(const int thread_count, const int dir_count);
void destroy_thread_data(ThreadData *data);
void add_path_to_queue(const char *path, ThreadData *data, const int dir_id);
void read_dir(DIR *dir, char *path, ThreadData *data, const int dir_id);
int wait_for_work(ThreadData *data);

#endif