/******************************************************************************/
/* Copyright (c) 2013-2026 VectorChief (at github, bitbucket, sourceforge)    */
/* Distributed under the MIT software license, see the accompanying           */
/* file COPYING or http://www.opensource.org/licenses/mit-license.php         */
/******************************************************************************/

#ifndef RT_RTARCH_PQF_128X1V2_H
#define RT_RTARCH_PQF_128X1V2_H

/******************************************************************************/
/*********************************   LEGEND   *********************************/
/******************************************************************************/

/*
 * rtarch_pQF_128x1v2.h: Implementation of POWER fp128 VSX3 instructions.
 *
 * This file is a part of the unified SIMD assembler framework (rtarch.h)
 * and contains architecture-specific extensions
 * outside of the common assembler core.
 *
 * Recommended naming scheme for instructions:
 *
 * cmdv*_rx - applies [cmd] to scalar-fp128: [r]egister (one operand)
 * cmdv*_rr - applies [cmd] to scalar-fp128: [r]egister from [r]egister
 *
 * cmdv*_rm - applies [cmd] to scalar-fp128: [r]egister from [m]emory
 * cmdv*_ld - applies [cmd] to scalar-fp128: as above (friendly alias)
 *
 * cmd*x_** - applies [cmd] to SIMD/BASE unsigned integer args, [x] - default
 * cmd*n_** - applies [cmd] to SIMD/BASE   signed integer args, [n] - negatable
 * cmd*s_** - applies [cmd] to SIMD/ELEM floating point   args, [s] - scalable
 *
 * Note, when using fixed-data-size 128/256-bit SIMD subsets simultaneously
 * upper 128-bit halves of full 256-bit SIMD registers may end up undefined.
 * On RISC targets they remain unchanged, while on x86-AVX they are zeroed.
 * This happens when registers written in 128-bit subset are then used/read
 * from within 256-bit subset. The same rule applies to mixing with 512-bit
 * and wider vectors. Use of scalars may leave respective vector registers
 * undefined, as seen from the perspective of any particular vector subset.
 *
 * 256-bit vectors used with wider subsets may not be compatible with regards
 * to memory loads/stores when mixed in the code. It means that data loaded
 * with wider vector and stored within 256-bit subset at the same address may
 * result in changing the initial representation in memory. The same can be
 * said about mixing vector and scalar subsets. Scalars can be completely
 * detached on some architectures. Use elm*x_st to store 1st vector element.
 * 128-bit vectors should be memory-compatible with any wider vector subset.
 *
 * Handling of NaNs in the floating point pipeline may not be consistent
 * across different architectures. Avoid NaNs entering the data flow by using
 * masking or control flow instructions. Apply special care when dealing with
 * floating point compare and min/max input/output. The result of floating point
 * compare instructions can be considered a -QNaN, though it is also interpreted
 * as integer -1 and is often treated as a mask. Most arithmetic instructions
 * should propagate QNaNs unchanged, however this behavior hasn't been tested.
 *
 * Note, that instruction subsets operating on vectors of different length
 * may support different number of SIMD registers, therefore mixing them
 * in the same code needs to be done with register awareness in mind.
 * For example, AVX-512 supports 32 SIMD registers, while AVX2 only has 16,
 * as does 256-bit paired subset on ARMv8, while 128-bit and SVE have 32.
 * These numbers should be consistent across architectures if properly
 * mapped to SIMD target mask presented in rtzero.h (compatibility layer).
 *
 * Interpretation of instruction parameters:
 *
 * upper-case params have triplet structure and require W to pass-forward
 * lower-case params are singular and can be used/passed as such directly
 *
 * XD - SIMD register serving as destination only, if present
 * XG - SIMD register serving as destination and first source
 * XS - SIMD register serving as second source (first if any)
 * XT - SIMD register serving as third source (second if any)
 *
 * RD - BASE register serving as destination only, if present
 * RG - BASE register serving as destination and first source
 * RS - BASE register serving as second source (first if any)
 * RT - BASE register serving as third source (second if any)
 *
 * MD - BASE addressing mode (Oeax, M***, I***) (memory-dest)
 * MG - BASE addressing mode (Oeax, M***, I***) (memory-dsrc)
 * MS - BASE addressing mode (Oeax, M***, I***) (memory-src2)
 * MT - BASE addressing mode (Oeax, M***, I***) (memory-src3)
 *
 * DD - displacement value (DP, DF, DG, DH, DV) (memory-dest)
 * DG - displacement value (DP, DF, DG, DH, DV) (memory-dsrc)
 * DS - displacement value (DP, DF, DG, DH, DV) (memory-src2)
 * DT - displacement value (DP, DF, DG, DH, DV) (memory-src3)
 *
 * IS - immediate value (is used as a second or first source)
 * IT - immediate value (is used as a third or second source)
 */

/******************************************************************************/
/********************************   INTERNAL   ********************************/
/******************************************************************************/

#if (defined RT_SIMD_CODE)

#if (RT_128X1 == 2 || RT_128X1 == 8)

/******************************************************************************/
/********************************   EXTERNAL   ********************************/
/******************************************************************************/

/******************************************************************************/
/**********************************   ELEM   **********************************/
/******************************************************************************/

/****************   scalar quad-precision generic move/logic   ****************/

/* mov (D = S) */

#define movvx_rr(XD, XS)                                                    \
        EMITW(0xF0000497 | MXM(REG(XD), REG(XS), REG(XS)))

#define movvx_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), C2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(REG(XD), MOD(MS), VAL(DS), B2(DS), P2(DS)))

#define movvx_st(XS, MD, DD)                                                \
        AUW(SIB(MD),  EMPTY,  EMPTY,    MOD(MD), VAL(DD), C2(DD), EMPTY2)   \
        EMITW(0x00000000 | MPM(REG(XS), MOD(MD), VAL(DD), B2(DD), O2(DD)))

/* mmv (G = G mask-merge S) where (mask-elem: 0 keeps G, -1 picks S)
 * uses Xmm0 implicitly as a mask register, destroys Xmm0, 0-masked XS elems */

#define mmvvx_rr(XG, XS)                                                    \
        EMITW(0xF000003F | MXM(REG(XG), REG(XG), REG(XS)))

