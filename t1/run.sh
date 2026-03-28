#!/bin/bash

echo "2048 2048 2048" > inp

gcc -Wall -O3 mm_omp.c -o bin/externo -fopenmp -DPARALLEL_OUTER
gcc -Wall -O3 mm_omp.c -o bin/intermediario -fopenmp -DPARALLEL_INTERMEDIATE
gcc -Wall -O3 mm_omp.c -o bin/interno -fopenmp -DPARALLEL_INNER

NAME=$(hostname -s)
TIMESTAMP=$(date +%Y%m%d_%H%M%S)
OUTPUT="out-${NAME}.txt"

for strat in "externo" "intermediario" "interno"; do
    echo "Executando estratégia: $strat" >> $OUTPUT
    for i in {1,2,4,8,16,32,64,128}; do 
        for j in {1..3}; do 
            echo "$i thread(s) / run $j" >> $OUTPUT
            { OMP_NUM_THREADS=$i /usr/bin/time ./bin/$strat < inp > /dev/null; } 2>> $OUTPUT
        done  
        echo >> $OUTPUT
    done
done

echo "Finalizado"