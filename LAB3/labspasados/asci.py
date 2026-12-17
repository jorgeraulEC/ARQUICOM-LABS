import sys
import random
import time
import matplotlib.pyplot as plt
import math
import ctypes
import numpy as np
import statistics



def funcion_ascii (N, arreglo):
    numeroH = 0 
    for i in range(N):
        numeroH = (2**i)*arreglo[N- 1- i] + numeroH
    return numeroH

if __name__ == '__main__':

    arreglo1 = [1,1,1,1]
    n = len(arreglo1)
    rpta = funcion_ascii(n, arreglo1)

    print(f"El numero en Py  es {rpta}")

    
 


