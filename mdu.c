/*
 * Implementation of program mdu.c, the "du -s -l -B512" command.
 *
 * Author: Theo Hunesjö
 * Version information:
 *   2023-10-18: v1.0. First version.
 */

#include "mdu.h"
#include "queue.h"

struct ThreadData
{
	int thread_count;
	pthread_mutex_t mutex;
	pthread_cond_t cond;
	Queue *workQueue;
	long int *total_sizes;
	int active_threads;
	bool tasks_done;
	int *dir_ids;
	int exit_code;
};

struct Task
{
	char *path;
	long int filesize;
	int dir_id;
};

int main(int argc, char *argv[])
{
	// Default thread count is 1.
	int thread_count = 1;
	int opt;

	// Parse command-line options using getopt
	while ((opt = (getopt(argc, argv, "j:"))) != -1)
	{
		switch (opt)
		{
		case 'j':
			// Specify thread count.
			thread_count = atoi(optarg);
			break;
		default:
			// Invalid option provided, show usage and exit
			fprintf(stderr, "Usage: %s -j {number of threads} {file} [file ...]\n", argv[0]);
			exit(EXIT_FAILURE);
		}
	}

	// Get position of first path argument.
	int path_index = optind;
	int dir_count = argc - path_index;
	if (path_index == argc)
	{
		// The directory is "." if no path is provided."
		dir_count = 1;
	}

	ThreadData *thread_data = create_thread_data(thread_count, dir_count);
	// Check input arguments for paths.
	check_for_paths(thread_data, path_index, argc, argv);

	pthread_t threads[thread_count];
	// Create threads.
	create_threads(thread_count, threads, thread_data);
	// Wait for threads to finish.
	wait_for_threads(thread_count, threads);

	// Print the results of size calculation.
	print_results(argc, dir_count, argv, path_index, thread_data);
	// Clean up resources and exit with correct code.
	int exit_code = thread_data->exit_code;
	destroy_thread_data(thread_data);
	exit(exit_code);
}

/**
 * create_threads()- Function that creates threads.
 * @thread_count: Amount of threads.
 * @threads: Array of struct pthread_t.
 * @thread_data: Pointer to struct ThreadData.
 * Returns: void.
 */
void create_threads(const int thread_count, pthread_t threads[], ThreadData *thread_data)
{
	// Just create the threads. They will start processing the work queue
	for (int i = 0; i < thread_count; i++)
	{
		if (pthread_create(&threads[i], NULL, traverse, thread_data) != 0)
		{
			perror("pthread_create");
			exit(EXIT_FAILURE);
		}
	}
}

/**
 * wait_for_threads()- Function that waits for threads to finish.
 * @thread_count: Amount of threads.
 * @threads: Array of struct pthread_t.
 * Returns: void.
 */
void wait_for_threads(const int thread_count, pthread_t threads[])
{
	// Wait for all threads to finish, join them together.
	for (int i = 0; i < thread_count; i++)
	{
		if (pthread_join(threads[i], NULL) != 0)
		{
			perror("pthread_join");
			exit(EXIT_FAILURE);
		}
	}
}

/**
 * check_for_paths()- Function that checks the input for paths.
 * @thread_data: Pointer to ThreadData struct.
 * @path_index: Index of first path in argv.
 * @argc: Amount of arguments.
 * @argv: Array of char pointers to arguments.
 * Returns: void.
 */
void check_for_paths(ThreadData *thread_data, const int path_index, const int argc, char *argv[])
{
	// The directory is "." if no path is provided."
	if (path_index >= argc)
	{
		thread_data->dir_ids[0] = 0;
		thread_data->total_sizes[0] = 0;
		add_path_to_queue(".", thread_data, 0);
	}

	// Add all paths to the work queue.
	for (int i = path_index; i < argc; i++)
	{
		thread_data->dir_ids[i - path_index] = i - path_index;
		thread_data->total_sizes[i - path_index] = 0;
		add_path_to_queue(argv[i], thread_data, i - path_index);
	}
}

/**
 * traverse()- Function that traverses the file system and calculates the size of the files.
 * @arg: a void pointer of the ThreadData.
 * Returns: void pointer. (Thread exits)
 */
