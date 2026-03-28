#include <unistd.h>
#include <stdio.h> 
#include <pthread.h> 
#include <stdlib.h> 
#include <limits.h> 

#define N_THREADS 8
#define SAMPLES 2<<25

int main(int argc, char **argv) { 
	int  status;
	long amostras, fracao, parcial;
	long hits = 0;

	double pi;

	if (argc > 1)
		amostras = atoi(argv[1]);
	else
		amostras = SAMPLES;

	unsigned short seed[3];
	seed[0] = 0; seed[1] = (unsigned short)getpid(); seed[2] = (unsigned short)time(NULL);

	double x, y;
	
	#pragma omp parallel for private(x,y) reduction(+:hits) //num_threads(8)
	for (long i = 0; i < amostras; i++) {
		x = erand48(seed);
		y = erand48(seed);

		if (x*x + y*y <= 1.0)
			hits++;
	}	

	printf("hits: %ld\n",hits);
 	pi = (double) (4 * (double)((double)hits / (double)amostras));
	printf("Pi: %.16f\n",pi);

	return(0);
} 

