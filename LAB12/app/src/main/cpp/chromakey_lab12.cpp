/*
 * Laboratorio 12 - Chroma Key en tiempo real mediante SIMD (ARM NEON) y Multithreading (std::thread)
 * 1IEE06 - Arquitectura de Computadoras
 */

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <limits>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#if defined(__ARM_NEON) || defined(__ARM_NEON__)
#include <arm_neon.h>
#define CHROMA_USA_NEON 1
#elif defined(__x86_64__) || defined(__i386__)
#include <smmintrin.h>
#define CHROMA_USA_SSE41 1
#endif

#if defined(__clang__)
#define SIN_AUTOVEC _Pragma("clang loop vectorize(disable) interleave(disable)")
#define SIN_AUTOVEC_ATTR __attribute__((noinline))
#elif defined(__GNUC__)
#define SIN_AUTOVEC
#define SIN_AUTOVEC_ATTR __attribute__((noinline, optimize("no-tree-vectorize")))
#else
#define SIN_AUTOVEC
#define SIN_AUTOVEC_ATTR
#endif

using namespace std;

// ============================================================================
// 1. ESTRUCTURAS Y MEDICIÓN DE TIEMPO (según guías SIMD e Hilos en C++)
// ============================================================================

enum AlgoritmoChroma { ALGO_BINARIO = 0, ALGO_GRADUAL = 1 };
enum ModoEjecucion { MODO_SECUENCIAL = 0, MODO_SIMD = 1, MODO_MULTIHILO = 2, MODO_HIBRIDA = 3 };

struct ChromaParametros {
    uint8_t r0, g0, b0;
    uint32_t umbral, umbral1, umbral2;
    int algoritmo;
};

struct ResultadoProceso {
    double algo_ms, worker_prom_ms, overhead_hilos_ms;
    int hilos_usados;
};

struct ResultadoEquivalencia {
    uint32_t max_diff_salida, max_diff_mascara;
    int pixeles_diff_gt1, total_pixeles;
    bool equivalente;
};

struct EntradaBenchmark {
    int width, height, algoritmo, modo, hilos;
    double prom_ms, min_ms, max_ms, algo_fps, overhead_hilos_ms;
    double speedup, eficiencia, karp_flatt_f;
    ResultadoEquivalencia eq;
};

struct ThreadInfo {
    int id, start, end;
    const uint8_t *fg, *bg;
    uint8_t *out, *mask;
    ChromaParametros params;
    bool usar_simd;
    double seconds;
};

static inline double calcular_segundos(timespec ti, timespec tf) {
    return (tf.tv_sec - ti.tv_sec) + (tf.tv_nsec - ti.tv_nsec) / 1000000000.0;
}

static inline double calcular_ms(timespec ti, timespec tf) {
    return calcular_segundos(ti, tf) * 1000.0;
}

static inline ChromaParametros sanitizar_parametros(ChromaParametros p) {
    if (p.umbral > 442u) p.umbral = 442u;
    if (p.umbral1 > 441u) p.umbral1 = 441u;
    if (p.umbral2 > 442u) p.umbral2 = 442u;
    if (p.umbral2 <= p.umbral1) p.umbral2 = p.umbral1 + 1u;
    return p;
}

static const char* obtener_backend_simd() {
#if defined(CHROMA_USA_NEON)
    return sizeof(void*) == 8 ? "ARM NEON (AArch64, 128-bit)" : "ARM NEON (ARMv7, 128-bit)";
#elif defined(CHROMA_USA_SSE41)
    return "x86 SSE4.1 (128-bit)";
#else
    return "Escalar";
#endif
}

// ============================================================================
// 2. IMPLEMENTACIÓN SECUENCIAL DE REFERENCIA (sin vectorización automática)
// ============================================================================

SIN_AUTOVEC_ATTR
void chroma_binario_secuencial(const uint8_t* fg, const uint8_t* bg, uint8_t* out, uint8_t* mask,
                               int inicio, int fin, ChromaParametros p) {
    const int r0 = p.r0, g0 = p.g0, b0 = p.b0;
    const uint32_t T2 = p.umbral * p.umbral;

    SIN_AUTOVEC
    for (int i = inicio; i < fin; i++) {
        const int idx = i * 4;
        const int r = fg[idx], g = fg[idx + 1], b = fg[idx + 2];
        const int dr = r - r0, dg = g - g0, db = b - b0;
        const uint32_t dist2 = static_cast<uint32_t>(dr * dr + dg * dg + db * db);
        const bool es_fg = (dist2 > T2);
        const uint8_t* src = es_fg ? (fg + idx) : (bg + idx);
        const uint8_t m = es_fg ? 255 : 0;

        out[idx] = src[0]; out[idx + 1] = src[1]; out[idx + 2] = src[2]; out[idx + 3] = 255;
        mask[idx] = mask[idx + 1] = mask[idx + 2] = m; mask[idx + 3] = 255;
    }
}

SIN_AUTOVEC_ATTR
void chroma_gradual_secuencial(const uint8_t* fg, const uint8_t* bg, uint8_t* out, uint8_t* mask,
                               int inicio, int fin, ChromaParametros p) {
    const int r0 = p.r0, g0 = p.g0, b0 = p.b0;
    const uint32_t T1_2 = p.umbral1 * p.umbral1, T2_2 = p.umbral2 * p.umbral2;
    const float T1_2_f = static_cast<float>(T1_2), inv_denom = 1.0f / static_cast<float>(T2_2 - T1_2);

    SIN_AUTOVEC
    for (int i = inicio; i < fin; i++) {
        const int idx = i * 4;
        const int r = fg[idx], g = fg[idx + 1], b = fg[idx + 2];
        const int dr = r - r0, dg = g - g0, db = b - b0;
        const uint32_t dist2 = static_cast<uint32_t>(dr * dr + dg * dg + db * db);

        float alpha = (dist2 <= T1_2) ? 0.0f : (dist2 >= T2_2 ? 1.0f : (static_cast<float>(dist2) - T1_2_f) * inv_denom);
        float oma = 1.0f - alpha;

        out[idx]     = static_cast<uint8_t>(min(static_cast<uint32_t>(alpha * r + oma * bg[idx]     + 0.5f), 255u));
        out[idx + 1] = static_cast<uint8_t>(min(static_cast<uint32_t>(alpha * g + oma * bg[idx + 1] + 0.5f), 255u));
        out[idx + 2] = static_cast<uint8_t>(min(static_cast<uint32_t>(alpha * b + oma * bg[idx + 2] + 0.5f), 255u));
        out[idx + 3] = 255;

        const uint8_t m = static_cast<uint8_t>(min(static_cast<uint32_t>(alpha * 255.0f + 0.5f), 255u));
        mask[idx] = mask[idx + 1] = mask[idx + 2] = m; mask[idx + 3] = 255;
    }
}

