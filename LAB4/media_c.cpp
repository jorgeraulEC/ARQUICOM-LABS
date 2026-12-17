#include <iostream>
#include <cstdlib> // Para rand() y srand()
#include<time.h>
#include<math.h>
using namespace std;

// definir funcion
double arreglo_media (float *arreglo , int N , double *suma_total){

   // int N = 10;  
    // int arreglo[10];
    double suma = 0;
    double media = 0;

    for (int i=0; i<N; i++)
    {   
       suma = suma + arreglo[i];
    }
    *suma_total= suma;   

    return (suma/N);;
}


int main(){
srand(time(0));
int N = 10 ;
float arreglo[N] = {31,2,3,5,1,2,3,5,5,2};
double suma = 0 ;

double rpta = arreglo_media (arreglo , N , &suma);

cout << "La rpta es " << rpta <<endl ;
cout << "la suma es " << suma << endl;

return 0;
}