#define mmvvx_ld(XG, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), C2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B2(DS), P2(DS)))  \
        EMITW(0xF000003F | MXM(REG(XG), REG(XG), TmmM))

#define mmvvx_st(XS, MG, DG)                                                \
        AUW(SIB(MG),  EMPTY,  EMPTY,    MOD(MG), VAL(DG), C2(DG), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MG), VAL(DG), B2(DG), P2(DG)))  \
        EMITW(0xF000003F | MXM(TmmM,    TmmM,    REG(XS)))                  \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MG), VAL(DG), B2(DG), O2(DG)))

/* and (G = G & S), (D = S & T) if (#D != #T) */

#define andvx_rr(XG, XS)                                                    \
        andvx3rr(W(XG), W(XG), W(XS))

#define andvx_ld(XG, MS, DS)                                                \
        andvx3ld(W(XG), W(XG), W(MS), W(DS))

#define andvx3rr(XD, XS, XT)                                                \
        EMITW(0xF0000417 | MXM(REG(XD), REG(XS), REG(XT)))

#define andvx3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0xF0000417 | MXM(REG(XD), REG(XS), TmmM))

/* ann (G = ~G & S), (D = ~S & T) if (#D != #T) */

#define annvx_rr(XG, XS)                                                    \
        annvx3rr(W(XG), W(XG), W(XS))

#define annvx_ld(XG, MS, DS)                                                \
        annvx3ld(W(XG), W(XG), W(MS), W(DS))

#define annvx3rr(XD, XS, XT)                                                \
        EMITW(0xF0000457 | MXM(REG(XD), REG(XT), REG(XS)))

#define annvx3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0xF0000457 | MXM(REG(XD), TmmM,    REG(XS)))

/* orr (G = G | S), (D = S | T) if (#D != #T) */

#define orrvx_rr(XG, XS)                                                    \
        orrvx3rr(W(XG), W(XG), W(XS))

#define orrvx_ld(XG, MS, DS)                                                \
        orrvx3ld(W(XG), W(XG), W(MS), W(DS))

#define orrvx3rr(XD, XS, XT)                                                \
        EMITW(0xF0000497 | MXM(REG(XD), REG(XS), REG(XT)))

#define orrvx3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0xF0000497 | MXM(REG(XD), REG(XS), TmmM))

/* orn (G = ~G | S), (D = ~S | T) if (#D != #T) */

#define ornvx_rr(XG, XS)                                                    \
        ornvx3rr(W(XG), W(XG), W(XS))

#define ornvx_ld(XG, MS, DS)                                                \
        ornvx3ld(W(XG), W(XG), W(MS), W(DS))

#define ornvx3rr(XD, XS, XT)                                                \
        EMITW(0xF0000557 | MXM(REG(XD), REG(XT), REG(XS)))

#define ornvx3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0xF0000557 | MXM(REG(XD), TmmM,    REG(XS)))

/* xor (G = G ^ S), (D = S ^ T) if (#D != #T) */

#define xorvx_rr(XG, XS)                                                    \
        xorvx3rr(W(XG), W(XG), W(XS))

#define xorvx_ld(XG, MS, DS)                                                \
        xorvx3ld(W(XG), W(XG), W(MS), W(DS))

#define xorvx3rr(XD, XS, XT)                                                \
        EMITW(0xF00004D7 | MXM(REG(XD), REG(XS), REG(XT)))

#define xorvx3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0xF00004D7 | MXM(REG(XD), REG(XS), TmmM))

/* not (G = ~G), (D = ~S) */

#define notvx_rx(XG)                                                        \
        notvx_rr(W(XG), W(XG))

#define notvx_rr(XD, XS)                                                    \
        EMITW(0xF0000517 | MXM(REG(XD), REG(XS), REG(XS)))

/*************   scalar quad-precision floating-point arithmetic   ************/

/* neg (G = -G), (D = -S) */

#define negvs_rx(XG)                                                        \
        negvs_rr(W(XG), W(XG))

#define negvs_rr(XD, XS)                                                    \
        EMITW(0xFC000648 | MXM(REG(XD), 0x10,    REG(XS)))

/* add (G = G + S), (D = S + T) if (#D != #T) */

#define addvs_rr(XG, XS)                                                    \
        addvs3rr(W(XG), W(XG), W(XS))

#define addvs_ld(XG, MS, DS)                                                \
        addvs3ld(W(XG), W(XG), W(MS), W(DS))

#define addvs3rr(XD, XS, XT)                                                \
        EMITW(0xFC000008 | MXM(REG(XD), REG(XS), REG(XT)))

#define addvs3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0xFC000008 | MXM(REG(XD), REG(XS), TmmM))

/* sub (G = G - S), (D = S - T) if (#D != #T) */

#define subvs_rr(XG, XS)                                                    \
        subvs3rr(W(XG), W(XG), W(XS))

#define subvs_ld(XG, MS, DS)                                                \
        subvs3ld(W(XG), W(XG), W(MS), W(DS))

#define subvs3rr(XD, XS, XT)                                                \
        EMITW(0xFC000408 | MXM(REG(XD), REG(XS), REG(XT)))

#define subvs3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0xFC000408 | MXM(REG(XD), REG(XS), TmmM))

/* mul (G = G * S), (D = S * T) if (#D != #T) */

#define mulvs_rr(XG, XS)                                                    \
        mulvs3rr(W(XG), W(XG), W(XS))

#define mulvs_ld(XG, MS, DS)                                                \
        mulvs3ld(W(XG), W(XG), W(MS), W(DS))

#define mulvs3rr(XD, XS, XT)                                                \
        EMITW(0xFC000048 | MXM(REG(XD), REG(XS), REG(XT)))

#define mulvs3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0xFC000048 | MXM(REG(XD), REG(XS), TmmM))

/* div (G = G / S), (D = S / T) if (#D != #T) and on ARMv7 if (#D != #S) */

#define divvs_rr(XG, XS)                                                    \
        divvs3rr(W(XG), W(XG), W(XS))

#define divvs_ld(XG, MS, DS)                                                \
        divvs3ld(W(XG), W(XG), W(MS), W(DS))

#define divvs3rr(XD, XS, XT)                                                \
        EMITW(0xFC000448 | MXM(REG(XD), REG(XS), REG(XT)))

