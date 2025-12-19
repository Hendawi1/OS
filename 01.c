#include <stdio.h>
#include <pthread.h>
#include <unistd.h>

pthread_cond_t cond1 = PTHREAD_COND_INITIALIZER; // condition
pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
int ready = 0; // status

void* producer(void* arg) // producer func
{
    while (1){
        pthread_mutex_lock(&lock);

        // event hasnt been done
        if (ready == 1){
            pthread_mutex_unlock(&lock);
            sleep(1);
            continue;
        }

        // creat event
        ready = 1;
        printf("provided\n");
        pthread_cond_signal(&cond1);
        pthread_mutex_unlock(&lock);
        sleep(1);
    }
    return NULL;
}


void* consumer(void* arg) // consumer
{
    while (1){
        pthread_mutex_lock(&lock);

        // jdat poka event vyipolnaetca
        while (ready == 0){
            pthread_cond_wait(&cond1, &lock);
            printf("awoke\n");
        }

        // consum
        ready = 0;
        printf("consumed\n");

        pthread_mutex_unlock(&lock);

        sleep(1);
    }
    return NULL;
}

int main(){
    pthread_t prod, cons;

    pthread_create(&prod, NULL, producer, NULL);
    pthread_create(&cons, NULL, consumer, NULL);

    pthread_join(prod, NULL);
    pthread_join(cons, NULL);

    return 0;
}
