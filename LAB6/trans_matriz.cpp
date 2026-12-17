void transponerMatriz(int** matriz, int** matriz_T, int N) {
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            matriz_T[j][i] = matriz[i][j];   // puntero doble
        }
    }
}