void *traverse(void *arg)
{
	ThreadData *data = (ThreadData *)arg;
	// Keep working as long as there's something in the queue
	while (true)
	{
		if (wait_for_work(data) == 1)
		{
			break;
		}
		Task *task = get_task_from_queue(data);
		// Check if the path exists and get information about the file.
		struct stat statbuf;
		if (lstat(task->path, &statbuf) == 0)
		{
			// Check if its a directory
			if (S_ISDIR(statbuf.st_mode))
			{
				// Path is a directory
				DIR *dir = opendir(task->path);
				if (dir == NULL)
				{
					read_unopenable_dir(data, task, statbuf);
					continue;
				}
				// Read the directory and add all subdirectories to the queue.
				read_dir(dir, task->path, data, task->dir_id);
				// Close directory and handle the size of the directory's metadata.
				closedir(dir);
				handle_file_size(task, data, statbuf);
			}
			else
			{
				// Path is not a directory.
				handle_file_size(task, data, statbuf);
			}
		}
		else
		{
			perror("lstat");
		}
	}
	pthread_exit(NULL);
}

/**
 * print_results()- Function that prints the sizes of every directory or file given to the program.
 * @argc: Integer of amount of arguments.
 * @dir_count: Amount of directories and or files.
 * @argv: Array of char pointers with all arguments.
 * @path_index: The index of first path in argv.
 * @thread_data: Pointer to a ThreadData struct.
 *
 * Returns: void.
 */
void print_results(int argc, int dir_count, char *argv[], int path_index, ThreadData *thread_data)
{
	if (argc - path_index == 0)
	{
		printf("%-7ld %s\n", thread_data->total_sizes[0], ".");
	}
	else
	{
		for (int i = 0; i < (dir_count); i++)
		{
			printf("%-7ld %s\n", thread_data->total_sizes[i], argv[i + path_index]);
		}
	}
}

/**
 * get_task_from_queue()- Function that returns a task from a queue.
 * @data: A ThreadData pointer.
 * Returns: Task pointer.
 */
Task *get_task_from_queue(ThreadData *data)
{
	// Get the next path from the queue
	data->active_threads++;
	Task *task = peek(data->workQueue);
	dequeue(data->workQueue);
	pthread_mutex_unlock(&data->mutex);
	return task;
}

/**
 * read_unopenable_dir()- Function reads the size of an unopenable directory.
 * @data: A ThreadData Pointer.
 * @statbuf: A struct stat that has info of the file.
 * Returns: void.
 */
void read_unopenable_dir(ThreadData *data, Task *task, struct stat statbuf)
{
	// Could not open directory, still get size of metadata.
	fprintf(stderr, "mdu: cannot read directory '%s':", task->path);
	perror("");
	pthread_mutex_lock(&data->mutex);
	data->exit_code = 1;
	pthread_mutex_unlock(&data->mutex);
	handle_file_size(task, data, statbuf);
}

/**
 * wait_for_work()- Acts as a barrier for the threads.
 * @data: a ThreadData pointer to the threads thread data.
 * Returns: 0 if thread is to work, 1 if there's no work.
 */
int wait_for_work(ThreadData *data)
{
	pthread_mutex_lock(&data->mutex);
	while (isQueueEmpty(data->workQueue))
	{
		if (data->tasks_done)
		{
			pthread_mutex_unlock(&data->mutex);
			return 1;
		}
		if (data->active_threads == 0)
		{
			// Program finished, make all threads exit.
			data->tasks_done = true;
			pthread_cond_broadcast(&data->cond);
			pthread_mutex_unlock(&data->mutex);
			return 1;
		}
		else
		{
			pthread_cond_wait(&data->cond, &data->mutex);
		}
	}
	return 0;
}

/**
 * handle_file_size()- Calculates the filesize and frees the task memory.
 * @task: a Task pointer to the task to complete.
 * @data: a ThreadData pointer to the threads thread data.
 * Returns: void.
 */
void handle_file_size(Task *task, ThreadData *data, struct stat statbuf)
{
	pthread_mutex_lock(&data->mutex);
	data->total_sizes[task->dir_id] += statbuf.st_blocks;
	data->active_threads--;
	// Free the task memory.
	free(task->path);
	free(task);
	pthread_mutex_unlock(&data->mutex);
}