// ============================================================================
// 3. IMPLEMENTACIÓN SIMD EXPLÍCITA (ARM NEON / x86 SSE4.1) + ELEMENTOS RESIDUALES
// ============================================================================

#if defined(CHROMA_USA_NEON)

static inline void distancias_16_neon(uint8x16x4_t fgPx, uint8x16_t vR0, uint8x16_t vG0, uint8x16_t vB0, uint32x4_t dist[4]) {
    uint8x16_t dr = vabdq_u8(fgPx.val[0], vR0);
    uint8x16_t dg = vabdq_u8(fgPx.val[1], vG0);
    uint8x16_t db = vabdq_u8(fgPx.val[2], vB0);
    uint16x8_t dr2L = vmull_u8(vget_low_u8(dr), vget_low_u8(dr)), dr2H = vmull_u8(vget_high_u8(dr), vget_high_u8(dr));
    uint16x8_t dg2L = vmull_u8(vget_low_u8(dg), vget_low_u8(dg)), dg2H = vmull_u8(vget_high_u8(dg), vget_high_u8(dg));
    uint16x8_t db2L = vmull_u8(vget_low_u8(db), vget_low_u8(db)), db2H = vmull_u8(vget_high_u8(db), vget_high_u8(db));
    dist[0] = vaddw_u16(vaddl_u16(vget_low_u16(dr2L), vget_low_u16(dg2L)), vget_low_u16(db2L));
    dist[1] = vaddw_u16(vaddl_u16(vget_high_u16(dr2L), vget_high_u16(dg2L)), vget_high_u16(db2L));
    dist[2] = vaddw_u16(vaddl_u16(vget_low_u16(dr2H), vget_low_u16(dg2H)), vget_low_u16(db2H));
    dist[3] = vaddw_u16(vaddl_u16(vget_high_u16(dr2H), vget_high_u16(dg2H)), vget_high_u16(db2H));
}

static inline uint8x16_t pack_u32_a_u8(const uint32x4_t q[4]) {
    return vcombine_u8(
        vqmovn_u16(vcombine_u16(vqmovn_u32(q[0]), vqmovn_u32(q[1]))),
        vqmovn_u16(vcombine_u16(vqmovn_u32(q[2]), vqmovn_u32(q[3])))
    );
}

static inline uint8x16_t mezclar_canal_neon(uint8x16_t fg8, uint8x16_t bg8,
                                            const float32x4_t alpha[4], const float32x4_t oma[4], float32x4_t vHalf) {
    uint16x8_t fL = vmovl_u8(vget_low_u8(fg8)), fH = vmovl_u8(vget_high_u8(fg8));
    uint16x8_t bL = vmovl_u8(vget_low_u8(bg8)), bH = vmovl_u8(vget_high_u8(bg8));
    uint32x4_t f32[4] = { vmovl_u16(vget_low_u16(fL)), vmovl_u16(vget_high_u16(fL)), vmovl_u16(vget_low_u16(fH)), vmovl_u16(vget_high_u16(fH)) };
    uint32x4_t b32[4] = { vmovl_u16(vget_low_u16(bL)), vmovl_u16(vget_high_u16(bL)), vmovl_u16(vget_low_u16(bH)), vmovl_u16(vget_high_u16(bH)) };
    uint32x4_t out32[4];
    for (int k = 0; k < 4; k++) {
        out32[k] = vcvtq_u32_f32(vaddq_f32(vaddq_f32(vmulq_f32(alpha[k], vcvtq_f32_u32(f32[k])),
                                                     vmulq_f32(oma[k], vcvtq_f32_u32(b32[k]))), vHalf));
    }
    return pack_u32_a_u8(out32);
}

__attribute__((noinline))
void chroma_binario_simd(const uint8_t* fg, const uint8_t* bg, uint8_t* out, uint8_t* mask,
                         int inicio, int fin, ChromaParametros p) {
    const int N = max(0, fin - inicio);
    const uint8_t *pFg = fg + inicio * 4, *pBg = bg + inicio * 4;
    uint8_t *pOut = out + inicio * 4, *pMask = mask + inicio * 4;

    const uint8x16_t vR0 = vdupq_n_u8(p.r0), vG0 = vdupq_n_u8(p.g0), vB0 = vdupq_n_u8(p.b0), vA255 = vdupq_n_u8(255);
    const uint32x4_t vT2 = vdupq_n_u32(p.umbral * p.umbral);

    int i = 0;
    for (; i + 15 < N; i += 16) {
        uint8x16x4_t fgPx = vld4q_u8(pFg + i * 4), bgPx = vld4q_u8(pBg + i * 4);
        uint32x4_t dist[4];
        distancias_16_neon(fgPx, vR0, vG0, vB0, dist);
        uint32x4_t cmp[4] = { vcgtq_u32(dist[0], vT2), vcgtq_u32(dist[1], vT2), vcgtq_u32(dist[2], vT2), vcgtq_u32(dist[3], vT2) };
        uint8x16_t m8 = pack_u32_a_u8(cmp);

        uint8x16x4_t oPx = {{ vbslq_u8(m8, fgPx.val[0], bgPx.val[0]), vbslq_u8(m8, fgPx.val[1], bgPx.val[1]),
                               vbslq_u8(m8, fgPx.val[2], bgPx.val[2]), vA255 }};
        uint8x16x4_t mPx = {{ m8, m8, m8, vA255 }};
        vst4q_u8(pOut + i * 4, oPx);
        vst4q_u8(pMask + i * 4, mPx);
    }
    if (i < N) chroma_binario_secuencial(fg, bg, out, mask, inicio + i, fin, p); // Residuales
}

