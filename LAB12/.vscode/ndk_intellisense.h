// Solo activo en el analizador IntelliSense de VS Code (los compiladores reales no definen __INTELLISENSE__).
#ifdef __INTELLISENSE__
#if defined(__ARM_NEON) || defined(__ARM_NEON__)
#include <arm_neon.h>
void __builtin_neon_vld4q_v(void*, const void*, int);
void __builtin_neon_vst4q_v(void*, int8x16_t, int8x16_t, int8x16_t, int8x16_t, int);
#endif
#endif
