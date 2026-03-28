#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <math.h>

#define WIDTH  512
#define HEIGHT 512

unsigned int img_orig[HEIGHT][WIDTH];
unsigned int img_rot[HEIGHT][WIDTH];

int main(int argc, char **argv) {
	int nlin = HEIGHT;
	int ncol = WIDTH;
	int i, j, x, y, xc, yc;
	float angle = 90;
	float s, c;
	int fd;
	char fname[128];

	if (argc < 3) {
		printf("Uso: %s nome_arquivo angulo  // (sem extensão .rgba)\n",argv[0]);
		exit(0);
	}

	sprintf(fname,"%s.rgba", argv[1]);	
	if ((fd = open(fname,O_RDONLY)) == -1) {
		printf("Erro na abertura do arquivo %s\n", argv[1]);
		exit(0);
	}

	angle = atof(argv[2]);
	if (angle <= -360 || angle >= 360) {
		printf("Erro: -360 < angulo < 360\n");
		exit(0);
	}   

	for (i = 0; i < nlin; i++) 
		read(fd, &img_orig[i], 4 * WIDTH);
	close(fd);

	xc = ncol / 2;
	yc = nlin / 2;
	angle = angle * M_PI / 180.0;
	s = sin(angle);
	c = cos(angle);

	#pragma omp parallel for private(j, x, y) //num_threads(8)
	for (i = 0; i < nlin; i++)
		for (j = 0; j < ncol; j++) {
			x = (j - xc) * c - (i - yc) * s + xc;
			y = (j - xc) * s + (i - yc) * c + yc;
			if (x >= 0 && x < ncol && y >= 0 && y < nlin)
				img_rot[y][x] = img_orig[i][j];
		}

	sprintf(fname,"%s.%s.rgba", argv[1], argv[2]);	
	fd = open(fname,O_WRONLY|O_CREAT,0644);

	for (i = 0; i < nlin; i++) 
		write(fd, &img_rot[i], 4 * WIDTH);
	close(fd);

	return 0;
}