__attribute__((noinline))
void chroma_gradual_simd(const uint8_t* fg, const uint8_t* bg, uint8_t* out, uint8_t* mask,
                         int inicio, int fin, ChromaParametros p) {
    const int N = max(0, fin - inicio);
    const uint8_t *pFg = fg + inicio * 4, *pBg = bg + inicio * 4;
    uint8_t *pOut = out + inicio * 4, *pMask = mask + inicio * 4;

    const float T1_2 = static_cast<float>(p.umbral1 * p.umbral1);
    const float invD = 1.0f / static_cast<float>(p.umbral2 * p.umbral2 - p.umbral1 * p.umbral1);
    const uint8x16_t vR0 = vdupq_n_u8(p.r0), vG0 = vdupq_n_u8(p.g0), vB0 = vdupq_n_u8(p.b0), vA255 = vdupq_n_u8(255);
    const float32x4_t vZ = vdupq_n_f32(0), v1 = vdupq_n_f32(1), vH = vdupq_n_f32(0.5f),
                      v255 = vdupq_n_f32(255), vT1 = vdupq_n_f32(T1_2), vInv = vdupq_n_f32(invD);

    int i = 0;
    for (; i + 15 < N; i += 16) {
        uint8x16x4_t fgPx = vld4q_u8(pFg + i * 4), bgPx = vld4q_u8(pBg + i * 4);
        uint32x4_t dist[4], mask32[4];
        distancias_16_neon(fgPx, vR0, vG0, vB0, dist);
        float32x4_t alpha[4], oma[4];
        for (int k = 0; k < 4; k++) {
            alpha[k] = vmaxq_f32(vZ, vminq_f32(v1, vmulq_f32(vsubq_f32(vcvtq_f32_u32(dist[k]), vT1), vInv)));
            oma[k] = vsubq_f32(v1, alpha[k]);
            mask32[k] = vcvtq_u32_f32(vaddq_f32(vmulq_f32(alpha[k], v255), vH));
        }
        uint8x16x4_t oPx = {{
            mezclar_canal_neon(fgPx.val[0], bgPx.val[0], alpha, oma, vH),
            mezclar_canal_neon(fgPx.val[1], bgPx.val[1], alpha, oma, vH),
            mezclar_canal_neon(fgPx.val[2], bgPx.val[2], alpha, oma, vH), vA255
        }};
        uint8x16_t m8 = pack_u32_a_u8(mask32);
        uint8x16x4_t mPx = {{ m8, m8, m8, vA255 }};
        vst4q_u8(pOut + i * 4, oPx);
        vst4q_u8(pMask + i * 4, mPx);
    }
    if (i < N) chroma_gradual_secuencial(fg, bg, out, mask, inicio + i, fin, p); // Residuales
}

#elif defined(CHROMA_USA_SSE41)

static inline __m128i dist_4_sse(__m128i fg, __m128i mFF, __m128i vR0, __m128i vG0, __m128i vB0) {
    __m128i dr = _mm_sub_epi32(_mm_and_si128(fg, mFF), vR0);
    __m128i dg = _mm_sub_epi32(_mm_and_si128(_mm_srli_epi32(fg, 8), mFF), vG0);
    __m128i db = _mm_sub_epi32(_mm_and_si128(_mm_srli_epi32(fg, 16), mFF), vB0);
    return _mm_add_epi32(_mm_add_epi32(_mm_mullo_epi32(dr, dr), _mm_mullo_epi32(dg, dg)), _mm_mullo_epi32(db, db));
}

__attribute__((noinline))
void chroma_binario_simd(const uint8_t* fg, const uint8_t* bg, uint8_t* out, uint8_t* mask,
                         int inicio, int fin, ChromaParametros p) {
    const int N = max(0, fin - inicio);
    const uint8_t *pFg = fg + inicio * 4, *pBg = bg + inicio * 4;
    uint8_t *pOut = out + inicio * 4, *pMask = mask + inicio * 4;
    const __m128i mFF = _mm_set1_epi32(0xFF), vA = _mm_set1_epi32(0xFF000000), vRGB = _mm_set1_epi32(0x00FFFFFF);
    const __m128i vR0 = _mm_set1_epi32(p.r0), vG0 = _mm_set1_epi32(p.g0), vB0 = _mm_set1_epi32(p.b0);
    const __m128i vT2 = _mm_set1_epi32(static_cast<int>(p.umbral * p.umbral));

    int i = 0;
    for (; i + 3 < N; i += 4) {
        __m128i f = _mm_loadu_si128(reinterpret_cast<const __m128i*>(pFg + i * 4));
        __m128i b = _mm_loadu_si128(reinterpret_cast<const __m128i*>(pBg + i * 4));
        __m128i m = _mm_cmpgt_epi32(dist_4_sse(f, mFF, vR0, vG0, vB0), vT2);
        _mm_storeu_si128(reinterpret_cast<__m128i*>(pOut + i * 4), _mm_or_si128(_mm_blendv_epi8(b, f, m), vA));
        _mm_storeu_si128(reinterpret_cast<__m128i*>(pMask + i * 4), _mm_or_si128(_mm_and_si128(m, vRGB), vA));
    }
    if (i < N) chroma_binario_secuencial(fg, bg, out, mask, inicio + i, fin, p);
}