#define divvs3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0xFC000448 | MXM(REG(XD), REG(XS), TmmM))

/* sqr (D = sqrt S) */

#define sqrvs_rr(XD, XS)                                                    \
        EMITW(0xFC000648 | MXM(REG(XD), 0x1B,    REG(XS)))

#define sqrvs_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), C2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B2(DS), P2(DS)))  \
        EMITW(0xFC000648 | MXM(REG(XD), 0x1B,    TmmM))

/* fma (G = G + S * T) if (#G != #S && #G != #T)
 * NOTE: x87 fpu-fallbacks for fma/fms use round-to-nearest mode by default,
 * enable RT_SIMD_COMPAT_FMR for current SIMD rounding mode to be honoured */

#if RT_SIMD_COMPAT_FMA <= 1

#define fmavs_rr(XG, XS, XT)                                                \
        EMITW(0xFC000308 | MXM(REG(XG), REG(XS), REG(XT)))

#define fmavs_ld(XG, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0xFC000308 | MXM(REG(XG), REG(XS), TmmM))

#endif /* RT_SIMD_COMPAT_FMA */

#if RT_SIMD_COMPAT_FMA == 2

#define fmavs_rr(XG, XS, XT)                                                \
        movvx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulvs_rr(W(XS), W(XT))                                              \
        addvs_rr(W(XG), W(XS))                                              \
        movvx_ld(W(XS), Mebp, inf_SCR01(0))

#define fmavs_ld(XG, XS, MT, DT)                                            \
        movvx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulvs_ld(W(XS), W(MT), W(DT))                                       \
        addvs_rr(W(XG), W(XS))                                              \
        movvx_ld(W(XS), Mebp, inf_SCR01(0))

#endif /* RT_SIMD_COMPAT_FMA */

#define fmavs3rr(XG, XS, XT)                                                \
        fmavs_rr(W(XG), W(XS), W(XT))

#define fmavs3ld(XG, XS, MT, DT)                                            \
        fmavs_ld(W(XG), W(XS), W(MT), W(DT))

/* fms (G = G - S * T) if (#G != #S && #G != #T)
 * NOTE: due to final negation being outside of rounding on all POWER systems
 * only symmetric rounding modes (RN, RZ) are compatible across all targets */

#if RT_SIMD_COMPAT_FMS <= 1

#define fmsvs_rr(XG, XS, XT)                                                \
        EMITW(0xFC0003C8 | MXM(REG(XG), REG(XS), REG(XT)))

#define fmsvs_ld(XG, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0xFC0003C8 | MXM(REG(XG), REG(XS), TmmM))

#endif /* RT_SIMD_COMPAT_FMS */

#if RT_SIMD_COMPAT_FMS == 2

#define fmsvs_rr(XG, XS, XT)                                                \
        movvx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulvs_rr(W(XS), W(XT))                                              \
        subvs_rr(W(XG), W(XS))                                              \
        movvx_ld(W(XS), Mebp, inf_SCR01(0))

#define fmsvs_ld(XG, XS, MT, DT)                                            \
        movvx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulvs_ld(W(XS), W(MT), W(DT))                                       \
        subvs_rr(W(XG), W(XS))                                              \
        movvx_ld(W(XS), Mebp, inf_SCR01(0))

#endif /* RT_SIMD_COMPAT_FMS */

#define fmsvs3rr(XG, XS, XT)                                                \
        fmsvs_rr(W(XG), W(XS), W(XT))

#define fmsvs3ld(XG, XS, MT, DT)                                            \
        fmsvs_ld(W(XG), W(XS), W(MT), W(DT))

/**************   scalar quad-precision floating-point compare   **************/

#if RT_P64 >= 10 /* only on P10 and beyond */

/* min (G = G < S ? G : S), (D = S < T ? S : T) if (#D != #T) */

#define minvs_rr(XG, XS)                                                    \
        minvs3rr(W(XG), W(XG), W(XS))

#define minvs_ld(XG, MS, DS)                                                \
        minvs3ld(W(XG), W(XG), W(MS), W(DS))

#define minvs3rr(XD, XS, XT)                                                \
        EMITW(0xFC0005C8 | MXM(REG(XD), REG(XS), REG(XT)))

#define minvs3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0xFC0005C8 | MXM(REG(XD), REG(XS), TmmM))

/* max (G = G > S ? G : S), (D = S > T ? S : T) if (#D != #T) */

#define maxvs_rr(XG, XS)                                                    \
        maxvs3rr(W(XG), W(XG), W(XS))

#define maxvs_ld(XG, MS, DS)                                                \
        maxvs3ld(W(XG), W(XG), W(MS), W(DS))

#define maxvs3rr(XD, XS, XT)                                                \
        EMITW(0xFC000548 | MXM(REG(XD), REG(XS), REG(XT)))

#define maxvs3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0xFC000548 | MXM(REG(XD), REG(XS), TmmM))

/* ceq (G = G == S ? -1 : 0), (D = S == T ? -1 : 0) if (#D != #T) */

#define ceqvs_rr(XG, XS)                                                    \
        ceqvs3rr(W(XG), W(XG), W(XS))

#define ceqvs_ld(XG, MS, DS)                                                \
        ceqvs3ld(W(XG), W(XG), W(MS), W(DS))

#define ceqvs3rr(XD, XS, XT)                                                \
        EMITW(0xFC000088 | MXM(REG(XD), REG(XS), REG(XT)))

#define ceqvs3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0xFC000088 | MXM(REG(XD), REG(XS), TmmM))

/* cne (G = G != S ? -1 : 0), (D = S != T ? -1 : 0) if (#D != #T) */

#define cnevs_rr(XG, XS)                                                    \
        cnevs3rr(W(XG), W(XG), W(XS))

#define cnevs_ld(XG, MS, DS)                                                \
        cnevs3ld(W(XG), W(XG), W(MS), W(DS))

#define cnevs3rr(XD, XS, XT)                                                \
        EMITW(0xFC000088 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0xF0000517 | MXM(REG(XD), REG(XD), REG(XD)))

#define cnevs3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0xFC000088 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0xF0000517 | MXM(REG(XD), REG(XD), REG(XD)))

/* clt (G = G < S ? -1 : 0), (D = S < T ? -1 : 0) if (#D != #T) */

