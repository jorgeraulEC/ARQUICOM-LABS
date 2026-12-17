#include <iostream>
#include <vector>
#include <thread>
#include <ctime>
#include <cstdlib>

using namespace std;



// generar puntos aleatorios 

void generar_puntos(double &x, double &y,  unsigned int &seed){
  
    x = -1 + 2*((double)rand_r(&seed)/(double)RAND_MAX);
    y = -1 + 2*((double)rand_r(&seed)/(double)RAND_MAX);

}

// Estimacion Pi

double estimar_pi_secuencial(long long puntos_totales){

    double x;
    double y;
    unsigned int seed = 1234;
    long long puntos_dentro =0;

    for (long long i = 0 ; i<puntos_totales; i++){ 
        generar_puntos(x,y,seed);
        double ecuacion =  x *x + y *y;
         if (ecuacion <= 1){
            puntos_dentro++; 
            }
 }

    double estimacion_pi = 4.0*puntos_dentro / puntos_totales;

    return estimacion_pi;
}

//  usando hilos

void estimacion_parte (ThreadInfo* info){

    double x;
    double y;
    long long puntos_dentro1 =0;
    unsigned int seed = 1234 + info->id;

    for (long long i=0 ; i< info->puntos ;i++){ 
        generar_puntos(x,y,seed);
        double ecuacion =  x *x + y *y;
         if (ecuacion <= 1){
            puntos_dentro1++; 
            }
 }
    info -> puntos_dentro = puntos_dentro1;

}

double estimar_pi_paralelo(long long puntos_totales, int num_hilos){

    vector<thread> hilos;
    vector<ThreadInfo> info(num_hilos);

    hilos.reserve(num_hilos);

    long long bloque = puntos_totales / num_hilos;

    for (int i = 0; i < num_hilos; i++)
    {
        info[i].id = i;
        
        if (i == num_hilos - 1) 
        {
             info[i].puntos = puntos_totales - (i * bloque);
        }    
        else 
        {
           info[i].puntos = bloque;
        }   

    info[i].puntos_dentro = 0;
    
    hilos.push_back(thread(estimacion_parte, &info[i]));
    }

    for (int i = 0; i < num_hilos; i++) 
    {
        hilos[i].join();
    }


    long long total_dentro = 0;

    for (int i = 0; i < num_hilos; i++)
    {
        total_dentro += info[i].puntos_dentro;
    }

    return 4.0 * total_dentro / puntos_totales;
   }

   
