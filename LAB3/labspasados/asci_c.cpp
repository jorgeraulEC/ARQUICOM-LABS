#include <iostream>
#include <cstdlib> // Para rand() y srand()
#include<time.h>
#include<math.h>
using namespace std;

extern "C"{ 
// funcion ascii
int ascii (int N , int *arreglo){
    int sumaH = 0;
    for (int i  = 0; i<N ; i++){
        sumaH = (pow(2,i))*arreglo[N- 1- i] + sumaH;
    }
    return sumaH;
}
 }


int main(){

    int arreglo [] = {1,1,0};
    int N = sizeof(arreglo) / sizeof(arreglo[0]);
    int rpta2 = ascii(N ,arreglo);
    cout << "El numero es " << rpta2 << endl;

    return 0;
}

