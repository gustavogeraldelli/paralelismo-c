#include <unistd.h>
#include <stdio.h> 
#include <pthread.h> 
#include <stdlib.h> 
#include <limits.h> 

#define N_THREADS 8
#define SAMPLES 2<<26


// _Atomic total = 0;
// __atomic_fetch_add(&total, parcial, __ATOMIC_SEQ_CST);

long int _amostras;
int _num_threads;
unsigned short _seed[3];
long* _partial_hits;

void* calcula(void* arg) {
    double x, y;
    long id = (long)arg;
    
    //long int qtd = *(long int*)arg;
    _seed[0] = 0.5; _seed[1] = 0.5; _seed[2] = (unsigned short)time(NULL);
    long local_hits = 0;
    //long* t_hits = (long*)malloc(sizeof(long));
    //*t_hits = 0;

    for (long i = 0; i < _amostras/_num_threads; i++) {
        x = erand48(_seed);
        y = erand48(_seed);
        if (x*x + y*y <= 1.0)
            local_hits++;
        //(*t_hits)++;
    }
    _partial_hits[id] = local_hits;
    pthread_exit(NULL);
    //pthread_exit(t_hits);
}


int main(int argc, char** argv) {
    int status;
    long hits = 0;

    double pi;

    _num_threads = N_THREADS;
    pthread_t *threads;
    
    if (argc > 1)
        _amostras = atol(argv[1]);
    else
        _amostras = SAMPLES;

    if (argc > 2) {
        _num_threads = atoi(argv[2]);
        if( _num_threads <= 0) {
            printf("Número de threads inválido...\n");
            return(EXIT_FAILURE);
        }
    }

    threads = (pthread_t*)malloc(_num_threads * sizeof(pthread_t));
    _partial_hits = (long*)malloc(_num_threads * sizeof(long));
    
    //long int op = 2;
    //long int qtd = _amostras / _num_threads;
	
    // long takes 64 bits like int*
    for (long i = 0; i < _num_threads; i++) {
        //status = pthread_create(&threads[i], NULL, calcula, (void*)op);
        status = pthread_create(&threads[i], NULL, calcula, (void*)i);
        if (status) {
            printf("Falha na criacao da thread %ld\n", i);
            return (EXIT_FAILURE);
        }
    }

    //long* retval;
    for (int i = 0; i < _num_threads; i++) {
        // join recebendo a soma parcial de cada thread
        //status = pthread_join(threads[i], (void**)&retval);
        status = pthread_join(threads[i], NULL);
        if (!status) {
            //printf("Thread %d retornou com %ld hits\n", i, *retval);
            //hits += *retval;
            //free(retval);
            printf("Thread %d retornou com %ld hits\n", i, _partial_hits[i]);
            hits += _partial_hits[i];
        }
        else {
            printf("Erro em pthread_join (%d)\n", status);
        }
    }

    printf("Total de hits: %ld\n", hits);
    printf("Total de amostras: %ld\n", _amostras);
    //if (op == 1) _amostras *= _num_threads;

 	pi = (double) (4 * (double)((double)hits / (double)_amostras));
    printf("Pi: %.16f\n", pi);

    free(_partial_hits);
    free(threads);
    
    return 0;
}