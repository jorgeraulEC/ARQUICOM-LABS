extern "C"{

    float arr_circ(float *x , int N ,  int j){
        int r = ((j % N ) + N )% N;
        return x[r];
    }


    void suma_circular (float *x , float *y , int N , int A ){
        for(int i = 0; i<N ; i++){
            float suma = 0.0;
            for (int j = -A; j<A+1 ; j++){

                suma = suma + arr_circ(x , N , i+j);
            }
            y[i] = suma;
        }

    }
}