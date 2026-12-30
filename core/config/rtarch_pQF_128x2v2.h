/******************************************************************************/
/* Copyright (c) 2013-2026 VectorChief (at github, bitbucket, sourceforge)    */
/* Distributed under the MIT software license, see the accompanying           */
/* file COPYING or http://www.opensource.org/licenses/mit-license.php         */
/******************************************************************************/

#ifndef RT_RTARCH_PQF_128X2V2_H
#define RT_RTARCH_PQF_128X2V2_H

/******************************************************************************/
/*********************************   LEGEND   *********************************/
/******************************************************************************/

/*
 * rtarch_pQF_128x2v2.h: Implementation of POWER fp128 VSX3 instruction pairs.
 *
 * This file is a part of the unified SIMD assembler framework (rtarch.h)
 * and contains architecture-specific extensions
 * outside of the common assembler core.
 *
 * Recommended naming scheme for instructions:
 *
 * cmdu*_rx - applies [cmd] to packed-fp128: [r]egister (one operand)
 * cmdu*_rr - applies [cmd] to packed-fp128: [r]egister from [r]egister
 *
 * cmdu*_rm - applies [cmd] to packed-fp128: [r]egister from [m]emory
 * cmdu*_ld - applies [cmd] to packed-fp128: as above (friendly alias)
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

#if (RT_128X2 == 2) && (RT_SIMD_COMPAT_XMM > 0)

/******************************************************************************/
/********************************   EXTERNAL   ********************************/
/******************************************************************************/

/******************************************************************************/
/**********************************   SIMD   **********************************/
/******************************************************************************/

/****************   packed quad-precision generic move/logic   ****************/

/* mov (D = S) */

#define movux_rr(XD, XS)                                                    \
        EMITW(0xF0000497 | MXM(REG(XD), REG(XS), REG(XS)))                  \
        EMITW(0xF0000497 | MXM(RYG(XD), RYG(XS), RYG(XS)))

#define movux_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(REG(XD), MOD(MS), VAL(DS), B4(DS), L2(DS)))  \
        EMITW(0x00000000 | MPM(RYG(XD), MOD(MS), VYL(DS), B4(DS), L2(DS)))

#define movux_st(XS, MD, DD)                                                \
        AUW(SIB(MD),  EMPTY,  EMPTY,    MOD(MD), VAL(DD), A2(DD), EMPTY2)   \
        EMITW(0x00000000 | MPM(REG(XS), MOD(MD), VAL(DD), B4(DD), U2(DD)))  \
        EMITW(0x00000000 | MPM(RYG(XS), MOD(MD), VYL(DD), B4(DD), U2(DD)))

/* mmv (G = G mask-merge S) where (mask-elem: 0 keeps G, -1 picks S)
 * uses Xmm0 implicitly as a mask register, destroys Xmm0, 0-masked XS elems */

#define mmvux_rr(XG, XS)                                                    \
        EMITW(0xF000003F | MXM(REG(XG), REG(XG), REG(XS)))                  \
        EMITW(0xF000043F | MXM(RYG(XG), RYG(XG), RYG(XS)))

#define mmvux_ld(XG, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B4(DS), L2(DS)))  \
        EMITW(0xF000003F | MXM(REG(XG), REG(XG), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VYL(DS), B4(DS), L2(DS)))  \
        EMITW(0xF000043F | MXM(RYG(XG), RYG(XG), TmmM))

#define mmvux_st(XS, MG, DG)                                                \
        AUW(SIB(MG),  EMPTY,  EMPTY,    MOD(MG), VAL(DG), A2(DG), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MG), VAL(DG), B4(DG), L2(DG)))  \
        EMITW(0xF000003F | MXM(TmmM,    TmmM,    REG(XS)))                  \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MG), VAL(DG), B4(DG), U2(DG)))  \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MG), VYL(DG), B4(DG), L2(DG)))  \
        EMITW(0xF000043F | MXM(TmmM,    TmmM,    RYG(XS)))                  \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MG), VYL(DG), B4(DG), U2(DG)))

/* and (G = G & S), (D = S & T) if (#D != #T) */

#define andux_rr(XG, XS)                                                    \
        andux3rr(W(XG), W(XG), W(XS))

#define andux_ld(XG, MS, DS)                                                \
        andux3ld(W(XG), W(XG), W(MS), W(DS))

#define andux3rr(XD, XS, XT)                                                \
        EMITW(0xF0000417 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0xF0000417 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define andux3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0xF0000417 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0xF0000417 | MXM(RYG(XD), RYG(XS), TmmM))

/* ann (G = ~G & S), (D = ~S & T) if (#D != #T) */

#define annux_rr(XG, XS)                                                    \
        annux3rr(W(XG), W(XG), W(XS))

#define annux_ld(XG, MS, DS)                                                \
        annux3ld(W(XG), W(XG), W(MS), W(DS))

#define annux3rr(XD, XS, XT)                                                \
        EMITW(0xF0000457 | MXM(REG(XD), REG(XT), REG(XS)))                  \
        EMITW(0xF0000457 | MXM(RYG(XD), RYG(XT), RYG(XS)))

#define annux3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0xF0000457 | MXM(REG(XD), TmmM,    REG(XS)))                  \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0xF0000457 | MXM(RYG(XD), TmmM,    RYG(XS)))

/* orr (G = G | S), (D = S | T) if (#D != #T) */

#define orrux_rr(XG, XS)                                                    \
        orrux3rr(W(XG), W(XG), W(XS))

#define orrux_ld(XG, MS, DS)                                                \
        orrux3ld(W(XG), W(XG), W(MS), W(DS))

#define orrux3rr(XD, XS, XT)                                                \
        EMITW(0xF0000497 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0xF0000497 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define orrux3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0xF0000497 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0xF0000497 | MXM(RYG(XD), RYG(XS), TmmM))

/* orn (G = ~G | S), (D = ~S | T) if (#D != #T) */

#define ornux_rr(XG, XS)                                                    \
        ornux3rr(W(XG), W(XG), W(XS))

#define ornux_ld(XG, MS, DS)                                                \
        ornux3ld(W(XG), W(XG), W(MS), W(DS))

#define ornux3rr(XD, XS, XT)                                                \
        EMITW(0xF0000557 | MXM(REG(XD), REG(XT), REG(XS)))                  \
        EMITW(0xF0000557 | MXM(RYG(XD), RYG(XT), RYG(XS)))

#define ornux3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0xF0000557 | MXM(REG(XD), TmmM,    REG(XS)))                  \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0xF0000557 | MXM(RYG(XD), TmmM,    RYG(XS)))

/* xor (G = G ^ S), (D = S ^ T) if (#D != #T) */

