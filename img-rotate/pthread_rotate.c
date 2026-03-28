#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <math.h>
#include <pthread.h> 

#define WIDTH  512
#define HEIGHT 512
#define NTHREADS 8

typedef struct {
    int id;
    int linha_ini;
    int linha_fim;
} dado_thread;

unsigned int img_orig [HEIGHT][WIDTH];
unsigned int img_rot [HEIGHT][WIDTH];
// usadas por todas as threads
int xc, yc;
float s, c;

// cálculo da rotação para um subconjunto de linhas da imagem original
// linhas por thread -> evitando false sharing do cache
void* rotate(void* arg) {
    dado_thread* dados = (dado_thread*)arg;
    int x, y;
    for (int i = dados->linha_ini; i < dados->linha_fim; i++)
        for (int j = 0; j < WIDTH; j++) {
			x = (j - xc) * c - (i - yc) * s + xc;
            y = (j - xc) * s + (i - yc) * c + yc;
			if (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT)
                img_rot[y][x] = img_orig[i][j];
		}
	pthread_exit(NULL);
}

int main(int argc, char **argv) {
	int nlin = HEIGHT;
	int ncol = WIDTH;
	int i,j,x,y;
	float angle = 90;
	int fd;
	char fname[128];

	int num_threads;
	pthread_t* threads;
	dado_thread* dados;

	if (argc < 3) {
		printf("Uso: %s nome_arquivo angulo num_threads // (sem extensão .rgba)\n", argv[0]);
		exit(0);
	}

	if (argc < 4)
		num_threads = NTHREADS;
	else
		num_threads = atoi(argv[3]);

	sprintf(fname,"%s.rgba", argv[1]);	
	if ((fd = open(fname,O_RDONLY)) == -1) {
		printf("Erro na abertura do arquivo %s\n",argv[1]);
		exit(0);
	}
   angle = atof(argv[2]);
   if(angle <= -360 || angle >= 360) {
     	printf("Erro:  -360 < angulo < 360\n");
     	exit(0);
   }   

	for(i=0; i < nlin; i++) 
		for(j=0; j < ncol; j++) 
			read(fd,&img_orig[i][j], 4);

	close(fd);

	// x' = (x-x0) cosΘ - (y-y0) sinΘ + x0;
	// y' = (x-x0) sinΘ + (y-y0) cosΘ + y0;
	xc = ncol/2;
	yc = nlin/2;
	angle = angle * M_PI / 180.0;
	s = sin(angle);
	c = cos(angle);

    /* sequencial
	for(i=0; i < nlin; i++)
		for(j=0; j < ncol; j++) {

			// faz a rotação dos pixels no sentido horario, em torno do ponto central

			x = (j-xc)*c -(i-yc)*s + xc;
			y = (j-xc)*s +(i-yc)*c + yc;

			// verifica se o ponto está dentro da área da imagem antes de atribuir `a matriz
         if(x >= 0 && x < ncol && y >= 0 && y < nlin)
            img_rot[y][x] = img_orig[i][j];
		}
    */

	threads = (pthread_t*)malloc(sizeof(pthread_t) * num_threads);
	dados = (dado_thread*)malloc(sizeof(dado_thread) * num_threads);
	int linhas_p_thread = HEIGHT / num_threads;

	for (int i = 0; i < num_threads; i++) {
		dados[i].id = i;
		dados[i].linha_ini = i * linhas_p_thread;
		if (i == num_threads - 1)
			dados[i].linha_fim = HEIGHT;
		else
			dados[i].linha_fim = (i + 1) * linhas_p_thread;
		
		if (pthread_create(&threads[i], NULL, rotate, &dados[i])) {
            printf("Erro ao criar a thread %d\n", i);
            return 1;
        }
	}

	for (int i = 0; i < num_threads; i++) {
    	if (pthread_join(threads[i], NULL)) {
            printf("Erro ao aguardar a thread %d\n", i);
            return 1;
        }
    }

	sprintf(fname,"%s.%s.rgba", argv[1], argv[2]);	
	fd=open(fname,O_WRONLY|O_CREAT,0644);

	// write(fd,&ncol,2); write(fd,&nlin,2);
	for(i=0; i < nlin; i++) 
		for(j=0; j < ncol; j++) 
			write(fd, &img_rot[i][j], 4);
	
	close(fd);
	free(threads);
	free(dados);

	return 0;
}
