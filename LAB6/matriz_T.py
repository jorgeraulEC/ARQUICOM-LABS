import numpy as np
import time
import statistics
import matplotlib.pyplot as plt


def tranpuesta(matriz,matriz_T,N):
    for i in range(N):
        for j in range(N):
            matriz_T[j][i] = matriz[i][j]

def tranpuesta_lineal(arreglo,arreglo_T,N):
    for i in range(N):
        for j in range(N):
            arreglo_T[j*N+i] = arreglo[i*N+j]

            
            
if __name__ == '__main__':
    '''
    N = 4
    matriz = np.random.randint(0,9,[N,N])
    print("Matriz Original")
    print(matriz)
    matriz_T = np.zeros_like(matriz)
    tranpuesta(matriz,matriz_T,N)
    print("Matriz Transpuesta Matricial")
    print(matriz_T)
    arreglo_matriz = matriz.flatten()
    arreglo_matriz_T = matriz_T.flatten()
    tranpuesta_lineal(arreglo_matriz,arreglo_matriz_T,N)
    print("Matriz Transpuesta con arreglos")
    print(arreglo_matriz_T.reshape(N,N))
    '''
    tam = [16,64,128,256,512,1024,2048,4096,4096*2,4096*4]

    lista_tiempo_N_matriz = []
    lista_tiempo_N_arreglo = []

    
    for N in tam:
        mini_lista_m = []
        mini_lista_a = []
        matriz = np.random.randint(0,9,[N,N])
        matriz_T = np.zeros_like(matriz)
        arreglo_matriz = matriz.flatten()
        arreglo_matriz_T = matriz_T.flatten()
        for _ in range(5):
            t1 = time.perf_counter()
            tranpuesta(matriz,matriz_T,N)
            t1_f = time.perf_counter()
            mini_lista_m.append(t1_f-t1)
            t2 = time.perf_counter()
            tranpuesta_lineal(arreglo_matriz,arreglo_matriz_T,N)
            t2_f = time.perf_counter()
            mini_lista_a.append(t2_f-t2)
        print(N, "Done")
        lista_tiempo_N_matriz.append(statistics.median(mini_lista_m))
        lista_tiempo_N_arreglo.append(statistics.median(mini_lista_a))

    plt.plot(tam,lista_tiempo_N_matriz,'r')
    plt.plot(tam,lista_tiempo_N_arreglo,'g')
    plt.grid()
    plt.xlabel("Tamaño")
    plt.ylabel("Tiempo[s]")
    plt.savefig("Grafica.png")