#define xorux_rr(XG, XS)                                                    \
        xorux3rr(W(XG), W(XG), W(XS))

#define xorux_ld(XG, MS, DS)                                                \
        xorux3ld(W(XG), W(XG), W(MS), W(DS))

#define xorux3rr(XD, XS, XT)                                                \
        EMITW(0xF00004D7 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0xF00004D7 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define xorux3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0xF00004D7 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0xF00004D7 | MXM(RYG(XD), RYG(XS), TmmM))

/* not (G = ~G), (D = ~S) */

#define notux_rx(XG)                                                        \
        notux_rr(W(XG), W(XG))

#define notux_rr(XD, XS)                                                    \
        EMITW(0xF0000517 | MXM(REG(XD), REG(XS), REG(XS)))                  \
        EMITW(0xF0000517 | MXM(RYG(XD), RYG(XS), RYG(XS)))

/*************   packed quad-precision floating-point arithmetic   ************/

/* neg (G = -G), (D = -S) */

#define negus_rx(XG)                                                        \
        negus_rr(W(XG), W(XG))

#define negus_rr(XD, XS)                                                    \
        EMITW(0xFC000648 | MXM(REG(XD), 0x10,    REG(XS)))                  \
        EMITW(0xFC000648 | MXM(RYG(XD), 0x10,    RYG(XS)))

/* add (G = G + S), (D = S + T) if (#D != #T) */

#define addus_rr(XG, XS)                                                    \
        addus3rr(W(XG), W(XG), W(XS))

#define addus_ld(XG, MS, DS)                                                \
        addus3ld(W(XG), W(XG), W(MS), W(DS))

#define addus3rr(XD, XS, XT)                                                \
        EMITW(0xFC000008 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0xFC000008 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define addus3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC000008 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC000008 | MXM(RYG(XD), RYG(XS), TmmM))

/* sub (G = G - S), (D = S - T) if (#D != #T) */

#define subus_rr(XG, XS)                                                    \
        subus3rr(W(XG), W(XG), W(XS))

#define subus_ld(XG, MS, DS)                                                \
        subus3ld(W(XG), W(XG), W(MS), W(DS))

#define subus3rr(XD, XS, XT)                                                \
        EMITW(0xFC000408 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0xFC000408 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define subus3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC000408 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC000408 | MXM(RYG(XD), RYG(XS), TmmM))

/* mul (G = G * S), (D = S * T) if (#D != #T) */

#define mulus_rr(XG, XS)                                                    \
        mulus3rr(W(XG), W(XG), W(XS))

#define mulus_ld(XG, MS, DS)                                                \
        mulus3ld(W(XG), W(XG), W(MS), W(DS))

#define mulus3rr(XD, XS, XT)                                                \
        EMITW(0xFC000048 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0xFC000048 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define mulus3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC000048 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC000048 | MXM(RYG(XD), RYG(XS), TmmM))

/* div (G = G / S), (D = S / T) if (#D != #T) and on ARMv7 if (#D != #S) */

#define divus_rr(XG, XS)                                                    \
        divus3rr(W(XG), W(XG), W(XS))

#define divus_ld(XG, MS, DS)                                                \
        divus3ld(W(XG), W(XG), W(MS), W(DS))

#define divus3rr(XD, XS, XT)                                                \
        EMITW(0xFC000448 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0xFC000448 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define divus3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC000448 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC000448 | MXM(RYG(XD), RYG(XS), TmmM))

/* sqr (D = sqrt S) */

#define sqrus_rr(XD, XS)                                                    \
        EMITW(0xFC000648 | MXM(REG(XD), 0x1B,    REG(XS)))                  \
        EMITW(0xFC000648 | MXM(RYG(XD), 0x1B,    RYG(XS)))

#define sqrus_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC000648 | MXM(REG(XD), 0x1B,    TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VYL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC000648 | MXM(RYG(XD), 0x1B,    TmmM))

/* fma (G = G + S * T) if (#G != #S && #G != #T)
 * NOTE: x87 fpu-fallbacks for fma/fms use round-to-nearest mode by default,
 * enable RT_SIMD_COMPAT_FMR for current SIMD rounding mode to be honoured */

#if RT_SIMD_COMPAT_FMA <= 1

#define fmaus_rr(XG, XS, XT)                                                \
        EMITW(0xFC000308 | MXM(REG(XG), REG(XS), REG(XT)))                  \
        EMITW(0xFC000308 | MXM(RYG(XG), RYG(XS), RYG(XT)))

#define fmaus_ld(XG, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC000308 | MXM(REG(XG), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC000308 | MXM(RYG(XG), RYG(XS), TmmM))

#endif /* RT_SIMD_COMPAT_FMA */

#if RT_SIMD_COMPAT_FMA == 2

#define fmaus_rr(XG, XS, XT)                                                \
        movux_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulus_rr(W(XS), W(XT))                                              \
        addus_rr(W(XG), W(XS))                                              \
        movux_ld(W(XS), Mebp, inf_SCR01(0))

#define fmaus_ld(XG, XS, MT, DT)                                            \
        movux_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulus_ld(W(XS), W(MT), W(DT))                                       \
        addus_rr(W(XG), W(XS))                                              \
        movux_ld(W(XS), Mebp, inf_SCR01(0))

#endif /* RT_SIMD_COMPAT_FMA */

#define fmaus3rr(XG, XS, XT)                                                \
        fmaus_rr(W(XG), W(XS), W(XT))

#define fmaus3ld(XG, XS, MT, DT)                                            \
        fmaus_ld(W(XG), W(XS), W(MT), W(DT))

/* fms (G = G - S * T) if (#G != #S && #G != #T)
 * NOTE: due to final negation being outside of rounding on all POWER systems
 * only symmetric rounding modes (RN, RZ) are compatible across all targets */

#if RT_SIMD_COMPAT_FMS <= 1

#define fmsus_rr(XG, XS, XT)                                                \
        EMITW(0xFC0003C8 | MXM(REG(XG), REG(XS), REG(XT)))                  \
        EMITW(0xFC0003C8 | MXM(RYG(XG), RYG(XS), RYG(XT)))

#define fmsus_ld(XG, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC0003C8 | MXM(REG(XG), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC0003C8 | MXM(RYG(XG), RYG(XS), TmmM))

#endif /* RT_SIMD_COMPAT_FMS */

#if RT_SIMD_COMPAT_FMS == 2

#define fmsus_rr(XG, XS, XT)                                                \
        movux_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulus_rr(W(XS), W(XT))                                              \
        subus_rr(W(XG), W(XS))                                              \
        movux_ld(W(XS), Mebp, inf_SCR01(0))