#define cltvs_rr(XG, XS)                                                    \
        cltvs3rr(W(XG), W(XG), W(XS))

#define cltvs_ld(XG, MS, DS)                                                \
        cltvs3ld(W(XG), W(XG), W(MS), W(DS))

#define cltvs3rr(XD, XS, XT)                                                \
        EMITW(0xFC0001C8 | MXM(REG(XD), REG(XT), REG(XS)))

#define cltvs3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0xFC0001C8 | MXM(REG(XD), TmmM,    REG(XS)))

/* cle (G = G <= S ? -1 : 0), (D = S <= T ? -1 : 0) if (#D != #T) */

#define clevs_rr(XG, XS)                                                    \
        clevs3rr(W(XG), W(XG), W(XS))

#define clevs_ld(XG, MS, DS)                                                \
        clevs3ld(W(XG), W(XG), W(MS), W(DS))

#define clevs3rr(XD, XS, XT)                                                \
        EMITW(0xFC000188 | MXM(REG(XD), REG(XT), REG(XS)))

#define clevs3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0xFC000188 | MXM(REG(XD), TmmM,    REG(XS)))

/* cgt (G = G > S ? -1 : 0), (D = S > T ? -1 : 0) if (#D != #T) */

#define cgtvs_rr(XG, XS)                                                    \
        cgtvs3rr(W(XG), W(XG), W(XS))

#define cgtvs_ld(XG, MS, DS)                                                \
        cgtvs3ld(W(XG), W(XG), W(MS), W(DS))

#define cgtvs3rr(XD, XS, XT)                                                \
        EMITW(0xFC0001C8 | MXM(REG(XD), REG(XS), REG(XT)))

#define cgtvs3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0xFC0001C8 | MXM(REG(XD), REG(XS), TmmM))

/* cge (G = G >= S ? -1 : 0), (D = S >= T ? -1 : 0) if (#D != #T) */

#define cgevs_rr(XG, XS)                                                    \
        cgevs3rr(W(XG), W(XG), W(XS))

#define cgevs_ld(XG, MS, DS)                                                \
        cgevs3ld(W(XG), W(XG), W(MS), W(DS))

#define cgevs3rr(XD, XS, XT)                                                \
        EMITW(0xFC000188 | MXM(REG(XD), REG(XS), REG(XT)))

#define cgevs3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0xFC000188 | MXM(REG(XD), REG(XS), TmmM))

#endif /* RT_P64 >= 10 */

/* mkj (jump to lb) if (S satisfies mask condition) */

#define RT_SIMD_MASK_NONE00_128  MN00_128   /* none satisfy the condition */
#define RT_SIMD_MASK_FULL00_128  MF00_128   /*  all satisfy the condition */

/* #define S0(mask)    S1(mask)            (defined in 32_128-bit header) */
/* #define S1(mask)    S##mask             (defined in 32_128-bit header) */

#define SMN00_128(xs, lb) /* not portable, do not use outside */            \
        ASM_BEG ASM_OP2(beq, cr6, lb) ASM_END

#define SMF00_128(xs, lb) /* not portable, do not use outside */            \
        ASM_BEG ASM_OP2(blt, cr6, lb) ASM_END

