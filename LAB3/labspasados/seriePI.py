import sys
import random
import time
import matplotlib.pyplot as plt
import math
import ctypes
import numpy as np


def series_py (N):
    funcion_pi = 0
    for k in range(0,N):
        funcion_pi = ((-1) ** k)/(2*k+1) + funcion_pi

    return funcion_pi*4
        
#variables para escanear
n=int(sys.argv[1])

rpta = series_py(n)
print(f"El resultado es : {rpta}")
 