#define fmsus_ld(XG, XS, MT, DT)                                            \
        movux_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulus_ld(W(XS), W(MT), W(DT))                                       \
        subus_rr(W(XG), W(XS))                                              \
        movux_ld(W(XS), Mebp, inf_SCR01(0))

#endif /* RT_SIMD_COMPAT_FMS */

#define fmsus3rr(XG, XS, XT)                                                \
        fmsus_rr(W(XG), W(XS), W(XT))

#define fmsus3ld(XG, XS, MT, DT)                                            \
        fmsus_ld(W(XG), W(XS), W(MT), W(DT))

/**************   packed quad-precision floating-point compare   **************/

#if RT_P64 >= 10 /* only on P10 and beyond */

/* min (G = G < S ? G : S), (D = S < T ? S : T) if (#D != #T) */

#define minus_rr(XG, XS)                                                    \
        minus3rr(W(XG), W(XG), W(XS))

#define minus_ld(XG, MS, DS)                                                \
        minus3ld(W(XG), W(XG), W(MS), W(DS))

#define minus3rr(XD, XS, XT)                                                \
        EMITW(0xFC0005C8 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0xFC0005C8 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define minus3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC0005C8 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC0005C8 | MXM(RYG(XD), RYG(XS), TmmM))

/* max (G = G > S ? G : S), (D = S > T ? S : T) if (#D != #T) */

#define maxus_rr(XG, XS)                                                    \
        maxus3rr(W(XG), W(XG), W(XS))

#define maxus_ld(XG, MS, DS)                                                \
        maxus3ld(W(XG), W(XG), W(MS), W(DS))

#define maxus3rr(XD, XS, XT)                                                \
        EMITW(0xFC000548 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0xFC000548 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define maxus3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC000548 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC000548 | MXM(RYG(XD), RYG(XS), TmmM))

/* ceq (G = G == S ? -1 : 0), (D = S == T ? -1 : 0) if (#D != #T) */

#define cequs_rr(XG, XS)                                                    \
        cequs3rr(W(XG), W(XG), W(XS))

#define cequs_ld(XG, MS, DS)                                                \
        cequs3ld(W(XG), W(XG), W(MS), W(DS))

#define cequs3rr(XD, XS, XT)                                                \
        EMITW(0xFC000088 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0xFC000088 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define cequs3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC000088 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC000088 | MXM(RYG(XD), RYG(XS), TmmM))

/* cne (G = G != S ? -1 : 0), (D = S != T ? -1 : 0) if (#D != #T) */

#define cneus_rr(XG, XS)                                                    \
        cneus3rr(W(XG), W(XG), W(XS))

#define cneus_ld(XG, MS, DS)                                                \
        cneus3ld(W(XG), W(XG), W(MS), W(DS))

#define cneus3rr(XD, XS, XT)                                                \
        EMITW(0xFC000088 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0xF0000517 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0xFC000088 | MXM(RYG(XD), RYG(XS), RYG(XT)))                  \
        EMITW(0xF0000517 | MXM(RYG(XD), RYG(XD), RYG(XD)))

#define cneus3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC000088 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0xF0000517 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC000088 | MXM(RYG(XD), RYG(XS), TmmM))                     \
        EMITW(0xF0000517 | MXM(RYG(XD), RYG(XD), RYG(XD)))

/* clt (G = G < S ? -1 : 0), (D = S < T ? -1 : 0) if (#D != #T) */

#define cltus_rr(XG, XS)                                                    \
        cltus3rr(W(XG), W(XG), W(XS))

#define cltus_ld(XG, MS, DS)                                                \
        cltus3ld(W(XG), W(XG), W(MS), W(DS))

#define cltus3rr(XD, XS, XT)                                                \
        EMITW(0xFC0001C8 | MXM(REG(XD), REG(XT), REG(XS)))                  \
        EMITW(0xFC0001C8 | MXM(RYG(XD), RYG(XT), RYG(XS)))

#define cltus3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC0001C8 | MXM(REG(XD), TmmM,    REG(XS)))                  \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC0001C8 | MXM(RYG(XD), TmmM,    RYG(XS)))

/* cle (G = G <= S ? -1 : 0), (D = S <= T ? -1 : 0) if (#D != #T) */

#define cleus_rr(XG, XS)                                                    \
        cleus3rr(W(XG), W(XG), W(XS))

#define cleus_ld(XG, MS, DS)                                                \
        cleus3ld(W(XG), W(XG), W(MS), W(DS))

#define cleus3rr(XD, XS, XT)                                                \
        EMITW(0xFC000188 | MXM(REG(XD), REG(XT), REG(XS)))                  \
        EMITW(0xFC000188 | MXM(RYG(XD), RYG(XT), RYG(XS)))

#define cleus3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC000188 | MXM(REG(XD), TmmM,    REG(XS)))                  \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC000188 | MXM(RYG(XD), TmmM,    RYG(XS)))

/* cgt (G = G > S ? -1 : 0), (D = S > T ? -1 : 0) if (#D != #T) */

#define cgtus_rr(XG, XS)                                                    \
        cgtus3rr(W(XG), W(XG), W(XS))

#define cgtus_ld(XG, MS, DS)                                                \
        cgtus3ld(W(XG), W(XG), W(MS), W(DS))

#define cgtus3rr(XD, XS, XT)                                                \
        EMITW(0xFC0001C8 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0xFC0001C8 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define cgtus3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC0001C8 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC0001C8 | MXM(RYG(XD), RYG(XS), TmmM))

/* cge (G = G >= S ? -1 : 0), (D = S >= T ? -1 : 0) if (#D != #T) */

#define cgeus_rr(XG, XS)                                                    \
        cgeus3rr(W(XG), W(XG), W(XS))

#define cgeus_ld(XG, MS, DS)                                                \
        cgeus3ld(W(XG), W(XG), W(MS), W(DS))

#define cgeus3rr(XD, XS, XT)                                                \
        EMITW(0xFC000188 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0xFC000188 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define cgeus3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC000188 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0xFC000188 | MXM(RYG(XD), RYG(XS), TmmM))

#endif /* RT_P64 >= 10 */

/* mkj (jump to lb) if (S satisfies mask condition) */

#define RT_SIMD_MASK_NONE00_256  MN00_256   /* none satisfy the condition */
#define RT_SIMD_MASK_FULL00_256  MF00_256   /*  all satisfy the condition */

/* #define S0(mask)    S1(mask)            (defined in 32_128-bit header) */
/* #define S1(mask)    S##mask             (defined in 32_128-bit header) */

