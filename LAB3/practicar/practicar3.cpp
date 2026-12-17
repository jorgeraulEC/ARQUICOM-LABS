extern "C"
{
    // definir una funcion tipo void 
        void arreglo_cpp(int *a , int *b , int *c , int N){

            for(int i = 0; i<N ; i++){
                c[i] = a[i] + b[i];
            }}}