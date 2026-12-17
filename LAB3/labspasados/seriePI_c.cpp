#include <iostream>
#include <cstdlib> // Para rand() y srand()
#include<time.h>
#include <math.h>
using namespace std;

// funcion series.cpp

extern "C"{ 

double series_cpp (int N){
    double funcion_pi = 0;
    for(int k = 0; k<N ; k++){
        funcion_pi = pow(-1,k)/(2*k+1) + funcion_pi;
    }
    return funcion_pi*4;
}
 }




int main(int argc, char *argv[]) {
    
    int n = atoi(argv[1]);       
    double rpta = series_cpp(n);
    cout << "La aproximacion a PI es : " << rpta << endl;

    return 0;}