#define SMN00_256(xs, lb) /* not portable, do not use outside */            \
        EMITW(0xF0000497 | MXM(TmmM,    xs,      xs+16))                    \
        EMITW(0x100004C7 | MXM(TmmM,    TmmM,    TmmQ))                     \
        ASM_BEG ASM_OP2(beq, cr6, lb) ASM_END

#define SMF00_256(xs, lb) /* not portable, do not use outside */            \
        EMITW(0xF0000417 | MXM(TmmM,    xs,      xs+16))                    \
        EMITW(0x100004C7 | MXM(TmmM,    TmmM,    TmmQ))                     \
        ASM_BEG ASM_OP2(blt, cr6, lb) ASM_END

#define mkjux_rx(XS, mask, lb)   /* destroys Reax, if S == mask jump lb */  \
        EMITW(0x1000038C | MXM(TmmQ,    0x1F,    0x00))                     \
        AUW(EMPTY, EMPTY, EMPTY, REG(XS), lb,                               \
        S0(RT_SIMD_MASK_##mask##00_256), EMPTY2)

/**************   packed quad-precision floating-point convert   **************/

/* cvz (D = fp-to-signed-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks)
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit signed int range */

#define rnzus_rr(XD, XS)     /* round towards zero */                       \
        EMITW(0xFC00020A | MXM(REG(XD), 0x01,    REG(XS)))                  \
        EMITW(0xFC00020A | MXM(RYG(XD), 0x01,    RYG(XS)))

#define rnzus_ld(XD, MS, DS) /* round towards zero */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC00020A | MXM(REG(XD), 0x01,    TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VYL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC00020A | MXM(RYG(XD), 0x01,    TmmM))

#if RT_P64 >= 10 /* only on P10 and beyond */

#define cvzus_rr(XD, XS)     /* round towards zero */                       \
        EMITW(0xFC000688 | MXM(REG(XD), 0x08,    REG(XS)))                  \
        EMITW(0xFC000688 | MXM(RYG(XD), 0x08,    RYG(XS)))

#define cvzus_ld(XD, MS, DS) /* round towards zero */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC000688 | MXM(REG(XD), 0x08,    TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VYL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC000688 | MXM(RYG(XD), 0x08,    TmmM))

#endif /* RT_P64 >= 10 */

/* cvp (D = fp-to-signed-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit signed int range */

#define rnpus_rr(XD, XS)     /* round towards +inf */                       \
        EMITW(0xFC00040A | MXM(REG(XD), 0x01,    REG(XS)))                  \
        EMITW(0xFC00040A | MXM(RYG(XD), 0x01,    RYG(XS)))

#define rnpus_ld(XD, MS, DS) /* round towards +inf */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC00040A | MXM(REG(XD), 0x01,    TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VYL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC00040A | MXM(RYG(XD), 0x01,    TmmM))

#if RT_P64 >= 10 /* only on P10 and beyond */

#define cvpus_rr(XD, XS)     /* round towards +inf */                       \
        rnpus_rr(W(XD), W(XS))                                              \
        cvzus_rr(W(XD), W(XD))

#define cvpus_ld(XD, MS, DS) /* round towards +inf */                       \
        rnpus_ld(W(XD), W(MS), W(DS))                                       \
        cvzus_rr(W(XD), W(XD))

#endif /* RT_P64 >= 10 */

/* cvm (D = fp-to-signed-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit signed int range */

#define rnmus_rr(XD, XS)     /* round towards -inf */                       \
        EMITW(0xFC00060A | MXM(REG(XD), 0x01,    REG(XS)))                  \
        EMITW(0xFC00060A | MXM(RYG(XD), 0x01,    RYG(XS)))

#define rnmus_ld(XD, MS, DS) /* round towards -inf */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC00060A | MXM(REG(XD), 0x01,    TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VYL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC00060A | MXM(RYG(XD), 0x01,    TmmM))

#if RT_P64 >= 10 /* only on P10 and beyond */

#define cvmus_rr(XD, XS)     /* round towards -inf */                       \
        rnmus_rr(W(XD), W(XS))                                              \
        cvzus_rr(W(XD), W(XD))

#define cvmus_ld(XD, MS, DS) /* round towards -inf */                       \
        rnmus_ld(W(XD), W(MS), W(DS))                                       \
        cvzus_rr(W(XD), W(XD))

#endif /* RT_P64 >= 10 */

/* cvn (D = fp-to-signed-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit signed int range */

#define rnnus_rr(XD, XS)     /* round towards near */                       \
        EMITW(0xFC00000A | MXM(REG(XD), 0x01,    REG(XS)))                  \
        EMITW(0xFC00000A | MXM(RYG(XD), 0x01,    RYG(XS)))

#define rnnus_ld(XD, MS, DS) /* round towards near */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC00000A | MXM(REG(XD), 0x01,    TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VYL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC00000A | MXM(RYG(XD), 0x01,    TmmM))

#if RT_P64 >= 10 /* only on P10 and beyond */

#define cvnus_rr(XD, XS)     /* round towards near */                       \
        rnnus_rr(W(XD), W(XS))                                              \
        cvzus_rr(W(XD), W(XD))

#define cvnus_ld(XD, MS, DS) /* round towards near */                       \
        rnnus_ld(W(XD), W(MS), W(DS))                                       \
        cvzus_rr(W(XD), W(XD))

#endif /* RT_P64 >= 10 */

/* cvt (D = fp-to-signed-int S)
 * rounding mode comes from fp control register (set in FCTRL blocks)
 * NOTE: ROUNDZ is not supported on pre-VSX POWER systems, use cvz
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit signed int range */

#define rndus_rr(XD, XS)                                                    \
        EMITW(0xFC00060A | MXM(REG(XD), 0x00,    REG(XS)))                  \
        EMITW(0xFC00060A | MXM(RYG(XD), 0x00,    RYG(XS)))

#define rndus_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC00060A | MXM(REG(XD), 0x00,    TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VYL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC00060A | MXM(RYG(XD), 0x00,    TmmM))

#if RT_P64 >= 10 /* only on P10 and beyond */

#define cvtus_rr(XD, XS)                                                    \
        rndus_rr(W(XD), W(XS))                                              \
        cvzus_rr(W(XD), W(XD))

#define cvtus_ld(XD, MS, DS)                                                \
        rndus_ld(W(XD), W(MS), W(DS))                                       \
        cvzus_rr(W(XD), W(XD))

#endif /* RT_P64 >= 10 */

/* cvr (D = fp-to-signed-int S)
 * rounding mode is encoded directly (cannot be used in FCTRL blocks)
 * NOTE: on targets with full-IEEE SIMD fp-arithmetic the ROUND*_F mode
 * isn't always taken into account when used within full-IEEE ASM block
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit signed int range */

#define rnrus_rr(XD, XS, mode)                                              \
        EMITW(0xFC00000A | MXM(REG(XD), 0x01,    REG(XS)) |                 \
        (RT_SIMD_MODE_##mode&3) << 9)                                       \
        EMITW(0xFC00000A | MXM(RYG(XD), 0x01,    RYG(XS)) |                 \
        (RT_SIMD_MODE_##mode&3) << 9)

#if RT_P64 >= 10 /* only on P10 and beyond */

#define cvrus_rr(XD, XS, mode)                                              \
        rnrus_rr(W(XD), W(XS), mode)                                        \
        cvzus_rr(W(XD), W(XD))

#endif /* RT_P64 >= 10 */

#if RT_P64 >= 10 /* only on P10 and beyond */

/* cvn (D = signed-int-to-fp S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks) */

#define cvnun_rr(XD, XS)     /* round towards near */                       \
        cvtun_rr(W(XD), W(XS))

#define cvnun_ld(XD, MS, DS) /* round towards near */                       \
        cvtun_ld(W(XD), W(MS), W(DS))

/* cvt (D = signed-int-to-fp S)
 * rounding mode comes from fp control register (set in FCTRL blocks)
 * NOTE: only default ROUNDN is supported on pre-VSX POWER systems */

#define cvtun_rr(XD, XS)                                                    \
        EMITW(0xFC000688 | MXM(REG(XD), 0x0B,    REG(XS)))                  \
        EMITW(0xFC000688 | MXM(RYG(XD), 0x0B,    RYG(XS)))

#define cvtun_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC000688 | MXM(REG(XD), 0x0B,    TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VYL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC000688 | MXM(RYG(XD), 0x0B,    TmmM))

/* cvn (D = unsigned-int-to-fp S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks) */

#define cvnux_rr(XD, XS)     /* round towards near */                       \
        cvtux_rr(W(XD), W(XS))

#define cvnux_ld(XD, MS, DS) /* round towards near */                       \
        cvtux_ld(W(XD), W(MS), W(DS))

/* cvt (D = unsigned-int-to-fp S)
 * rounding mode comes from fp control register (set in FCTRL blocks)
 * NOTE: only default ROUNDN is supported on pre-VSX POWER systems */

#define cvtux_rr(XD, XS)                                                    \
        EMITW(0xFC000688 | MXM(REG(XD), 0x03,    REG(XS)))                  \
        EMITW(0xFC000688 | MXM(RYG(XD), 0x03,    RYG(XS)))

#define cvtux_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC000688 | MXM(REG(XD), 0x03,    TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VYL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC000688 | MXM(RYG(XD), 0x03,    TmmM))

#endif /* RT_P64 >= 10 */

/* cuz (D = fp-to-unsigned-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks)
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit unsigned int range */

#define ruzus_rr(XD, XS)     /* round towards zero */                       \
        EMITW(0xFC00020A | MXM(REG(XD), 0x01,    REG(XS)))                  \
        EMITW(0xFC00020A | MXM(RYG(XD), 0x01,    RYG(XS)))

#define ruzus_ld(XD, MS, DS) /* round towards zero */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC00020A | MXM(REG(XD), 0x01,    TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VYL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC00020A | MXM(RYG(XD), 0x01,    TmmM))

#if RT_P64 >= 10 /* only on P10 and beyond */

#define cuzus_rr(XD, XS)     /* round towards zero */                       \
        EMITW(0xFC000688 | MXM(REG(XD), 0x00,    REG(XS)))                  \
        EMITW(0xFC000688 | MXM(RYG(XD), 0x00,    RYG(XS)))

#define cuzus_ld(XD, MS, DS) /* round towards zero */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC000688 | MXM(REG(XD), 0x00,    TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VYL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC000688 | MXM(RYG(XD), 0x00,    TmmM))

#endif /* RT_P64 >= 10 */

/* cup (D = fp-to-unsigned-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit unsigned int range */

#define rupus_rr(XD, XS)     /* round towards +inf */                       \
        EMITW(0xFC00040A | MXM(REG(XD), 0x01,    REG(XS)))                  \
        EMITW(0xFC00040A | MXM(RYG(XD), 0x01,    RYG(XS)))

#define rupus_ld(XD, MS, DS) /* round towards +inf */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC00040A | MXM(REG(XD), 0x01,    TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VYL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC00040A | MXM(RYG(XD), 0x01,    TmmM))

#if RT_P64 >= 10 /* only on P10 and beyond */

#define cupus_rr(XD, XS)     /* round towards +inf */                       \
        rupus_rr(W(XD), W(XS))                                              \
        cuzus_rr(W(XD), W(XD))

#define cupus_ld(XD, MS, DS) /* round towards +inf */                       \
        rupus_ld(W(XD), W(MS), W(DS))                                       \
        cuzus_rr(W(XD), W(XD))

#endif /* RT_P64 >= 10 */

/* cum (D = fp-to-unsigned-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit unsigned int range */

#define rumus_rr(XD, XS)     /* round towards -inf */                       \
        EMITW(0xFC00060A | MXM(REG(XD), 0x01,    REG(XS)))                  \
        EMITW(0xFC00060A | MXM(RYG(XD), 0x01,    RYG(XS)))

#define rumus_ld(XD, MS, DS) /* round towards -inf */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC00060A | MXM(REG(XD), 0x01,    TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VYL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC00060A | MXM(RYG(XD), 0x01,    TmmM))

#if RT_P64 >= 10 /* only on P10 and beyond */

#define cumus_rr(XD, XS)     /* round towards -inf */                       \
        rumus_rr(W(XD), W(XS))                                              \
        cuzus_rr(W(XD), W(XD))

#define cumus_ld(XD, MS, DS) /* round towards -inf */                       \
        rumus_ld(W(XD), W(MS), W(DS))                                       \
        cuzus_rr(W(XD), W(XD))

#endif /* RT_P64 >= 10 */

/* cun (D = fp-to-unsigned-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit unsigned int range */

#define runus_rr(XD, XS)     /* round towards near */                       \
        EMITW(0xFC00000A | MXM(REG(XD), 0x01,    REG(XS)))                  \
        EMITW(0xFC00000A | MXM(RYG(XD), 0x01,    RYG(XS)))

#define runus_ld(XD, MS, DS) /* round towards near */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC00000A | MXM(REG(XD), 0x01,    TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VYL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC00000A | MXM(RYG(XD), 0x01,    TmmM))

#if RT_P64 >= 10 /* only on P10 and beyond */

#define cunus_rr(XD, XS)     /* round towards near */                       \
        runus_rr(W(XD), W(XS))                                              \
        cuzus_rr(W(XD), W(XD))

#define cunus_ld(XD, MS, DS) /* round towards near */                       \
        runus_ld(W(XD), W(MS), W(DS))                                       \
        cuzus_rr(W(XD), W(XD))

#endif /* RT_P64 >= 10 */

/* cut (D = fp-to-unsigned-int S)
 * rounding mode comes from fp control register (set in FCTRL blocks)
 * NOTE: ROUNDZ is not supported on pre-VSX POWER systems, use cuz
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit unsigned int range */

#define rudus_rr(XD, XS)                                                    \
        EMITW(0xFC00060A | MXM(REG(XD), 0x00,    REG(XS)))                  \
        EMITW(0xFC00060A | MXM(RYG(XD), 0x00,    RYG(XS)))

#define rudus_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A2(DS), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VAL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC00060A | MXM(REG(XD), 0x00,    TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MS), VYL(DS), B4(DS), L2(DS)))  \
        EMITW(0xFC00060A | MXM(RYG(XD), 0x00,    TmmM))

#if RT_P64 >= 10 /* only on P10 and beyond */

#define cutus_rr(XD, XS)                                                    \
        rudus_rr(W(XD), W(XS))                                              \
        cuzus_rr(W(XD), W(XD))

#define cutus_ld(XD, MS, DS)                                                \
        rudus_ld(W(XD), W(MS), W(DS))                                       \
        cuzus_rr(W(XD), W(XD))

#endif /* RT_P64 >= 10 */

/* cur (D = fp-to-unsigned-int S)
 * rounding mode is encoded directly (cannot be used in FCTRL blocks)
 * NOTE: on targets with full-IEEE SIMD fp-arithmetic the ROUND*_F mode
 * isn't always taken into account when used within full-IEEE ASM block
 * NOTE: only round instructions are provided here, f128 SIMD fp-to-int
 * round instructions are only accurate within 128-bit unsigned int range */

#define rurus_rr(XD, XS, mode)                                              \
        EMITW(0xFC00000A | MXM(REG(XD), 0x01,    REG(XS)) |                 \
        (RT_SIMD_MODE_##mode&3) << 9)                                       \
        EMITW(0xFC00000A | MXM(RYG(XD), 0x01,    RYG(XS)) |                 \
        (RT_SIMD_MODE_##mode&3) << 9)

#if RT_P64 >= 10 /* only on P10 and beyond */

#define curus_rr(XD, XS, mode)                                              \
        rurus_rr(W(XD), W(XS), mode)                                        \
        cuzus_rr(W(XD), W(XD))

#endif /* RT_P64 >= 10 */

/*************   packed quad-precision integer arithmetic/shifts   ************/

/* add (G = G + S), (D = S + T) if (#D != #T) */

#define addux_rr(XG, XS)                                                    \
        addux3rr(W(XG), W(XG), W(XS))

#define addux_ld(XG, MS, DS)                                                \
        addux3ld(W(XG), W(XG), W(MS), W(DS))

#define addux3rr(XD, XS, XT)                                                \
        EMITW(0x10000100 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x10000100 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define addux3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0x10000100 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0x10000100 | MXM(RYG(XD), RYG(XS), TmmM))

/* sub (G = G - S), (D = S - T) if (#D != #T) */

#define subux_rr(XG, XS)                                                    \
        subux3rr(W(XG), W(XG), W(XS))

#define subux_ld(XG, MS, DS)                                                \
        subux3ld(W(XG), W(XG), W(MS), W(DS))

#define subux3rr(XD, XS, XT)                                                \
        EMITW(0x10000500 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x10000500 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define subux3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0x10000500 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0x10000500 | MXM(RYG(XD), RYG(XS), TmmM))

#if RT_P64 >= 10 /* only on P10 and beyond */

/* div (G = G / S), (D = S / T) if (#D != #T), unsigned */

#define divux_rr(XG, XS)                                                    \
        divux3rr(W(XG), W(XG), W(XS))

#define divux_ld(XG, MS, DS)                                                \
        divux3ld(W(XG), W(XG), W(MS), W(DS))

#define divux3rr(XD, XS, XT)                                                \
        EMITW(0x1000000B | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x1000000B | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define divux3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0x1000000B | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0x1000000B | MXM(RYG(XD), RYG(XS), TmmM))

/* div (G = G / S), (D = S / T) if (#D != #T), signed */

#define divun_rr(XG, XS)                                                    \
        divun3rr(W(XG), W(XG), W(XS))

#define divun_ld(XG, MS, DS)                                                \
        divun3ld(W(XG), W(XG), W(MS), W(DS))

#define divun3rr(XD, XS, XT)                                                \
        EMITW(0x1000010B | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x1000010B | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define divun3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0x1000010B | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0x1000010B | MXM(RYG(XD), RYG(XS), TmmM))

/* rem (G = G % S), (D = S % T) if (#D != #T), unsigned */

#define remux_rr(XG, XS)                                                    \
        remux3rr(W(XG), W(XG), W(XS))

#define remux_ld(XG, MS, DS)                                                \
        remux3ld(W(XG), W(XG), W(MS), W(DS))

#define remux3rr(XD, XS, XT)                                                \
        EMITW(0x1000060B | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x1000060B | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define remux3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0x1000060B | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0x1000060B | MXM(RYG(XD), RYG(XS), TmmM))

/* rem (G = G % S), (D = S % T) if (#D != #T), signed */

#define remun_rr(XG, XS)                                                    \
        remun3rr(W(XG), W(XG), W(XS))

#define remun_ld(XG, MS, DS)                                                \
        remun3ld(W(XG), W(XG), W(MS), W(DS))

#define remun3rr(XD, XS, XT)                                                \
        EMITW(0x1000070B | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x1000070B | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define remun3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0x1000070B | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0x1000070B | MXM(RYG(XD), RYG(XS), TmmM))

#endif /* RT_P64 >= 10 */

/* shl (G = G << S), (D = S << T) if (#D != #T) - plain, unsigned
 * for maximum compatibility: shift count must be modulo elem-size */

#define shlux_ri(XG, IS)                                                    \
        shlux3ri(W(XG), W(XG), W(IS))

#define shlux_ld(XG, MS, DS) /* loads SIMD, uses first elem, rest zeroed */ \
        shlux3ld(W(XG), W(XG), W(MS), W(DS))

#define shlux3ri(XD, XS, IT)                                                \
        EMITW(0xF00002D1 | TmmM << 21 | (0x7F & VAL(IT)) << 11)             \
        EMITW(0x1000040C | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x100001C4 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x1000040C | MXM(RYG(XD), RYG(XS), TmmM))                     \
        EMITW(0x100001C4 | MXM(RYG(XD), RYG(XS), TmmM))

#define shlux3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0x1000020C | MXM(TmmM,    0x0F,    TmmM))                     \
        EMITW(0x1000040C | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x100001C4 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x1000040C | MXM(RYG(XD), RYG(XS), TmmM))                     \
        EMITW(0x100001C4 | MXM(RYG(XD), RYG(XS), TmmM))

/* shr (G = G >> S), (D = S >> T) if (#D != #T) - plain, unsigned
 * for maximum compatibility: shift count must be modulo elem-size */

#define shrux_ri(XG, IS)                                                    \
        shrux3ri(W(XG), W(XG), W(IS))

#define shrux_ld(XG, MS, DS) /* loads SIMD, uses first elem, rest zeroed */ \
        shrux3ld(W(XG), W(XG), W(MS), W(DS))

#define shrux3ri(XD, XS, IT)                                                \
        EMITW(0xF00002D1 | TmmM << 21 | (0x7F & VAL(IT)) << 11)             \
        EMITW(0x1000044C | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x100002C4 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x1000044C | MXM(RYG(XD), RYG(XS), TmmM))                     \
        EMITW(0x100002C4 | MXM(RYG(XD), RYG(XS), TmmM))

#define shrux3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), C2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B2(DT), P2(DT)))  \
        EMITW(0x1000020C | MXM(TmmM,    0x0F,    TmmM))                     \
        EMITW(0x1000044C | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x100002C4 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x1000044C | MXM(RYG(XD), RYG(XS), TmmM))                     \
        EMITW(0x100002C4 | MXM(RYG(XD), RYG(XS), TmmM))

/* svl (G = G << S), (D = S << T) if (#D != #T) - variable, unsigned
 * for maximum compatibility: shift count must be modulo elem-size */

#define svlux_rr(XG, XS)     /* variable shift with per-elem count */       \
        svlux3rr(W(XG), W(XG), W(XS))

#define svlux_ld(XG, MS, DS) /* variable shift with per-elem count */       \
        svlux3ld(W(XG), W(XG), W(MS), W(DS))

#define svlux3rr(XD, XS, XT)                                                \
        EMITW(0x1000020C | MXM(TmmM,    0x0F,    REG(XT)))                  \
        EMITW(0x1000040C | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x100001C4 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x1000020C | MXM(TmmM,    0x0F,    RYG(XT)))                  \
        EMITW(0x1000040C | MXM(RYG(XD), RYG(XS), TmmM))                     \
        EMITW(0x100001C4 | MXM(RYG(XD), RYG(XS), TmmM))

#define svlux3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0x1000020C | MXM(TmmM,    0x0F,    TmmM))                     \
        EMITW(0x1000040C | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x100001C4 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0x1000020C | MXM(TmmM,    0x0F,    TmmM))                     \
        EMITW(0x1000040C | MXM(RYG(XD), RYG(XS), TmmM))                     \
        EMITW(0x100001C4 | MXM(RYG(XD), RYG(XS), TmmM))

/* svr (G = G >> S), (D = S >> T) if (#D != #T) - variable, unsigned
 * for maximum compatibility: shift count must be modulo elem-size */

#define svrux_rr(XG, XS)     /* variable shift with per-elem count */       \
        svrux3rr(W(XG), W(XG), W(XS))

#define svrux_ld(XG, MS, DS) /* variable shift with per-elem count */       \
        svrux3ld(W(XG), W(XG), W(MS), W(DS))

#define svrux3rr(XD, XS, XT)                                                \
        EMITW(0x1000020C | MXM(TmmM,    0x0F,    REG(XT)))                  \
        EMITW(0x1000044C | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x100002C4 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x1000020C | MXM(TmmM,    0x0F,    RYG(XT)))                  \
        EMITW(0x1000044C | MXM(RYG(XD), RYG(XS), TmmM))                     \
        EMITW(0x100002C4 | MXM(RYG(XD), RYG(XS), TmmM))

#define svrux3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0x1000020C | MXM(TmmM,    0x0F,    TmmM))                     \
        EMITW(0x1000044C | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x100002C4 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0x1000020C | MXM(TmmM,    0x0F,    TmmM))                     \
        EMITW(0x1000044C | MXM(RYG(XD), RYG(XS), TmmM))                     \
        EMITW(0x100002C4 | MXM(RYG(XD), RYG(XS), TmmM))

/*****************   packed quad-precision integer compare   ******************/

#if RT_P64 >= 10 /* only on P10 and beyond */

/* ceq (G = G == S ? -1 : 0), (D = S == T ? -1 : 0) if (#D != #T) */

#define cequx_rr(XG, XS)                                                    \
        cequx3rr(W(XG), W(XG), W(XS))

#define cequx_ld(XG, MS, DS)                                                \
        cequx3ld(W(XG), W(XG), W(MS), W(DS))

#define cequx3rr(XD, XS, XT)                                                \
        EMITW(0x100001C7 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x100001C7 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define cequx3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0x100001C7 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0x100001C7 | MXM(RYG(XD), RYG(XS), TmmM))

/* cne (G = G != S ? -1 : 0), (D = S != T ? -1 : 0) if (#D != #T) */

#define cneux_rr(XG, XS)                                                    \
        cneux3rr(W(XG), W(XG), W(XS))

#define cneux_ld(XG, MS, DS)                                                \
        cneux3ld(W(XG), W(XG), W(MS), W(DS))

#define cneux3rr(XD, XS, XT)                                                \
        EMITW(0x100001C7 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x10000504 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x100001C7 | MXM(RYG(XD), RYG(XS), RYG(XT)))                  \
        EMITW(0x10000504 | MXM(RYG(XD), RYG(XD), RYG(XD)))

#define cneux3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0x100001C7 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x10000504 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0x100001C7 | MXM(RYG(XD), RYG(XS), TmmM))                     \
        EMITW(0x10000504 | MXM(RYG(XD), RYG(XD), RYG(XD)))

/* clt (G = G < S ? -1 : 0), (D = S < T ? -1 : 0) if (#D != #T), unsigned */

#define cltux_rr(XG, XS)                                                    \
        cltux3rr(W(XG), W(XG), W(XS))

#define cltux_ld(XG, MS, DS)                                                \
        cltux3ld(W(XG), W(XG), W(MS), W(DS))

#define cltux3rr(XD, XS, XT)                                                \
        EMITW(0x10000287 | MXM(REG(XD), REG(XT), REG(XS)))                  \
        EMITW(0x10000287 | MXM(RYG(XD), RYG(XT), RYG(XS)))

#define cltux3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0x10000287 | MXM(REG(XD), TmmM,    REG(XS)))                  \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0x10000287 | MXM(RYG(XD), TmmM,    RYG(XS)))

/* clt (G = G < S ? -1 : 0), (D = S < T ? -1 : 0) if (#D != #T), signed */

#define cltun_rr(XG, XS)                                                    \
        cltun3rr(W(XG), W(XG), W(XS))

#define cltun_ld(XG, MS, DS)                                                \
        cltun3ld(W(XG), W(XG), W(MS), W(DS))

#define cltun3rr(XD, XS, XT)                                                \
        EMITW(0x10000387 | MXM(REG(XD), REG(XT), REG(XS)))                  \
        EMITW(0x10000387 | MXM(RYG(XD), RYG(XT), RYG(XS)))

#define cltun3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0x10000387 | MXM(REG(XD), TmmM,    REG(XS)))                  \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0x10000387 | MXM(RYG(XD), TmmM,    RYG(XS)))

/* cle (G = G <= S ? -1 : 0), (D = S <= T ? -1 : 0) if (#D != #T), unsigned */

#define cleux_rr(XG, XS)                                                    \
        cleux3rr(W(XG), W(XG), W(XS))

#define cleux_ld(XG, MS, DS)                                                \
        cleux3ld(W(XG), W(XG), W(MS), W(DS))

#define cleux3rr(XD, XS, XT)                                                \
        EMITW(0x10000287 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x10000504 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x10000287 | MXM(RYG(XD), RYG(XS), RYG(XT)))                  \
        EMITW(0x10000504 | MXM(RYG(XD), RYG(XD), RYG(XD)))

#define cleux3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0x10000287 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x10000504 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0x10000287 | MXM(RYG(XD), RYG(XS), TmmM))                     \
        EMITW(0x10000504 | MXM(RYG(XD), RYG(XD), RYG(XD)))

/* cle (G = G <= S ? -1 : 0), (D = S <= T ? -1 : 0) if (#D != #T), signed */

#define cleun_rr(XG, XS)                                                    \
        cleun3rr(W(XG), W(XG), W(XS))

#define cleun_ld(XG, MS, DS)                                                \
        cleun3ld(W(XG), W(XG), W(MS), W(DS))

#define cleun3rr(XD, XS, XT)                                                \
        EMITW(0x10000387 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x10000504 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x10000387 | MXM(RYG(XD), RYG(XS), RYG(XT)))                  \
        EMITW(0x10000504 | MXM(RYG(XD), RYG(XD), RYG(XD)))

#define cleun3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0x10000387 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x10000504 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0x10000387 | MXM(RYG(XD), RYG(XS), TmmM))                     \
        EMITW(0x10000504 | MXM(RYG(XD), RYG(XD), RYG(XD)))

/* cgt (G = G > S ? -1 : 0), (D = S > T ? -1 : 0) if (#D != #T), unsigned */

#define cgtux_rr(XG, XS)                                                    \
        cgtux3rr(W(XG), W(XG), W(XS))

#define cgtux_ld(XG, MS, DS)                                                \
        cgtux3ld(W(XG), W(XG), W(MS), W(DS))

#define cgtux3rr(XD, XS, XT)                                                \
        EMITW(0x10000287 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x10000287 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define cgtux3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0x10000287 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0x10000287 | MXM(RYG(XD), RYG(XS), TmmM))

/* cgt (G = G > S ? -1 : 0), (D = S > T ? -1 : 0) if (#D != #T), signed */

#define cgtun_rr(XG, XS)                                                    \
        cgtun3rr(W(XG), W(XG), W(XS))

#define cgtun_ld(XG, MS, DS)                                                \
        cgtun3ld(W(XG), W(XG), W(MS), W(DS))

#define cgtun3rr(XD, XS, XT)                                                \
        EMITW(0x10000387 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x10000387 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define cgtun3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0x10000387 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0x10000387 | MXM(RYG(XD), RYG(XS), TmmM))

/* cge (G = G >= S ? -1 : 0), (D = S >= T ? -1 : 0) if (#D != #T), unsigned */

#define cgeux_rr(XG, XS)                                                    \
        cgeux3rr(W(XG), W(XG), W(XS))

#define cgeux_ld(XG, MS, DS)                                                \
        cgeux3ld(W(XG), W(XG), W(MS), W(DS))

#define cgeux3rr(XD, XS, XT)                                                \
        EMITW(0x10000287 | MXM(REG(XD), REG(XT), REG(XS)))                  \
        EMITW(0x10000504 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x10000287 | MXM(RYG(XD), RYG(XT), RYG(XS)))                  \
        EMITW(0x10000504 | MXM(RYG(XD), RYG(XD), RYG(XD)))

#define cgeux3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0x10000287 | MXM(REG(XD), TmmM,    REG(XS)))                  \
        EMITW(0x10000504 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0x10000287 | MXM(RYG(XD), TmmM,    RYG(XS)))                  \
        EMITW(0x10000504 | MXM(RYG(XD), RYG(XD), RYG(XD)))

/* cge (G = G >= S ? -1 : 0), (D = S >= T ? -1 : 0) if (#D != #T), signed */

#define cgeun_rr(XG, XS)                                                    \
        cgeun3rr(W(XG), W(XG), W(XS))

#define cgeun_ld(XG, MS, DS)                                                \
        cgeun3ld(W(XG), W(XG), W(MS), W(DS))

#define cgeun3rr(XD, XS, XT)                                                \
        EMITW(0x10000387 | MXM(REG(XD), REG(XT), REG(XS)))                  \
        EMITW(0x10000504 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x10000387 | MXM(RYG(XD), RYG(XT), RYG(XS)))                  \
        EMITW(0x10000504 | MXM(RYG(XD), RYG(XD), RYG(XD)))

#define cgeun3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A2(DT), EMPTY2)   \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VAL(DT), B4(DT), L2(DT)))  \
        EMITW(0x10000387 | MXM(REG(XD), TmmM,    REG(XS)))                  \
        EMITW(0x10000504 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x00000000 | MPM(TmmM,    MOD(MT), VYL(DT), B4(DT), L2(DT)))  \
        EMITW(0x10000387 | MXM(RYG(XD), TmmM,    RYG(XS)))                  \
        EMITW(0x10000504 | MXM(RYG(XD), RYG(XD), RYG(XD)))

#endif /* RT_P64 >= 10 */

/******************************************************************************/
/********************************   INTERNAL   ********************************/
/******************************************************************************/

#endif /* RT_128X2 */

#endif /* RT_SIMD_CODE */

#endif /* RT_RTARCH_PQF_128X2V2_H */

/******************************************************************************/
/******************************************************************************/
/******************************************************************************/