/**
 * read_dir()- Reads the entries in a directory.
 * @dir: a DIR pointer to the directory.
 * @path: a char pointer to the path of the directory.
 * @data: a ThreadData pointer to the threads thread data.
 * @dir_id: an int to the id of the directory.
 * Returns: 0.
 */
void read_dir(DIR *dir, char *path, ThreadData *data, const int dir_id)
{
	struct dirent *entry;
	while ((entry = readdir(dir)) != NULL)
	{
		// Skip . and ..
		if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
		{
			continue;
		}
		// Create a new path to add to the queue.
		char full_path[strlen(path) + strlen(entry->d_name) + 2];
		snprintf(full_path, sizeof(full_path), "%s/%s", path, entry->d_name);
		struct stat entry_stat;
		if (lstat(full_path, &entry_stat) == 0)
		{
			if (S_ISDIR(entry_stat.st_mode))
			{
				// Entry is a directory, add to queue.
				add_path_to_queue(full_path, data, dir_id);
			}
			else
			{
				// Entry is not a directory, read size right away.
				pthread_mutex_lock(&data->mutex);
				data->total_sizes[dir_id] += entry_stat.st_blocks;
				pthread_mutex_unlock(&data->mutex);
			}
		}
	}
}

/**
 * create_thread_data()- Creates ThreadData.
 * @thread_count: an int to the number of threads.
 * @dir_count: an int to the number of directories.
 * Returns: ThreadData pointer to the newly created ThreadData.
 */
ThreadData *create_thread_data(const int thread_count, const int dir_count)
{
	ThreadData *data = malloc(sizeof(ThreadData));
	if (data == NULL)
	{
		perror("malloc error");
		exit(EXIT_FAILURE);
	}
	data->workQueue = createQueue();
	data->dir_ids = malloc(sizeof(int) * dir_count);
	if (data->dir_ids == NULL)
	{
		perror("malloc error");
		exit(EXIT_FAILURE);
	}
	data->total_sizes = malloc(sizeof(long int) * dir_count);
	if (data->total_sizes == NULL)
	{
		perror("malloc error");
		exit(EXIT_FAILURE);
	}
	data->active_threads = 0;
	data->thread_count = thread_count;
	data->tasks_done = false;
	data->exit_code = 0;
	pthread_cond_init(&data->cond, NULL);
	pthread_mutex_init(&data->mutex, NULL);
	return data;
}

/**
 * destroy_thread_data()- Destroys ThreadData.
 * @data: a ThreadData pointer to the thread data.
 * Returns: void.
 */
void destroy_thread_data(ThreadData *data)
{
	if (data == NULL)
	{
		fprintf(stderr, "ThreadData is NULL in destroy_thread_data\n");
		return;
	}
	pthread_cond_destroy(&data->cond);
	pthread_mutex_destroy(&data->mutex);
	free(data->dir_ids);
	free(data->total_sizes);
	freeQueue(data->workQueue);
	free(data);
}

/**
 * add_path_to_queue()- Creates a task with a path and adds it to the queue.
 * @path: a char pointer to the path to add.
 * @data: a ThreadData pointer to the threads thread data.
 * @dir_id: an int to the id of the directory.
 * Returns: void.
 */
void add_path_to_queue(const char *path, ThreadData *data, const int dir_id)
{
	struct stat statbuf;
	if (lstat(path, &statbuf) == 0)
	{
		pthread_mutex_lock(&data->mutex);
		// Allocate memory for a new task.
		Task *task = malloc(sizeof(Task));
		if (task == NULL)
		{
			perror("malloc error");
			exit(EXIT_FAILURE);
		}
		task->path = strdup(path);
		if (task->path == NULL)
		{
			perror("malloc error");
			exit(EXIT_FAILURE);
		}
		task->dir_id = dir_id;
		// Add the task to the queue, signal the threads that there's work to do.
		enqueue(data->workQueue, task);
		pthread_cond_signal(&data->cond);
		pthread_mutex_unlock(&data->mutex);
	}
	else
	{
		perror("lstat");
	}
}