#define mkjvx_rx(XS, mask, lb)   /* destroys Reax, if S == mask jump lb */  \
        EMITW(0x1000038C | MXM(TmmQ,    0x1F,    0x00))                     \
        EMITW(0x100004C7 | MXM(REG(XS), REG(XS), TmmQ))                     \
        AUW(EMPTY, EMPTY, EMPTY, EMPTY, lb,                                 \
        S0(RT_SIMD_MASK_##mask##00_128), EMPTY2)

/**************   scalar quad-precision floating-point convert   **************/

/* cvz (D = fp-to-signed-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks)
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit signed int range */

#define rnzvs_rr(XD, XS)     /* round towards zero */                       \
        EMITW(0xFC00020A | MXM(REG(XD), 0x01,    REG(XS)))

#define rnzvs_ld(XD, MS, DS) /* round towards zero */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), C2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B2(DS), P2(DS)))  \
        EMITW(0xFC00020A | MXM(REG(XD), 0x01,    TmmM))

#if RT_P64 >= 10 /* only on P10 and beyond */

#define cvzvs_rr(XD, XS)     /* round towards zero */                       \
        EMITW(0xFC000688 | MXM(REG(XD), 0x08,    REG(XS)))

#define cvzvs_ld(XD, MS, DS) /* round towards zero */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), C2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B2(DS), P2(DS)))  \
        EMITW(0xFC000688 | MXM(REG(XD), 0x08,    TmmM))

#endif /* RT_P64 >= 10 */

/* cvp (D = fp-to-signed-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit signed int range */

#define rnpvs_rr(XD, XS)     /* round towards +inf */                       \
        EMITW(0xFC00040A | MXM(REG(XD), 0x01,    REG(XS)))

#define rnpvs_ld(XD, MS, DS) /* round towards +inf */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), C2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B2(DS), P2(DS)))  \
        EMITW(0xFC00040A | MXM(REG(XD), 0x01,    TmmM))

#if RT_P64 >= 10 /* only on P10 and beyond */

#define cvpvs_rr(XD, XS)     /* round towards +inf */                       \
        rnpvs_rr(W(XD), W(XS))                                              \
        cvzvs_rr(W(XD), W(XD))

#define cvpvs_ld(XD, MS, DS) /* round towards +inf */                       \
        rnpvs_ld(W(XD), W(MS), W(DS))                                       \
        cvzvs_rr(W(XD), W(XD))

#endif /* RT_P64 >= 10 */

/* cvm (D = fp-to-signed-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit signed int range */

#define rnmvs_rr(XD, XS)     /* round towards -inf */                       \
        EMITW(0xFC00060A | MXM(REG(XD), 0x01,    REG(XS)))

#define rnmvs_ld(XD, MS, DS) /* round towards -inf */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), C2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B2(DS), P2(DS)))  \
        EMITW(0xFC00060A | MXM(REG(XD), 0x01,    TmmM))

#if RT_P64 >= 10 /* only on P10 and beyond */

#define cvmvs_rr(XD, XS)     /* round towards -inf */                       \
        rnmvs_rr(W(XD), W(XS))                                              \
        cvzvs_rr(W(XD), W(XD))

#define cvmvs_ld(XD, MS, DS) /* round towards -inf */                       \
        rnmvs_ld(W(XD), W(MS), W(DS))                                       \
        cvzvs_rr(W(XD), W(XD))

#endif /* RT_P64 >= 10 */

/* cvn (D = fp-to-signed-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit signed int range */

#define rnnvs_rr(XD, XS)     /* round towards near */                       \
        EMITW(0xFC00000A | MXM(REG(XD), 0x01,    REG(XS)))

#define rnnvs_ld(XD, MS, DS) /* round towards near */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), C2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B2(DS), P2(DS)))  \
        EMITW(0xFC00000A | MXM(REG(XD), 0x01,    TmmM))

#if RT_P64 >= 10 /* only on P10 and beyond */

#define cvnvs_rr(XD, XS)     /* round towards near */                       \
        rnnvs_rr(W(XD), W(XS))                                              \
        cvzvs_rr(W(XD), W(XD))

#define cvnvs_ld(XD, MS, DS) /* round towards near */                       \
        rnnvs_ld(W(XD), W(MS), W(DS))                                       \
        cvzvs_rr(W(XD), W(XD))

#endif /* RT_P64 >= 10 */

/* cvt (D = fp-to-signed-int S)
 * rounding mode comes from fp control register (set in FCTRL blocks)
 * NOTE: ROUNDZ is not supported on pre-VSX POWER systems, use cvz
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit signed int range */

#define rndvs_rr(XD, XS)                                                    \
        EMITW(0xFC00060A | MXM(REG(XD), 0x00,    REG(XS)))

#define rndvs_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), C2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B2(DS), P2(DS)))  \
        EMITW(0xFC00060A | MXM(REG(XD), 0x00,    TmmM))

#if RT_P64 >= 10 /* only on P10 and beyond */

#define cvtvs_rr(XD, XS)                                                    \
        rndvs_rr(W(XD), W(XS))                                              \
        cvzvs_rr(W(XD), W(XD))

#define cvtvs_ld(XD, MS, DS)                                                \
        rndvs_ld(W(XD), W(MS), W(DS))                                       \
        cvzvs_rr(W(XD), W(XD))

#endif /* RT_P64 >= 10 */

/* cvr (D = fp-to-signed-int S)
 * rounding mode is encoded directly (cannot be used in FCTRL blocks)
 * NOTE: on targets with full-IEEE SIMD fp-arithmetic the ROUND*_F mode
 * isn't always taken into account when used within full-IEEE ASM block
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit signed int range */

#define rnrvs_rr(XD, XS, mode)                                              \
        EMITW(0xFC00000A | MXM(REG(XD), 0x01,    REG(XS)) |                 \
        (RT_SIMD_MODE_##mode&3) << 9)

#if RT_P64 >= 10 /* only on P10 and beyond */

#define cvrvs_rr(XD, XS, mode)                                              \
        rnrvs_rr(W(XD), W(XS), mode)                                        \
        cvzvs_rr(W(XD), W(XD))

#endif /* RT_P64 >= 10 */

#if RT_P64 >= 10 /* only on P10 and beyond */

/* cvn (D = signed-int-to-fp S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks) */

#define cvnvn_rr(XD, XS)     /* round towards near */                       \
        cvtvn_rr(W(XD), W(XS))

#define cvnvn_ld(XD, MS, DS) /* round towards near */                       \
        cvtvn_ld(W(XD), W(MS), W(DS))

/* cvt (D = signed-int-to-fp S)
 * rounding mode comes from fp control register (set in FCTRL blocks)
 * NOTE: only default ROUNDN is supported on pre-VSX POWER systems */

#define cvtvn_rr(XD, XS)                                                    \
        EMITW(0xFC000688 | MXM(REG(XD), 0x0B,    REG(XS)))

#define cvtvn_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), C2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B2(DS), P2(DS)))  \
        EMITW(0xFC000688 | MXM(REG(XD), 0x0B,    TmmM))

/* cvn (D = unsigned-int-to-fp S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks) */

#define cvnvx_rr(XD, XS)     /* round towards near */                       \
        cvtvx_rr(W(XD), W(XS))

#define cvnvx_ld(XD, MS, DS) /* round towards near */                       \
        cvtvx_ld(W(XD), W(MS), W(DS))

/* cvt (D = unsigned-int-to-fp S)
 * rounding mode comes from fp control register (set in FCTRL blocks)
 * NOTE: only default ROUNDN is supported on pre-VSX POWER systems */

#define cvtvx_rr(XD, XS)                                                    \
        EMITW(0xFC000688 | MXM(REG(XD), 0x03,    REG(XS)))

#define cvtvx_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), C2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B2(DS), P2(DS)))  \
        EMITW(0xFC000688 | MXM(REG(XD), 0x03,    TmmM))

#endif /* RT_P64 >= 10 */

/* cuz (D = fp-to-unsigned-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks)
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit unsigned int range */

#define ruzvs_rr(XD, XS)     /* round towards zero */                       \
        EMITW(0xFC00020A | MXM(REG(XD), 0x01,    REG(XS)))

#define ruzvs_ld(XD, MS, DS) /* round towards zero */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), C2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B2(DS), P2(DS)))  \
        EMITW(0xFC00020A | MXM(REG(XD), 0x01,    TmmM))

#if RT_P64 >= 10 /* only on P10 and beyond */

#define cuzvs_rr(XD, XS)     /* round towards zero */                       \
        EMITW(0xFC000688 | MXM(REG(XD), 0x00,    REG(XS)))

#define cuzvs_ld(XD, MS, DS) /* round towards zero */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), C2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B2(DS), P2(DS)))  \
        EMITW(0xFC000688 | MXM(REG(XD), 0x00,    TmmM))

#endif /* RT_P64 >= 10 */

/* cup (D = fp-to-unsigned-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit unsigned int range */

#define rupvs_rr(XD, XS)     /* round towards +inf */                       \
        EMITW(0xFC00040A | MXM(REG(XD), 0x01,    REG(XS)))

#define rupvs_ld(XD, MS, DS) /* round towards +inf */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), C2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B2(DS), P2(DS)))  \
        EMITW(0xFC00040A | MXM(REG(XD), 0x01,    TmmM))

#if RT_P64 >= 10 /* only on P10 and beyond */

#define cupvs_rr(XD, XS)     /* round towards +inf */                       \
        rupvs_rr(W(XD), W(XS))                                              \
        cuzvs_rr(W(XD), W(XD))

#define cupvs_ld(XD, MS, DS) /* round towards +inf */                       \
        rupvs_ld(W(XD), W(MS), W(DS))                                       \
        cuzvs_rr(W(XD), W(XD))

#endif /* RT_P64 >= 10 */

/* cum (D = fp-to-unsigned-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit unsigned int range */

#define rumvs_rr(XD, XS)     /* round towards -inf */                       \
        EMITW(0xFC00060A | MXM(REG(XD), 0x01,    REG(XS)))

#define rumvs_ld(XD, MS, DS) /* round towards -inf */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), C2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B2(DS), P2(DS)))  \
        EMITW(0xFC00060A | MXM(REG(XD), 0x01,    TmmM))

#if RT_P64 >= 10 /* only on P10 and beyond */

#define cumvs_rr(XD, XS)     /* round towards -inf */                       \
        rumvs_rr(W(XD), W(XS))                                              \
        cuzvs_rr(W(XD), W(XD))

#define cumvs_ld(XD, MS, DS) /* round towards -inf */                       \
        rumvs_ld(W(XD), W(MS), W(DS))                                       \
        cuzvs_rr(W(XD), W(XD))

#endif /* RT_P64 >= 10 */

/* cun (D = fp-to-unsigned-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit unsigned int range */

#define runvs_rr(XD, XS)     /* round towards near */                       \
        EMITW(0xFC00000A | MXM(REG(XD), 0x01,    REG(XS)))

#define runvs_ld(XD, MS, DS) /* round towards near */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), C2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B2(DS), P2(DS)))  \
        EMITW(0xFC00000A | MXM(REG(XD), 0x01,    TmmM))

#if RT_P64 >= 10 /* only on P10 and beyond */

#define cunvs_rr(XD, XS)     /* round towards near */                       \
        runvs_rr(W(XD), W(XS))                                              \
        cuzvs_rr(W(XD), W(XD))

#define cunvs_ld(XD, MS, DS) /* round towards near */                       \
        runvs_ld(W(XD), W(MS), W(DS))                                       \
        cuzvs_rr(W(XD), W(XD))

#endif /* RT_P64 >= 10 */

/* cut (D = fp-to-unsigned-int S)
 * rounding mode comes from fp control register (set in FCTRL blocks)
 * NOTE: ROUNDZ is not supported on pre-VSX POWER systems, use cuz
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit unsigned int range */

#define rudvs_rr(XD, XS)                                                    \
        EMITW(0xFC00060A | MXM(REG(XD), 0x00,    REG(XS)))

#define rudvs_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), C2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B2(DS), P2(DS)))  \
        EMITW(0xFC00060A | MXM(REG(XD), 0x00,    TmmM))

#if RT_P64 >= 10 /* only on P10 and beyond */

#define cutvs_rr(XD, XS)                                                    \
        rudvs_rr(W(XD), W(XS))                                              \
        cuzvs_rr(W(XD), W(XD))

#define cutvs_ld(XD, MS, DS)                                                \
        rudvs_ld(W(XD), W(MS), W(DS))                                       \
        cuzvs_rr(W(XD), W(XD))

#endif /* RT_P64 >= 10 */

/* cur (D = fp-to-unsigned-int S)
 * rounding mode is encoded directly (cannot be used in FCTRL blocks)
 * NOTE: on targets with full-IEEE SIMD fp-arithmetic the ROUND*_F mode
 * isn't always taken into account when used within full-IEEE ASM block
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit unsigned int range */

#define rurvs_rr(XD, XS, mode)                                              \
        EMITW(0xFC00000A | MXM(REG(XD), 0x01,    REG(XS)) |                 \
        (RT_SIMD_MODE_##mode&3) << 9)

#if RT_P64 >= 10 /* only on P10 and beyond */

#define curvs_rr(XD, XS, mode)                                              \
        rurvs_rr(W(XD), W(XS), mode)                                        \
        cuzvs_rr(W(XD), W(XD))

#endif /* RT_P64 >= 10 */

/*************   scalar quad-precision integer arithmetic/shifts   ************/

/* add (G = G + S), (D = S + T) if (#D != #T) */

#define addvx_rr(XG, XS)                                                    \
        addvx3rr(W(XG), W(XG), W(XS))

#define addvx_ld(XG, MS, DS)                                                \
        addvx3ld(W(XG), W(XG), W(MS), W(DS))

#define addvx3rr(XD, XS, XT)                                                \
        EMITW(0x10000100 | MXM(REG(XD), REG(XS), REG(XT)))

#define addvx3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0x10000100 | MXM(REG(XD), REG(XS), TmmM))

/* sub (G = G - S), (D = S - T) if (#D != #T) */

#define subvx_rr(XG, XS)                                                    \
        subvx3rr(W(XG), W(XG), W(XS))

#define subvx_ld(XG, MS, DS)                                                \
        subvx3ld(W(XG), W(XG), W(MS), W(DS))

#define subvx3rr(XD, XS, XT)                                                \
        EMITW(0x10000500 | MXM(REG(XD), REG(XS), REG(XT)))

#define subvx3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0x10000500 | MXM(REG(XD), REG(XS), TmmM))

#if RT_P64 >= 10 /* only on P10 and beyond */

/* div (G = G / S), (D = S / T) if (#D != #T), unsigned */

#define divvx_rr(XG, XS)                                                    \
        divvx3rr(W(XG), W(XG), W(XS))

#define divvx_ld(XG, MS, DS)                                                \
        divvx3ld(W(XG), W(XG), W(MS), W(DS))

#define divvx3rr(XD, XS, XT)                                                \
        EMITW(0x1000000B | MXM(REG(XD), REG(XS), REG(XT)))

#define divvx3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0x1000000B | MXM(REG(XD), REG(XS), TmmM))

/* div (G = G / S), (D = S / T) if (#D != #T), signed */

#define divvn_rr(XG, XS)                                                    \
        divvn3rr(W(XG), W(XG), W(XS))

#define divvn_ld(XG, MS, DS)                                                \
        divvn3ld(W(XG), W(XG), W(MS), W(DS))

#define divvn3rr(XD, XS, XT)                                                \
        EMITW(0x1000010B | MXM(REG(XD), REG(XS), REG(XT)))

#define divvn3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0x1000010B | MXM(REG(XD), REG(XS), TmmM))

/* rem (G = G % S), (D = S % T) if (#D != #T), unsigned */

#define remvx_rr(XG, XS)                                                    \
        remvx3rr(W(XG), W(XG), W(XS))

#define remvx_ld(XG, MS, DS)                                                \
        remvx3ld(W(XG), W(XG), W(MS), W(DS))

#define remvx3rr(XD, XS, XT)                                                \
        EMITW(0x1000060B | MXM(REG(XD), REG(XS), REG(XT)))

#define remvx3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0x1000060B | MXM(REG(XD), REG(XS), TmmM))

/* rem (G = G % S), (D = S % T) if (#D != #T), signed */

#define remvn_rr(XG, XS)                                                    \
        remvn3rr(W(XG), W(XG), W(XS))

#define remvn_ld(XG, MS, DS)                                                \
        remvn3ld(W(XG), W(XG), W(MS), W(DS))

#define remvn3rr(XD, XS, XT)                                                \
        EMITW(0x1000070B | MXM(REG(XD), REG(XS), REG(XT)))

#define remvn3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0x1000070B | MXM(REG(XD), REG(XS), TmmM))

#endif /* RT_P64 >= 10 */

/* shl (G = G << S), (D = S << T) if (#D != #T) - plain, unsigned
 * for maximum compatibility: shift count must be modulo elem-size */

#define shlvx_ri(XG, IS)                                                    \
        shlvx3ri(W(XG), W(XG), W(IS))

#define shlvx_ld(XG, MS, DS) /* loads SIMD, uses first elem, rest zeroed */ \
        shlvx3ld(W(XG), W(XG), W(MS), W(DS))

#define shlvx3ri(XD, XS, IT)                                                \
        EMITW(0xF00002D1 | TmmM << 21 | (0x7F & VAL(IT)) << 11)             \
        EMITW(0x1000040C | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x100001C4 | MXM(REG(XD), REG(XS), TmmM))

#define shlvx3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0x1000020C | MXM(TmmM,    0x0F,    TmmM))                     \
        EMITW(0x1000040C | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x100001C4 | MXM(REG(XD), REG(XS), TmmM))

/* shr (G = G >> S), (D = S >> T) if (#D != #T) - plain, unsigned
 * for maximum compatibility: shift count must be modulo elem-size */

#define shrvx_ri(XG, IS)                                                    \
        shrvx3ri(W(XG), W(XG), W(IS))

#define shrvx_ld(XG, MS, DS) /* loads SIMD, uses first elem, rest zeroed */ \
        shrvx3ld(W(XG), W(XG), W(MS), W(DS))

#define shrvx3ri(XD, XS, IT)                                                \
        EMITW(0xF00002D1 | TmmM << 21 | (0x7F & VAL(IT)) << 11)             \
        EMITW(0x1000044C | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x100002C4 | MXM(REG(XD), REG(XS), TmmM))

#define shrvx3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0x1000020C | MXM(TmmM,    0x0F,    TmmM))                     \
        EMITW(0x1000044C | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x100002C4 | MXM(REG(XD), REG(XS), TmmM))

/* svl (G = G << S), (D = S << T) if (#D != #T) - variable, unsigned
 * for maximum compatibility: shift count must be modulo elem-size */

#define svlvx_rr(XG, XS)     /* variable shift with per-elem count */       \
        svlvx3rr(W(XG), W(XG), W(XS))

#define svlvx_ld(XG, MS, DS) /* variable shift with per-elem count */       \
        svlvx3ld(W(XG), W(XG), W(MS), W(DS))

#define svlvx3rr(XD, XS, XT)                                                \
        EMITW(0x1000020C | MXM(TmmM,    0x0F,    REG(XT)))                  \
        EMITW(0x1000040C | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x100001C4 | MXM(REG(XD), REG(XS), TmmM))

#define svlvx3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0x1000020C | MXM(TmmM,    0x0F,    TmmM))                     \
        EMITW(0x1000040C | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x100001C4 | MXM(REG(XD), REG(XS), TmmM))

/* svr (G = G >> S), (D = S >> T) if (#D != #T) - variable, unsigned
 * for maximum compatibility: shift count must be modulo elem-size */

#define svrvx_rr(XG, XS)     /* variable shift with per-elem count */       \
        svrvx3rr(W(XG), W(XG), W(XS))

#define svrvx_ld(XG, MS, DS) /* variable shift with per-elem count */       \
        svrvx3ld(W(XG), W(XG), W(MS), W(DS))

#define svrvx3rr(XD, XS, XT)                                                \
        EMITW(0x1000020C | MXM(TmmM,    0x0F,    REG(XT)))                  \
        EMITW(0x1000044C | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x100002C4 | MXM(REG(XD), REG(XS), TmmM))

#define svrvx3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0x1000020C | MXM(TmmM,    0x0F,    TmmM))                     \
        EMITW(0x1000044C | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x100002C4 | MXM(REG(XD), REG(XS), TmmM))

/*****************   scalar quad-precision integer compare   ******************/

#if RT_P64 >= 10 /* only on P10 and beyond */

/* ceq (G = G == S ? -1 : 0), (D = S == T ? -1 : 0) if (#D != #T) */

#define ceqvx_rr(XG, XS)                                                    \
        ceqvx3rr(W(XG), W(XG), W(XS))

#define ceqvx_ld(XG, MS, DS)                                                \
        ceqvx3ld(W(XG), W(XG), W(MS), W(DS))

#define ceqvx3rr(XD, XS, XT)                                                \
        EMITW(0x100001C7 | MXM(REG(XD), REG(XS), REG(XT)))

#define ceqvx3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0x100001C7 | MXM(REG(XD), REG(XS), TmmM))

/* cne (G = G != S ? -1 : 0), (D = S != T ? -1 : 0) if (#D != #T) */

#define cnevx_rr(XG, XS)                                                    \
        cnevx3rr(W(XG), W(XG), W(XS))

#define cnevx_ld(XG, MS, DS)                                                \
        cnevx3ld(W(XG), W(XG), W(MS), W(DS))

#define cnevx3rr(XD, XS, XT)                                                \
        EMITW(0x100001C7 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x10000504 | MXM(REG(XD), REG(XD), REG(XD)))

#define cnevx3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0x100001C7 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x10000504 | MXM(REG(XD), REG(XD), REG(XD)))

/* clt (G = G < S ? -1 : 0), (D = S < T ? -1 : 0) if (#D != #T), unsigned */

#define cltvx_rr(XG, XS)                                                    \
        cltvx3rr(W(XG), W(XG), W(XS))

#define cltvx_ld(XG, MS, DS)                                                \
        cltvx3ld(W(XG), W(XG), W(MS), W(DS))

#define cltvx3rr(XD, XS, XT)                                                \
        EMITW(0x10000287 | MXM(REG(XD), REG(XT), REG(XS)))

#define cltvx3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0x10000287 | MXM(REG(XD), TmmM,    REG(XS)))

/* clt (G = G < S ? -1 : 0), (D = S < T ? -1 : 0) if (#D != #T), signed */

#define cltvn_rr(XG, XS)                                                    \
        cltvn3rr(W(XG), W(XG), W(XS))

#define cltvn_ld(XG, MS, DS)                                                \
        cltvn3ld(W(XG), W(XG), W(MS), W(DS))

#define cltvn3rr(XD, XS, XT)                                                \
        EMITW(0x10000387 | MXM(REG(XD), REG(XT), REG(XS)))

#define cltvn3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0x10000387 | MXM(REG(XD), TmmM,    REG(XS)))

/* cle (G = G <= S ? -1 : 0), (D = S <= T ? -1 : 0) if (#D != #T), unsigned */

#define clevx_rr(XG, XS)                                                    \
        clevx3rr(W(XG), W(XG), W(XS))

#define clevx_ld(XG, MS, DS)                                                \
        clevx3ld(W(XG), W(XG), W(MS), W(DS))

#define clevx3rr(XD, XS, XT)                                                \
        EMITW(0x10000287 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x10000504 | MXM(REG(XD), REG(XD), REG(XD)))

#define clevx3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0x10000287 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x10000504 | MXM(REG(XD), REG(XD), REG(XD)))

/* cle (G = G <= S ? -1 : 0), (D = S <= T ? -1 : 0) if (#D != #T), signed */

#define clevn_rr(XG, XS)                                                    \
        clevn3rr(W(XG), W(XG), W(XS))

#define clevn_ld(XG, MS, DS)                                                \
        clevn3ld(W(XG), W(XG), W(MS), W(DS))

#define clevn3rr(XD, XS, XT)                                                \
        EMITW(0x10000387 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x10000504 | MXM(REG(XD), REG(XD), REG(XD)))

#define clevn3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0x10000387 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x10000504 | MXM(REG(XD), REG(XD), REG(XD)))

/* cgt (G = G > S ? -1 : 0), (D = S > T ? -1 : 0) if (#D != #T), unsigned */

#define cgtvx_rr(XG, XS)                                                    \
        cgtvx3rr(W(XG), W(XG), W(XS))

#define cgtvx_ld(XG, MS, DS)                                                \
        cgtvx3ld(W(XG), W(XG), W(MS), W(DS))

#define cgtvx3rr(XD, XS, XT)                                                \
        EMITW(0x10000287 | MXM(REG(XD), REG(XS), REG(XT)))

#define cgtvx3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0x10000287 | MXM(REG(XD), REG(XS), TmmM))

/* cgt (G = G > S ? -1 : 0), (D = S > T ? -1 : 0) if (#D != #T), signed */

#define cgtvn_rr(XG, XS)                                                    \
        cgtvn3rr(W(XG), W(XG), W(XS))

#define cgtvn_ld(XG, MS, DS)                                                \
        cgtvn3ld(W(XG), W(XG), W(MS), W(DS))

#define cgtvn3rr(XD, XS, XT)                                                \
        EMITW(0x10000387 | MXM(REG(XD), REG(XS), REG(XT)))

#define cgtvn3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0x10000387 | MXM(REG(XD), REG(XS), TmmM))

/* cge (G = G >= S ? -1 : 0), (D = S >= T ? -1 : 0) if (#D != #T), unsigned */

#define cgevx_rr(XG, XS)                                                    \
        cgevx3rr(W(XG), W(XG), W(XS))

#define cgevx_ld(XG, MS, DS)                                                \
        cgevx3ld(W(XG), W(XG), W(MS), W(DS))

#define cgevx3rr(XD, XS, XT)                                                \
        EMITW(0x10000287 | MXM(REG(XD), REG(XT), REG(XS)))                  \
        EMITW(0x10000504 | MXM(REG(XD), REG(XD), REG(XD)))

#define cgevx3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0x10000287 | MXM(REG(XD), TmmM,    REG(XS)))                  \
        EMITW(0x10000504 | MXM(REG(XD), REG(XD), REG(XD)))

/* cge (G = G >= S ? -1 : 0), (D = S >= T ? -1 : 0) if (#D != #T), signed */

#define cgevn_rr(XG, XS)                                                    \
        cgevn3rr(W(XG), W(XG), W(XS))

#define cgevn_ld(XG, MS, DS)                                                \
        cgevn3ld(W(XG), W(XG), W(MS), W(DS))

#define cgevn3rr(XD, XS, XT)                                                \
        EMITW(0x10000387 | MXM(REG(XD), REG(XT), REG(XS)))                  \
        EMITW(0x10000504 | MXM(REG(XD), REG(XD), REG(XD)))

#define cgevn3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0x10000387 | MXM(REG(XD), TmmM,    REG(XS)))                  \
        EMITW(0x10000504 | MXM(REG(XD), REG(XD), REG(XD)))

#endif /* RT_P64 >= 10 */

/******************************************************************************/
/********************************   INTERNAL   ********************************/
/******************************************************************************/

#endif /* RT_128X1 */

#endif /* RT_SIMD_CODE */

#endif /* RT_RTARCH_PQF_128X1V2_H */

/******************************************************************************/
/******************************************************************************/
/******************************************************************************/