__attribute__((noinline))
void chroma_gradual_simd(const uint8_t* fg, const uint8_t* bg, uint8_t* out, uint8_t* mask,
                         int inicio, int fin, ChromaParametros p) {
    const int N = max(0, fin - inicio);
    const uint8_t *pFg = fg + inicio * 4, *pBg = bg + inicio * 4;
    uint8_t *pOut = out + inicio * 4, *pMask = mask + inicio * 4;
    const __m128i mFF = _mm_set1_epi32(0xFF), vA = _mm_set1_epi32(0xFF000000), v255i = _mm_set1_epi32(255);
    const __m128i vR0 = _mm_set1_epi32(p.r0), vG0 = _mm_set1_epi32(p.g0), vB0 = _mm_set1_epi32(p.b0);
    const __m128 vZ = _mm_setzero_ps(), v1 = _mm_set1_ps(1), vH = _mm_set1_ps(0.5f), v255 = _mm_set1_ps(255),
                 vT1 = _mm_set1_ps(static_cast<float>(p.umbral1 * p.umbral1)),
                 vInv = _mm_set1_ps(1.0f / static_cast<float>(p.umbral2 * p.umbral2 - p.umbral1 * p.umbral1));
    auto mix = [&](__m128i fc, __m128i bc, __m128 a, __m128 oma) {
        __m128 s = _mm_add_ps(_mm_add_ps(_mm_mul_ps(a, _mm_cvtepi32_ps(_mm_and_si128(fc, mFF))),
                                         _mm_mul_ps(oma, _mm_cvtepi32_ps(_mm_and_si128(bc, mFF)))), vH);
        return _mm_min_epi32(_mm_cvttps_epi32(s), v255i);
    };

    int i = 0;
    for (; i + 3 < N; i += 4) {
        __m128i f = _mm_loadu_si128(reinterpret_cast<const __m128i*>(pFg + i * 4));
        __m128i b = _mm_loadu_si128(reinterpret_cast<const __m128i*>(pBg + i * 4));
        __m128 a = _mm_max_ps(vZ, _mm_min_ps(v1, _mm_mul_ps(_mm_sub_ps(_mm_cvtepi32_ps(dist_4_sse(f, mFF, vR0, vG0, vB0)), vT1), vInv)));
        __m128 oma = _mm_sub_ps(v1, a);
        __m128i oR = mix(f, b, a, oma), oG = mix(_mm_srli_epi32(f, 8), _mm_srli_epi32(b, 8), a, oma),
                oB = mix(_mm_srli_epi32(f, 16), _mm_srli_epi32(b, 16), a, oma);
        __m128i m8 = _mm_min_epi32(_mm_cvttps_epi32(_mm_add_ps(_mm_mul_ps(a, v255), vH)), v255i);
        _mm_storeu_si128(reinterpret_cast<__m128i*>(pOut + i * 4), _mm_or_si128(oR, _mm_or_si128(_mm_slli_epi32(oG, 8), _mm_or_si128(_mm_slli_epi32(oB, 16), vA))));
        _mm_storeu_si128(reinterpret_cast<__m128i*>(pMask + i * 4), _mm_or_si128(m8, _mm_or_si128(_mm_slli_epi32(m8, 8), _mm_or_si128(_mm_slli_epi32(m8, 16), vA))));
    }
    if (i < N) chroma_gradual_secuencial(fg, bg, out, mask, inicio + i, fin, p);
}

#else
void chroma_binario_simd(const uint8_t* fg, const uint8_t* bg, uint8_t* out, uint8_t* mask, int i, int f, ChromaParametros p) { chroma_binario_secuencial(fg, bg, out, mask, i, f, p); }
void chroma_gradual_simd(const uint8_t* fg, const uint8_t* bg, uint8_t* out, uint8_t* mask, int i, int f, ChromaParametros p) { chroma_gradual_secuencial(fg, bg, out, mask, i, f, p); }
#endif

// ============================================================================
// 4. EJECUCIÓN MULTIHILO E HÍBRIDA (ThreadInfo + std::thread + join)
// ============================================================================

static void ejecutar_nucleo(const uint8_t* fg, const uint8_t* bg, uint8_t* out, uint8_t* mask,
                            int inicio, int fin, ChromaParametros p, bool simd) {
    if (simd) (p.algoritmo == ALGO_BINARIO ? chroma_binario_simd : chroma_gradual_simd)(fg, bg, out, mask, inicio, fin, p);
    else      (p.algoritmo == ALGO_BINARIO ? chroma_binario_secuencial : chroma_gradual_secuencial)(fg, bg, out, mask, inicio, fin, p);
}

static void procesar_parte(ThreadInfo* info) {
    timespec ti, tf;
    clock_gettime(CLOCK_MONOTONIC, &ti);
    ejecutar_nucleo(info->fg, info->bg, info->out, info->mask, info->start, info->end, info->params, info->usar_simd);
    clock_gettime(CLOCK_MONOTONIC, &tf);
    info->seconds = calcular_segundos(ti, tf);
}

static ResultadoProceso ejecutar_chroma_key(const uint8_t* fg, const uint8_t* bg, uint8_t* out, uint8_t* mask,
                                            int total_pixeles, ChromaParametros raw,
                                            bool usar_simd, bool usar_mt, int num_hilos) {
    ResultadoProceso res{};
    if (!fg || !bg || !out || !mask || total_pixeles <= 0) return res;
    ChromaParametros p = sanitizar_parametros(raw);
    const int hilos = usar_mt ? clamp(num_hilos, 1, min(16, total_pixeles)) : 1;
    res.hilos_usados = hilos;

    timespec ti, tf;
    clock_gettime(CLOCK_MONOTONIC, &ti);
    if (hilos == 1) {
        ejecutar_nucleo(fg, bg, out, mask, 0, total_pixeles, p, usar_simd);
        clock_gettime(CLOCK_MONOTONIC, &tf);
        res.algo_ms = res.worker_prom_ms = calcular_ms(ti, tf);
        return res;
    }

    vector<ThreadInfo> info(hilos);
    vector<thread> threads;
    threads.reserve(hilos);
    int cursor = 0, bloque = total_pixeles / hilos;
    for (int i = 0; i < hilos; i++) {
        int fin = (i == hilos - 1) ? total_pixeles : min(total_pixeles, usar_simd ? max(cursor + 16, ((i + 1) * bloque / 16) * 16) : (i + 1) * bloque);
        info[i] = {i, cursor, fin, fg, bg, out, mask, p, usar_simd, 0.0};
        threads.emplace_back(procesar_parte, &info[i]);
        cursor = fin;
    }
    for (auto& t : threads) t.join();
    clock_gettime(CLOCK_MONOTONIC, &tf);

    res.algo_ms = calcular_ms(ti, tf);
    double sum_ms = 0.0, max_ms = 0.0;
    for (const auto& w : info) { double ms = w.seconds * 1000.0; sum_ms += ms; max_ms = max(max_ms, ms); }
    res.worker_prom_ms = sum_ms / hilos;
    res.overhead_hilos_ms = max(0.0, res.algo_ms - max_ms);
    return res;
}

// ============================================================================
// 5. UTILIDADES DE IMAGEN Y BENCHMARK EXPERIMENTAL
// ============================================================================

