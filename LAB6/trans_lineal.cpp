void transpuesta_lineal (int * arreglo , int* arreglo_T, int N){
    for (int i = 0; i<N ; i++){
        for (int j = 0 ; j< N ; j++){
            // Mapeo : [fila * N + columna ]
            arreglo_T[j*N +i] = arreglo[i*N +j];
        }}}


