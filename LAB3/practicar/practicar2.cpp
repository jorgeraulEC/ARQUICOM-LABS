extern "C"
{
// Definir funcion factoria

unsigned long long factorial_cpp (int N){  // unsigned - - no toma en cuenta el signo (1 bit) , por lo que solo toma valores positivos y tiene mayor capacidad

     unsigned long long res_factorial = 1;
        for(int i = 1; i<(N+1) ; i++) {
            res_factorial = i*res_factorial;
        }
        return res_factorial;
}
}