static void generar_fondo_predefinido(uint8_t* bg, int w, int h, int preset) {
    static const uint8_t pal[3][6] = {{16,24,64, 230,115,60}, {8,18,38, 18,95,120}, {10,28,50, 56,160,240}};
    const uint8_t* c = pal[abs(preset) % 3];
    const int step = max(24, min(w, h) / 14);
    for (int y = 0; y < h; y++) {
        float ty = y / static_cast<float>(max(1, h - 1));
        for (int x = 0; x < w; x++) {
            int idx = (y * w + x) * 4;
            float t = 0.5f * (ty + x / static_cast<float>(max(1, w - 1)));
            bool grid = (abs(preset) % 3 == 1) && ((x % step) < 2 || (y % step) < 2);
            bg[idx]     = static_cast<uint8_t>(min(255, int(c[0] + (c[3] - c[0]) * t) + (grid ? 18 : 0)));
            bg[idx + 1] = static_cast<uint8_t>(min(255, int(c[1] + (c[4] - c[1]) * t) + (grid ? 85 : 0)));
            bg[idx + 2] = static_cast<uint8_t>(min(255, int(c[2] + (c[5] - c[2]) * t) + (grid ? 110 : 0)));
            bg[idx + 3] = 255;
        }
    }
}

static void generar_cuadro_demo(uint8_t* fg, int w, int h, uint8_t kr, uint8_t kg, uint8_t kb, int frame) {
    const float u = static_cast<float>(min(w, h)), cx = w * 0.5f + sin(frame * 0.08f) * (w * 0.06f);
    const float hy = h * 0.32f, hr = u * 0.14f, soft = u * 0.025f;
    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            int idx = (y * w + x) * 4;
            float d = hypot(x - cx, y - hy);
            float a = (d <= hr) ? 1.0f : (d < hr + soft ? (hr + soft - d) / soft : 0.0f);
            if (abs(x - cx) < u * 0.21f && y > h * 0.46f && y < h * 0.90f) a = 1.0f;
            uint8_t sr = static_cast<uint8_t>(45 + 165 * (x / float(max(1, w)))), sg = 85, sb = 210;
            fg[idx]     = static_cast<uint8_t>(kr * (1 - a) + sr * a);
            fg[idx + 1] = static_cast<uint8_t>(kg * (1 - a) + sg * a);
            fg[idx + 2] = static_cast<uint8_t>(kb * (1 - a) + sb * a);
            fg[idx + 3] = 255;
        }
    }
}

static void escalar_nearest(const uint8_t* src, int sw, int sh, uint8_t* dst, int dw, int dh, bool crop) {
    double sc = crop ? max(double(dw) / sw, double(dh) / sh) : 1.0;
    double cw = dw / sc, ch = dh / sc, sx0 = crop ? (sw - cw) * 0.5 : 0.0, sy0 = crop ? (sh - ch) * 0.5 : 0.0;
    for (int y = 0; y < dh; y++) {
        int sy = clamp(int(crop ? (sy0 + (y + 0.5) / sc) : ((y * sh) / dh)), 0, sh - 1);
        const uint8_t* sRow = src + sy * sw * 4;
        uint8_t* dRow = dst + y * dw * 4;
        for (int x = 0; x < dw; x++) {
            int sx = clamp(int(crop ? (sx0 + (x + 0.5) / sc) : ((x * sw) / dw)), 0, sw - 1);
            memcpy(dRow + x * 4, sRow + sx * 4, 3); dRow[x * 4 + 3] = 255;
        }
    }
}

static ResultadoEquivalencia comparar_resultados(const uint8_t* rOut, const uint8_t* rMask,
                                                 const uint8_t* tOut, const uint8_t* tMask, int N) {
    ResultadoEquivalencia r{0, 0, 0, N, true};
    for (int p = 0; p < N; p++) {
        int idx = p * 4;
        uint32_t pd = 0;
        for (int c = 0; c < 3; c++) pd = max(pd, static_cast<uint32_t>(abs(int(rOut[idx + c]) - int(tOut[idx + c]))));
        uint32_t dm = static_cast<uint32_t>(abs(int(rMask[idx]) - int(tMask[idx])));
        r.max_diff_salida = max(r.max_diff_salida, pd);
        r.max_diff_mascara = max(r.max_diff_mascara, dm);
        if (pd > 1u || dm > 1u) r.pixeles_diff_gt1++;
    }
    r.equivalente = (r.pixeles_diff_gt1 == 0);
    return r;
}

static EntradaBenchmark medir_config(const uint8_t* fg, const uint8_t* bg, uint8_t* out, uint8_t* mask,
                                     const uint8_t* rOut, const uint8_t* rMask, int w, int h,
                                     ChromaParametros p, bool simd, bool mt, int hilos, int warmup, int iters, double tSeq) {
    const int N = w * h;
    for (int i = 0; i < warmup; i++) ejecutar_chroma_key(fg, bg, out, mask, N, p, simd, mt, hilos);
    double sum = 0, sumO = 0, minMs = numeric_limits<double>::max(), maxMs = 0;
    for (int i = 0; i < iters; i++) {
        ResultadoProceso r = ejecutar_chroma_key(fg, bg, out, mask, N, p, simd, mt, hilos);
        sum += r.algo_ms; sumO += r.overhead_hilos_ms; minMs = min(minMs, r.algo_ms); maxMs = max(maxMs, r.algo_ms);
    }
    EntradaBenchmark e{};
    e.width = w; e.height = h; e.algoritmo = p.algoritmo; e.hilos = mt ? hilos : 1;
    e.modo = (simd && mt) ? MODO_HIBRIDA : (simd ? MODO_SIMD : (mt ? MODO_MULTIHILO : MODO_SECUENCIAL));
    e.prom_ms = sum / iters; e.min_ms = minMs; e.max_ms = maxMs;
    e.algo_fps = e.prom_ms > 0 ? 1000.0 / e.prom_ms : 0; e.overhead_hilos_ms = sumO / iters;
    e.speedup = (tSeq > 0 && e.prom_ms > 0) ? tSeq / e.prom_ms : 1.0;
    e.eficiencia = e.speedup / e.hilos;
    if (e.hilos > 1 && e.speedup > 0) { double invP = 1.0 / e.hilos; e.karp_flatt_f = ((1.0 / e.speedup) - invP) / (1.0 - invP); }
    e.eq = (rOut && rMask) ? comparar_resultados(rOut, rMask, out, mask, N) : ResultadoEquivalencia{0, 0, 0, N, true};
    return e;
}

