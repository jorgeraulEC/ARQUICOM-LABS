#include <iostream>
#include <cstdlib> // Para rand() y srand()
#include<time.h>
#include<math.h>
#include <x86intrin.h> // Contiene la función __rdtsc() nativa de x86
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
int N_valores[] = {100, 1000, 10000, 100000};

// definimos las frecuencias:
double frecuencia_GHz = 3.2; 
double frecuencia_Hz = frecuencia_GHz * 1e9;

// bucle de los 4 valores
for (int i = 0 ; i<4 ; i++){

    int N = N_valores[i];

// 1. Reserva de memoria dinámica masiva
        float *arreglo = new float[N];
        
        // 2. Llenado del arreglo (aislado de la medición de tiempo)
        for (int j = 0; j < N; j++) {
            arreglo[j] = rand() % 100;
        }

        double suma_total = 0;

        // 3. Capturar ciclos de reloj e iniciar el cálculo matemático
        unsigned long long t_inicio = __rdtsc();
        
        arreglo_media(arreglo, N, &suma_total);
        
        unsigned long long t_fin = __rdtsc();

        // 4. Cálculos de métricas arquitectónicas
        unsigned long long ciclos = t_fin - t_inicio;
        unsigned long long instrucciones = (26 * N) + 22; 
        
        double cpi = (double)ciclos / instrucciones;
        double tiempo_segundos = ciclos / frecuencia_Hz;
        double mips = (instrucciones / tiempo_segundos) / 1e6;    

        // 5. Impresión de resultados
        cout << "Para N = " << N << ":" << endl;
        cout << "- Ciclos de reloj: " << ciclos << endl;
        cout << "- Instrucciones ejecutadas: " << instrucciones << endl;
        cout << "- CPI: " << cpi << endl;
        cout << "- MIPS: " << mips << endl;
        cout << "----------------------------------------" << endl;

        // 6. Liberación de memoria para evitar colapso de la RAM
        delete[] arreglo;
    }


return 0;
}