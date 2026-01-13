#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>
#include <stdbool.h>
#include <signal.h>
#include <unistd.h>
#include <string.h>


#define ERR(source) (perror(source), fprintf(stderr, "%s:%d\n", __FILE__, __LINE__), exit(EXIT_FAILURE))

struct Worker{
    char** strings;
    int n;
    bool quit;
    int curr_index;
    pthread_mutex_t mutex;
};
void remove_element(struct Worker *data, int index)
{
    free(data->strings[index]); 
    int i;
    for(i = index; i < data->n - 1; i++) data->strings[i] = data->strings[i + 1];
    data->n--;
}

void* worker_function(void* arg){
    struct Worker* data = (struct Worker*)arg;
    if (data == NULL) 
        ERR("thread arg is NULL"); 

    while(data->quit == false){
        sleep(5);
        pthread_mutex_lock(&data->mutex);
        if(data->curr_index >= data->n){
            printf("all string  changed  places\n");
            pthread_mutex_unlock(&data->mutex);
            break;
        }
        int myindex = data->curr_index;
        data->curr_index++;

        char* string = data->strings[myindex];
        char* new_string = malloc(strlen(string) + 1 );
        int len = strlen(string);
        for (int i = len - 1, k = 0; i >= 0; i--, k++) {
            new_string[k] = string[i];
        }
        new_string[len] = '\0';
        free(data->strings[myindex]);
        data->strings[myindex] = new_string;
        pthread_mutex_unlock(&data->mutex); 
        for(int  i = 0 ; i < data->n ; i++)
            printf("string[%d]: %s\n", i, data->strings[i]);
    }
    return NULL;
}

void* sygnal_woker(void* arg){
    struct Worker* data = (struct Worker*)arg;
    if (data == NULL) 
        ERR("thread arg is NULL"); 

    sigset_t signals;
    sigemptyset(&signals);
    sigaddset(&signals, SIGINT);
    sigaddset(&signals, SIGQUIT);


    while(data->quit == false){
        int sig;
        sigwait(&signals, &sig);
        if(sig == SIGINT){
            pthread_mutex_lock(&data->mutex);
            if(data->n > 0){
                unsigned int seed = (unsigned int)time(NULL) ^ (unsigned int)pthread_self() ^ (unsigned int)rand();
                int index = rand_r(&seed) % data->n;
                printf("Removing element at index %d (total: %d)\n", index, data->n -1);
                remove_element(data,index);
                data->curr_index = 0;
            }
            pthread_mutex_unlock(&data->mutex);
        }
        else if(sig == SIGQUIT){
            pthread_mutex_lock(&data->mutex);
            data->quit = true;
            pthread_mutex_unlock(&data->mutex);

        }
    }
    return NULL;
}

void usage(){
    printf("n - number of  strings");
    printf("(2-n+1) - strings");
    printf("(n+2) - number  of  working  threads");
    exit(EXIT_FAILURE);
}

int main(int argc, char* argv[]){
    if(argc < 3)usage();

    int n = atoi(argv[1]);

    if(argc < (3 + n))usage();

    int k = atoi(argv[n+2]);

    char** strings = malloc(n * sizeof(char*)); 
    for (int i = 0; i < n; i++)
    {
        strings[i] = strdup(argv[i+2]);
    }

    struct Worker worker;

    pthread_t threads[k];
    pthread_t sygnal_thread;

    if(pthread_mutex_init(&worker.mutex, NULL) != 0)
        ERR("Couldn't initialize  mutex");

    sigset_t signals;
    sigemptyset(&signals);
    sigaddset(&signals,SIGINT);
    sigaddset(&signals, SIGQUIT);
    pthread_sigmask(SIG_BLOCK, &signals, NULL);

    worker.quit = false;
    worker.n = n;
    worker.curr_index = 0;
    worker.strings = strings;

    for (int i = 0; i < k; i++)
    {
        pthread_create(&threads[i], NULL, worker_function, &worker);
    }
    pthread_create(&sygnal_thread, NULL, sygnal_woker, &worker);
    
    //check if  working 
    for (int i = 0; i < n; i++)
    {
        printf("string(%d): %s\n", i, strings[i]);
    }
    
    while(1){
        pthread_mutex_lock(&worker.mutex);
        if(worker.quit == true){
            pthread_mutex_unlock(&worker.mutex);
            for(int i = 0 ; i < k ; i ++){
                pthread_join(threads[i], NULL);
            }
            pthread_join(sygnal_thread, NULL);
            
            for (int i = 0; i < worker.n; i++)
            {
                free(worker.strings[i]);
            }
            free(worker.strings);

            if(pthread_mutex_destroy(&worker.mutex) != 0) 
                ERR("Couldn't destroy the  mutex");
            
            break;
        }
        pthread_mutex_unlock(&worker.mutex);
    }
      
}