static vector<EntradaBenchmark> ejecutar_suite_benchmark(const uint8_t* bFg, const uint8_t* bBg, int bw, int bh,
                                                         ChromaParametros raw, const vector<pair<int, int>>& resLista,
                                                         const vector<int>& hilosLista, bool ambos, int warmup, int iters) {
    vector<EntradaBenchmark> res;
    ChromaParametros base = sanitizar_parametros(raw);
    vector<int> algos = ambos ? vector<int>{ALGO_BINARIO, ALGO_GRADUAL} : vector<int>{base.algoritmo};

    for (auto [w, h] : resLista) {
        size_t bytes = static_cast<size_t>(w) * h * 4u;
        vector<uint8_t> fg(bytes), bg(bytes), rO(bytes), rM(bytes), o(bytes), m(bytes);
        if (bFg && bBg && bw > 0 && bh > 0) {
            escalar_nearest(bFg, bw, bh, fg.data(), w, h, false);
            escalar_nearest(bBg, bw, bh, bg.data(), w, h, false);
        } else {
            generar_fondo_predefinido(bg.data(), w, h, 0);
            generar_cuadro_demo(fg.data(), w, h, base.r0, base.g0, base.b0, 12);
        }
        for (int algo : algos) {
            ChromaParametros p = base; p.algoritmo = algo;
            auto seq = medir_config(fg.data(), bg.data(), rO.data(), rM.data(), nullptr, nullptr, w, h, p, false, false, 1, warmup, iters, 0);
            res.push_back(seq);
            res.push_back(medir_config(fg.data(), bg.data(), o.data(), m.data(), rO.data(), rM.data(), w, h, p, true, false, 1, warmup, iters, seq.prom_ms));
            for (int t : hilosLista) if (t >= 1)
                res.push_back(medir_config(fg.data(), bg.data(), o.data(), m.data(), rO.data(), rM.data(), w, h, p, false, true, t, warmup, iters, seq.prom_ms));
            for (int t : hilosLista) if (t >= 1)
                res.push_back(medir_config(fg.data(), bg.data(), o.data(), m.data(), rO.data(), rM.data(), w, h, p, true, true, t, warmup, iters, seq.prom_ms));
        }
    }
    return res;
}

static void formatear_reporte(const vector<EntradaBenchmark>& list, string& outTabla, string& outCsv, string& outChart) {
    static const char* M_NOM[] = {"Secuencial", "SIMD", "Multithreading", "Hibrida"};
    ostringstream tbl, csv, ch;
    char buf[512];
    snprintf(buf, sizeof(buf), "%-10s %-8s %-14s %-5s %-8s %-8s %-9s %-8s %-6s %-8s\n",
             "Resol.", "Algo", "Modo", "Hilos", "Prom(ms)", "AlgoFPS", "Speedup", "Ovhd(ms)", "K-F f'", "Equiv");
    tbl << buf << string(88, '-') << "\n";
    csv << "Resolucion,Algoritmo,Modo,Hilos,PromMs,MinMs,MaxMs,AlgoFPS,Speedup,OvhdMs,Eficiencia,KarpFlattF,Equiv\n";

    double bestSp = 1.0, ov480 = 0, ov1080 = 0; string bestDesc; bool okAll = true;
    for (const auto& e : list) {
        okAll &= e.eq.equivalente;
        string r = to_string(e.width) + "x" + to_string(e.height), eq = e.eq.equivalente ? "OK" : ("DIFF(" + to_string(e.eq.max_diff_salida) + ")");
        const char *aN = (e.algoritmo == ALGO_BINARIO) ? "Binario" : "Gradual", *mN = M_NOM[e.modo];
        if (e.speedup > bestSp) { bestSp = e.speedup; bestDesc = string(mN) + " (" + to_string(e.hilos) + "h) " + r; }
        if (e.modo == MODO_HIBRIDA && e.hilos == 4 && e.width == 640) ov480 = e.overhead_hilos_ms;
        if (e.modo == MODO_HIBRIDA && e.hilos == 4 && e.width == 1920) ov1080 = e.overhead_hilos_ms;

        snprintf(buf, sizeof(buf), "%-10s %-8s %-14s %-5d %-8.3f %-8.1f %-9.2fx %-8.3f %-6.3f %-8s\n",
                 r.c_str(), aN, mN, e.hilos, e.prom_ms, e.algo_fps, e.speedup, e.overhead_hilos_ms, e.karp_flatt_f, eq.c_str());
        tbl << buf;
        snprintf(buf, sizeof(buf), "%s,%s,%s,%d,%.4f,%.4f,%.4f,%.2f,%.3f,%.4f,%.4f,%.4f,%s\n",
                 r.c_str(), aN, mN, e.hilos, e.prom_ms, e.min_ms, e.max_ms, e.algo_fps, e.speedup, e.overhead_hilos_ms, e.eficiencia, e.karp_flatt_f, eq.c_str());
        csv << buf;
        ch << e.width << ";" << e.height << ";" << aN << ";" << mN << ";" << e.hilos << ";" << e.prom_ms << ";" << e.speedup << "\n";
    }
    snprintf(buf, sizeof(buf), "\n• Equivalencia: %s | Máx Speedup: %.2fx (%s)\n"
                               "• Overhead hilos (4T): %.3f ms (480p) vs %.3f ms (1080p)\n"
                               "• Cuellos de botella: ancho de banda memoria (1080p memory-bound), creación/join de std::thread en baja resolución y captura/dibujado UI.",
             okAll ? "VERIFICADA (diff<=1)" : "CON DIFERENCIAS", bestSp, bestDesc.c_str(), ov480, ov1080);
    tbl << buf;
    outTabla = tbl.str(); outCsv = csv.str(); outChart = ch.str();
}

// ============================================================================
// 6. PUENTE JNI (ANDROID) O MAIN STANDALONE PARA CONSOLA C++
// ============================================================================

#ifndef CHROMA_STANDALONE_MAIN
#include <jni.h>
#include <android/bitmap.h>

struct BitmapLock {
    JNIEnv* env; jobject bmp; AndroidBitmapInfo info{}; uint8_t* ptr = nullptr;
    BitmapLock(JNIEnv* e, jobject b) : env(e), bmp(b) {
        void* addr = nullptr;
        if (b && AndroidBitmap_getInfo(e, b, &info) == ANDROID_BITMAP_RESULT_SUCCESS &&
            info.format == ANDROID_BITMAP_FORMAT_RGBA_8888 && info.stride == info.width * 4u &&
            AndroidBitmap_lockPixels(e, b, &addr) == ANDROID_BITMAP_RESULT_SUCCESS) ptr = static_cast<uint8_t*>(addr);
    }
    ~BitmapLock() { if (ptr) AndroidBitmap_unlockPixels(env, bmp); }
    bool ok() const { return ptr != nullptr; }
};

static void adquirir_frame_rgba(const uint8_t* src, int sw, int sh, int stride, int rot, bool mirror,
                                uint8_t* dst, int dw, int dh) {
    rot = ((rot % 360) + 360) % 360;
    if (rot == 0 && !mirror && sw == dw && sh == dh) {
        size_t rb = static_cast<size_t>(dw) * 4u;
        for (int y = 0; y < dh; y++) memcpy(dst + y * rb, src + static_cast<size_t>(y) * stride, rb);
        return;
    }
    int ow = (rot == 90 || rot == 270) ? sh : sw, oh = (rot == 90 || rot == 270) ? sw : sh;
    for (int dy = 0; dy < dh; dy++) {
        int oy = (dy * oh) / dh;
        for (int dx = 0; dx < dw; dx++) {
            int ox = (dx * ow) / dw; if (mirror) ox = ow - 1 - ox;
            int sx = ox, sy = oy;
            if (rot == 90)       { sx = oy; sy = sh - 1 - ox; }
            else if (rot == 180) { sx = sw - 1 - ox; sy = sh - 1 - oy; }
            else if (rot == 270) { sx = sw - 1 - oy; sy = ox; }
            int s = sy * stride + sx * 4, d = (dy * dw + dx) * 4;
            dst[d] = src[s]; dst[d + 1] = src[s + 1]; dst[d + 2] = src[s + 2]; dst[d + 3] = 255;
        }
    }
}

extern "C" {

JNIEXPORT jstring JNICALL Java_com_arqui_chromakey_MainActivity_nativeGetSimdBackend(JNIEnv* env, jobject) {
    return env->NewStringUTF(obtener_backend_simd());
}

JNIEXPORT jint JNICALL Java_com_arqui_chromakey_MainActivity_nativeGetCpuCoreCount(JNIEnv*, jobject) {
    return static_cast<jint>(max(1u, thread::hardware_concurrency()));
}

JNIEXPORT jdouble JNICALL Java_com_arqui_chromakey_MainActivity_nativeAcquireCameraFrame(
    JNIEnv* env, jobject, jobject srcBuf, jint sw, jint sh, jint stride, jint rot, jboolean mirror, jobject dstBmp) {
    timespec ti, tf; clock_gettime(CLOCK_MONOTONIC, &ti);
    const auto* src = srcBuf ? static_cast<const uint8_t*>(env->GetDirectBufferAddress(srcBuf)) : nullptr;
    BitmapLock dst(env, dstBmp);
    if (!src || !dst.ok() || sw <= 0 || sh <= 0 || stride < sw * 4 || env->GetDirectBufferCapacity(srcBuf) < jlong(stride) * (sh - 1) + jlong(sw) * 4) return -1.0;
    adquirir_frame_rgba(src, sw, sh, stride, rot, mirror == JNI_TRUE, dst.ptr, int(dst.info.width), int(dst.info.height));
    clock_gettime(CLOCK_MONOTONIC, &tf);
    return calcular_ms(ti, tf);
}

JNIEXPORT void JNICALL Java_com_arqui_chromakey_MainActivity_nativePrepareBackground(
    JNIEnv* env, jobject, jobject srcOrNull, jobject dstBmp, jint presetId) {
    BitmapLock dst(env, dstBmp); if (!dst.ok()) return;
    BitmapLock src(env, srcOrNull);
    if (src.ok()) escalar_nearest(src.ptr, int(src.info.width), int(src.info.height), dst.ptr, int(dst.info.width), int(dst.info.height), true);
    else          generar_fondo_predefinido(dst.ptr, int(dst.info.width), int(dst.info.height), presetId);
}

JNIEXPORT jdouble JNICALL Java_com_arqui_chromakey_MainActivity_nativeGenerateDemoFrame(
    JNIEnv* env, jobject, jobject fgBmp, jint kr, jint kg, jint kb, jint frameIdx) {
    timespec ti, tf; clock_gettime(CLOCK_MONOTONIC, &ti);
    BitmapLock fg(env, fgBmp); if (!fg.ok()) return -1.0;
    generar_cuadro_demo(fg.ptr, int(fg.info.width), int(fg.info.height), uint8_t(clamp(int(kr),0,255)), uint8_t(clamp(int(kg),0,255)), uint8_t(clamp(int(kb),0,255)), frameIdx);
    clock_gettime(CLOCK_MONOTONIC, &tf);
    return calcular_ms(ti, tf);
}

JNIEXPORT jint JNICALL Java_com_arqui_chromakey_MainActivity_nativeSampleColorC0(
    JNIEnv* env, jobject, jobject origBmp, jint cx, jint cy) {
    BitmapLock orig(env, origBmp); if (!orig.ok()) return -1;
    int w = int(orig.info.width), h = int(orig.info.height);
    if (cx < 0 || cx >= w || cy < 0 || cy >= h) return -1;
    int sr = 0, sg = 0, sb = 0, cnt = 0;
    for (int dy = -1; dy <= 1; dy++) for (int dx = -1; dx <= 1; dx++) {
        int i = (clamp(int(cy) + dy, 0, h - 1) * w + clamp(int(cx) + dx, 0, w - 1)) * 4;
        sr += orig.ptr[i]; sg += orig.ptr[i + 1]; sb += orig.ptr[i + 2]; cnt++;
    }
    return ((sr / cnt) << 16) | ((sg / cnt) << 8) | (sb / cnt);
}

JNIEXPORT jboolean JNICALL Java_com_arqui_chromakey_MainActivity_nativeProcessChromaKey(
    JNIEnv* env, jobject, jobject fgB, jobject bgB, jobject outB, jobject maskB,
    jint r0, jint g0, jint b0, jint T, jint T1, jint T2, jint algo, jboolean simd, jboolean mt, jint hilos, jdoubleArray outMs) {
    BitmapLock fg(env, fgB), bg(env, bgB), out(env, outB), mask(env, maskB);
    if (!fg.ok() || !bg.ok() || !out.ok() || !mask.ok() ||
        fg.info.width != bg.info.width || fg.info.height != bg.info.height ||
        fg.info.width != out.info.width || fg.info.height != out.info.height ||
        fg.info.width != mask.info.width || fg.info.height != mask.info.height) return JNI_FALSE;
    ChromaParametros p{uint8_t(r0), uint8_t(g0), uint8_t(b0), uint32_t(max(0, int(T))), uint32_t(max(0, int(T1))), uint32_t(max(0, int(T2))), algo};
    ResultadoProceso r = ejecutar_chroma_key(fg.ptr, bg.ptr, out.ptr, mask.ptr, int(fg.info.width * fg.info.height), p, simd == JNI_TRUE, mt == JNI_TRUE, hilos);
    if (outMs && env->GetArrayLength(outMs) >= 1) env->SetDoubleArrayRegion(outMs, 0, 1, &r.algo_ms);
    return JNI_TRUE;
}

JNIEXPORT jobjectArray JNICALL Java_com_arqui_chromakey_MainActivity_nativeRunBenchmarkSuite(
    JNIEnv* env, jobject, jobject fgB, jobject bgB, jint r0, jint g0, jint b0,
    jint T, jint T1, jint T2, jint algo, jboolean ambos) {
    ChromaParametros p{uint8_t(r0), uint8_t(g0), uint8_t(b0), uint32_t(max(0, int(T))), uint32_t(max(0, int(T1))), uint32_t(max(0, int(T2))), algo};
    BitmapLock fg(env, fgB), bg(env, bgB);
    int bw = (fg.ok() && bg.ok() && fg.info.width == bg.info.width && fg.info.height == bg.info.height) ? int(fg.info.width) : 0;
    int bh = bw > 0 ? int(fg.info.height) : 0;
    auto list = ejecutar_suite_benchmark(bw ? fg.ptr : nullptr, bw ? bg.ptr : nullptr, bw, bh, p,
                                         {{640, 480}, {1280, 720}, {1920, 1080}}, {1, 2, 4, 8}, ambos == JNI_TRUE, 2, 8);
    string tbl, csv, chart;
    formatear_reporte(list, tbl, csv, chart);
    jobjectArray out = env->NewObjectArray(3, env->FindClass("java/lang/String"), nullptr);
    env->SetObjectArrayElement(out, 0, env->NewStringUTF(tbl.c_str()));
    env->SetObjectArrayElement(out, 1, env->NewStringUTF(csv.c_str()));
    env->SetObjectArrayElement(out, 2, env->NewStringUTF(chart.c_str()));
    return out;
}

} // extern "C"

#else
#include <cassert>
#include <iostream>
int main() {
    cout << "Backend SIMD: " << obtener_backend_simd() << "\n";
    ChromaParametros p{0, 200, 50, 50, 30, 70, ALGO_BINARIO};
    vector<uint8_t> fg0 = {0,200,50,255, 10,170,90,255, 30,160,50,255};
    vector<uint8_t> bg0 = {220,10,15,255, 100,100,100,255, 40,80,120,255}, o0(12), m0(12);
    ejecutar_chroma_key(fg0.data(), bg0.data(), o0.data(), m0.data(), 3, p, false, false, 1);
    assert(o0[0] == 220 && m0[0] == 0 && o0[4] == 10 && m0[4] == 255 && o0[8] == 40 && m0[8] == 0);
    p.algoritmo = ALGO_GRADUAL;
    ejecutar_chroma_key(fg0.data(), bg0.data(), o0.data(), m0.data(), 3, p, false, false, 1);
    assert(m0[0] == 0 && o0[4] == 62 && abs(int(m0[4]) - 108) <= 1);
    for (int algo : {ALGO_BINARIO, ALGO_GRADUAL}) {
        p = {20, 185, 45, 90, 55, 135, algo};
        for (int n : {1, 3, 15, 16, 17, 31, 65, 1023, 854 * 480 + 7}) {
            vector<uint8_t> fg(n*4), bg(n*4), rO(n*4), rM(n*4), tO(n*4), tM(n*4);
            for (int i = 0; i < n; i++) {
                fg[i*4]=(i*37+11)%256; fg[i*4+1]=(i*73+165)%256; fg[i*4+2]=(i*19+53)%256; fg[i*4+3]=255;
                bg[i*4]=(i*59+23)%256; bg[i*4+1]=(i*13+97)%256;  bg[i*4+2]=(i*101+41)%256; bg[i*4+3]=255;
            }
            ejecutar_chroma_key(fg.data(), bg.data(), rO.data(), rM.data(), n, p, false, false, 1);
            ejecutar_chroma_key(fg.data(), bg.data(), tO.data(), tM.data(), n, p, true, false, 1);
            assert(comparar_resultados(rO.data(), rM.data(), tO.data(), tM.data(), n).equivalente);
            for (int t : {1, 2, 4, 8}) {
                ejecutar_chroma_key(fg.data(), bg.data(), tO.data(), tM.data(), n, p, false, true, t);
                assert(comparar_resultados(rO.data(), rM.data(), tO.data(), tM.data(), n).max_diff_salida == 0);
                ejecutar_chroma_key(fg.data(), bg.data(), tO.data(), tM.data(), n, p, true, true, t);
                assert(comparar_resultados(rO.data(), rM.data(), tO.data(), tM.data(), n).equivalente);
            }
        }
    }
    auto res = ejecutar_suite_benchmark(nullptr, nullptr, 0, 0, p, {{640, 480}}, {1, 2, 4}, true, 1, 3);
    string tbl, csv, ch; formatear_reporte(res, tbl, csv, ch);
    assert(!tbl.empty() && !csv.empty() && !ch.empty());
    cout << "ALL C++ CHROMA KEY TESTS PASSED!\n";
    return 0;
}
#endif
