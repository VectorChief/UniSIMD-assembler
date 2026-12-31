/******************************************************************************/
/* Copyright (c) 2013-2026 VectorChief (at github, bitbucket, sourceforge)    */
/* Distributed under the MIT software license, see the accompanying           */
/* file COPYING or http://www.opensource.org/licenses/mit-license.php         */
/******************************************************************************/

#ifndef RT_RTARCH_A32_SVEX2V1_H
#define RT_RTARCH_A32_SVEX2V1_H

#include "rtarch_a64.h"

#define RT_SIMD_REGS            16

/******************************************************************************/
/*********************************   LEGEND   *********************************/
/******************************************************************************/

/*
 * rtarch_a32_SVEx2v1.h: Implementation of AArch64 fp32 SVE instruction pairs.
 *
 * This file is a part of the unified SIMD assembler framework (rtarch.h)
 * designed to be compatible with different processor architectures,
 * while maintaining strictly defined common API.
 *
 * Recommended naming scheme for instructions:
 *
 * cmdp*_ri - applies [cmd] to [p]acked: [r]egister from [i]mmediate
 * cmdp*_rr - applies [cmd] to [p]acked: [r]egister from [r]egister
 *
 * cmdp*_rm - applies [cmd] to [p]acked: [r]egister from [m]emory
 * cmdp*_ld - applies [cmd] to [p]acked: as above
 *
 * cmdi*_** - applies [cmd] to 32-bit elements SIMD args, packed-128-bit
 * cmdj*_** - applies [cmd] to 64-bit elements SIMD args, packed-128-bit
 * cmdl*_** - applies [cmd] to L-size elements SIMD args, packed-128-bit
 *
 * cmdc*_** - applies [cmd] to 32-bit elements SIMD args, packed-256-bit
 * cmdd*_** - applies [cmd] to 64-bit elements SIMD args, packed-256-bit
 * cmdf*_** - applies [cmd] to L-size elements SIMD args, packed-256-bit
 *
 * cmdo*_** - applies [cmd] to 32-bit elements SIMD args, packed-var-len
 * cmdp*_** - applies [cmd] to L-size elements SIMD args, packed-var-len
 * cmdq*_** - applies [cmd] to 64-bit elements SIMD args, packed-var-len
 *
 * cmdr*_** - applies [cmd] to 32-bit elements ELEM args, scalar-fp-only
 * cmds*_** - applies [cmd] to L-size elements ELEM args, scalar-fp-only
 * cmdt*_** - applies [cmd] to 64-bit elements ELEM args, scalar-fp-only
 *
 * cmd*x_** - applies [cmd] to SIMD/BASE unsigned integer args, [x] - default
 * cmd*n_** - applies [cmd] to SIMD/BASE   signed integer args, [n] - negatable
 * cmd*s_** - applies [cmd] to SIMD/ELEM floating point   args, [s] - scalable
 *
 * The cmdp*_** (rtconf.h) instructions are intended for SPMD programming model
 * and can be configured to work with 32/64-bit data elements (fp+int).
 * In this model data paths are fixed-width, BASE and SIMD data elements are
 * width-compatible, code path divergence is handled via mkj**_** pseudo-ops.
 * Matching element-sized BASE subset cmdy*_** is defined in rtconf.h as well.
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

#if (RT_SVEX2 != 0)

#ifndef RT_RTARCH_A64_128X2V1_H
#undef  RT_128X2
#define RT_128X2  1
#include "rtarch_a64_128x2v1.h"
#endif /* RT_RTARCH_A64_128X2V1_H */

/* selectors  */

#define  K1(val, tp1, tp2)  K1##tp1

/* displacement encoding SIMD(TP1) */

#define K10(dp) (((dp)/(RT_SIMD/16)&0x07)<<10 | ((dp)/(RT_SIMD/16)&0xF8)<<13)

#define K11(dp) (((dp)/(RT_SIMD/16)&0x01)<<10)

#define K12(dp) (((dp)/(RT_SIMD/16)&0x01)<<10)

/******************************************************************************/
/********************************   EXTERNAL   ********************************/
/******************************************************************************/

/* fidelity engine - predicated scalable word-sized (32-bit) subsets below */

/* preliminary implementation of predicated targets: ARM-SVE and AVX-512 only
 * for regular (unpredicated) cross-compatible SIMD refer to the next section
 * use RT_RX flag defined in rtbase.h for predicated SIMD in app code-base */

/* predicates   REG,  MOD,  SIB          SIMD registers in *32_128 headers */

#define X1      0x02, 0x01, EMPTY
#define X2      0x03, 0x01, EMPTY
#define X3      0x04, 0x01, EMPTY

#define Z1      0x02, 0x00, EMPTY
#define Z2      0x03, 0x00, EMPTY
#define Z3      0x04, 0x00, EMPTY

/* mov (D = S) */

#define movok_rr(PD, PS)                                                    \
        orrok3rr(W(PD), W(PS), W(PS))

#define truok_rx(PD) /* set to ones */                                      \
        xorok_rr(W(PD), W(PD))                                              \
        notok_rr(W(PD), W(PD))

#define flsok_rx(PD) /* set to zero */                                      \
        xorok_rr(W(PD), W(PD))

/* and (G = G & S), (D = S & T) */

#define andok_rr(PG, PS)                                                    \
        andok3rr(W(PG), W(PG), W(PS))

#define andok3rr(PD, PS, PT)                                                \
        EMITW(0x25004000 | MXM(REG(PD), REG(PS), REG(PT)))                  \
        EMITW(0x25004000 | MXM(REP(PD), REP(PS), REP(PT)))

/* orr (G = G | S), (D = S | T) */

#define orrok_rr(PG, PS)                                                    \
        orrok3rr(W(PG), W(PG), W(PS))

#define orrok3rr(PD, PS, PT)                                                \
        EMITW(0x25804000 | MXM(REG(PD), REG(PS), REG(PT)))                  \
        EMITW(0x25804000 | MXM(REP(PD), REP(PS), REP(PT)))

/* xor (G = G ^ S), (D = S ^ T) */

#define xorok_rr(PG, PS)                                                    \
        xorok3rr(W(PG), W(PG), W(PS))

#define xorok3rr(PD, PS, PT)                                                \
        EMITW(0x25004200 | MXM(REG(PD), REG(PS), REG(PT)))                  \
        EMITW(0x25004200 | MXM(REP(PD), REP(PS), REP(PT)))

/* not (G = ~G), (D = ~S) */

#define notok_rx(PG)                                                        \
        notok_rr(W(PG), W(PG))

#define notok_rr(PD, PS)                                                    \
        EMITW(0x25004200 | MXM(REG(PD), REG(PS), 0x00))                     \
        EMITW(0x25004200 | MXM(REP(PD), REP(PS), 0x00))

/* and (G = G & S), (D = S & T) if (#D != #T) */

#define andosMrr(XG, PS, XS)     /* merging-masking only */                 \
        andoxMrr(W(XG), W(PS), W(XS))

#define andosMld(XG, PS, MS, DS) /* merging-masking only */                 \
        andoxMld(W(XG), W(PS), W(MS), W(DS))

#define andosPrr(XG, PS, XS)                                                \
        andoxPrr(W(XG), W(PS), W(XS))

#define andosPld(XG, PS, MS, DS)                                            \
        andoxPld(W(XG), W(PS), W(MS), W(DS))

#define andos4rr(XD, PS, XS, XT)                                            \
        andox4rr(W(XD), W(PS), W(XS), W(XT))

#define andos4ld(XD, PS, XS, MT, DT)                                        \
        andox4ld(W(XD), W(PS), W(XS), W(MT), W(DT))

/* orr (G = G | S), (D = S | T) if (#D != #T) */

#define orrosMrr(XG, PS, XS)     /* merging-masking only */                 \
        orroxMrr(W(XG), W(PS), W(XS))

#define orrosMld(XG, PS, MS, DS) /* merging-masking only */                 \
        orroxMld(W(XG), W(PS), W(MS), W(DS))

#define orrosPrr(XG, PS, XS)                                                \
        orroxPrr(W(XG), W(PS), W(XS))

#define orrosPld(XG, PS, MS, DS)                                            \
        orroxPld(W(XG), W(PS), W(MS), W(DS))

#define orros4rr(XD, PS, XS, XT)                                            \
        orrox4rr(W(XD), W(PS), W(XS), W(XT))

#define orros4ld(XD, PS, XS, MT, DT)                                        \
        orrox4ld(W(XD), W(PS), W(XS), W(MT), W(DT))

/* xor (G = G ^ S), (D = S ^ T) if (#D != #T) */

#define xorosMrr(XG, PS, XS)     /* merging-masking only */                 \
        xoroxMrr(W(XG), W(PS), W(XS))

#define xorosMld(XG, PS, MS, DS) /* merging-masking only */                 \
        xoroxMld(W(XG), W(PS), W(MS), W(DS))

#define xorosPrr(XG, PS, XS)                                                \
        xoroxPrr(W(XG), W(PS), W(XS))

#define xorosPld(XG, PS, MS, DS)                                            \
        xoroxPld(W(XG), W(PS), W(MS), W(DS))

#define xoros4rr(XD, PS, XS, XT)                                            \
        xorox4rr(W(XD), W(PS), W(XS), W(XT))

#define xoros4ld(XD, PS, XS, MT, DT)                                        \
        xorox4ld(W(XD), W(PS), W(XS), W(MT), W(DT))

/* not (G = ~G), (D = ~S) */

#define notosMrx(XG, PS)         /* merging-masking only */                 \
        notoxMrx(W(XG), W(PS))

#define notosMrr(XD, PS, XS)     /* merging-masking only */                 \
        notoxMrr(W(XD), W(PS), W(XS))

#define notosPrx(XG, PS)                                                    \
        notoxPrx(W(XG), W(PS))

#define notosPrr(XD, PS, XS)                                                \
        notoxPrr(W(XD), W(PS), W(XS))

/* add (G = G + S), (D = S + T) if (#D != #T) */

#define addosMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x65808000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x65808000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define addosMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65808000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65808000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define addosPrr(XG, PS, XS)                                                \
        addos4rr(W(XG), W(PS), W(XG), W(XS))

#define addosPld(XG, PS, MS, DS)                                            \
        addos4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define addos4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65808000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65808000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define addos4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65808000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65808000 | MTM(RYG(XD), TmmM,    REP(PS)))

/* sub (G = G - S), (D = S - T) if (#D != #T) */

#define subosMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x65818000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x65818000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define subosMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65818000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65818000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define subosPrr(XG, PS, XS)                                                \
        subos4rr(W(XG), W(PS), W(XG), W(XS))

#define subosPld(XG, PS, MS, DS)                                            \
        subos4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define subos4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65818000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65818000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define subos4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65818000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65818000 | MTM(RYG(XD), TmmM,    REP(PS)))

/* sbr (G = S - G), (D = T - S) if (#D != #T) */

#define sbrosMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x65838000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x65838000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define sbrosMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65838000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65838000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define sbrosPrr(XG, PS, XS)                                                \
        sbros4rr(W(XG), W(PS), W(XG), W(XS))

#define sbrosPld(XG, PS, MS, DS)                                            \
        sbros4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define sbros4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65838000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65838000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define sbros4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65838000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65838000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define sbros_rr(XG, XS)                                                    \
        sbros3rr(W(XG), W(XG), W(XS))

#define sbros_ld(XG, MS, DS)                                                \
        sbros3ld(W(XG), W(XG), W(MS), W(DS))

#define sbros3rr(XD, XS, XT)                                                \
        EMITW(0x65800400 | MXM(REG(XD), REG(XT), REG(XS)))                  \
        EMITW(0x65800400 | MXM(RYG(XD), RYG(XT), RYG(XS)))

#define sbros3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65800400 | MXM(REG(XD), TmmM, REG(XS)))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65800400 | MXM(RYG(XD), TmmM, RYG(XS)))

/* mul (G = G * S), (D = S * T) if (#D != #T) */

#define mulosMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x65828000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x65828000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define mulosMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65828000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65828000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define mulosPrr(XG, PS, XS)                                                \
        mulos4rr(W(XG), W(PS), W(XG), W(XS))

#define mulosPld(XG, PS, MS, DS)                                            \
        mulos4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define mulos4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65828000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65828000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define mulos4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65828000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65828000 | MTM(RYG(XD), TmmM,    REP(PS)))

/* div (G = G / S), (D = S / T) if (#D != #T) */

#define divosMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x658D8000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x658D8000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define divosMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x658D8000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x658D8000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define divosPrr(XG, PS, XS)                                                \
        divos4rr(W(XG), W(PS), W(XG), W(XS))

#define divosPld(XG, PS, MS, DS)                                            \
        divos4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define divos4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x658D8000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x658D8000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define divos4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x658D8000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x658D8000 | MTM(RYG(XD), TmmM,    REP(PS)))

/* dvr (G = S / G), (D = T / S) if (#D != #T) */

#define dvrosMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x658C8000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x658C8000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define dvrosMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x658C8000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x658C8000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define dvrosPrr(XG, PS, XS)                                                \
        dvros4rr(W(XG), W(PS), W(XG), W(XS))

#define dvrosPld(XG, PS, MS, DS)                                            \
        dvros4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define dvros4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x658C8000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x658C8000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define dvros4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x658C8000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x658C8000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define dvros_rr(XG, XS)                                                    \
        EMITW(0x658C8000 | MXM(REG(XG), REG(XS), 0x00))                     \
        EMITW(0x658C8000 | MXM(RYG(XG), RYG(XS), 0x00))

#define dvros_ld(XG, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x658C8000 | MXM(REG(XG), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x658C8000 | MXM(RYG(XG), TmmM,    0x00))

#define dvros3rr(XD, XS, XT)                                                \
        movox_rr(W(XD), W(XS))                                              \
        dvros_rr(W(XD), W(XT))

#define dvros3ld(XD, XS, MT, DT)                                            \
        movox_rr(W(XD), W(XS))                                              \
        dvros_ld(W(XD), W(MT), W(DT))

/* sqr (D = sqrt S) */

#define sqrosMrr(XD, PS, XS)     /* merging-masking only */                 \
        EMITW(0x658DA000 | MTM(REG(XD), REG(XS), REG(PS)))                  \
        EMITW(0x658DA000 | MTM(RYG(XD), RYG(XS), REP(PS)))

#define sqrosMld(XD, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x658DA000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x658DA000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define sqrosPrr(XD, PS, XS)                                                \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x658DA000 | MTM(REG(XD), REG(XS), REG(PS)))                  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x658DA000 | MTM(RYG(XD), RYG(XS), REP(PS)))

#define sqrosPld(XD, PS, MS, DS)                                            \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04902000 | MTM(REG(XD), TmmM,    REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x658DA000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04902000 | MTM(RYG(XD), TmmM,    REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x658DA000 | MTM(RYG(XD), TmmM,    REP(PS)))

/* fma (G = G + S * T) if (#G != #S && #G != #T) */

#if RT_SIMD_COMPAT_FMA <= 1

#define fmaosMrr(XG, PS, XS, XT)     /* merging-masking only */             \
        EMITW(0x65A00000 | MTM(REG(XG), REG(XS), REG(PS)) | REG(XT) << 16)  \
        EMITW(0x65A00000 | MTM(RYG(XG), RYG(XS), REP(PS)) | RYG(XT) << 16)

#define fmaosMld(XG, PS, XS, MT, DT) /* merging-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65A00000 | MTM(REG(XG), REG(XS), REG(PS)) | TmmM << 16)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65A00000 | MTM(RYG(XG), RYG(XS), REP(PS)) | TmmM << 16)

#define fmaosPrr(XG, PS, XS, XT)                                            \
        EMITW(0x04902000 | MTM(REG(XG), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65A00000 | MTM(REG(XG), REG(XS), REG(PS)) | REG(XT) << 16)  \
        EMITW(0x04902000 | MTM(RYG(XG), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65A00000 | MTM(RYG(XG), RYG(XS), REP(PS)) | RYG(XT) << 16)

#define fmaosPld(XG, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(REG(XG), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65A00000 | MTM(REG(XG), REG(XS), REG(PS)) | TmmM << 16)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(RYG(XG), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65A00000 | MTM(RYG(XG), RYG(XS), REP(PS)) | TmmM << 16)

#endif /* RT_SIMD_COMPAT_FMA */

#if RT_SIMD_COMPAT_FMA == 2

#define fmaosMrr(XG, PS, XS, XT)     /* merging-masking only */             \
        movox_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulosMrr(W(XS), W(PS), W(XT))                                       \
        addosMrr(W(XG), W(PS), W(XS))                                       \
        movox_ld(W(XS), Mebp, inf_SCR01(0))

#define fmaosMld(XG, PS, XS, MT, DT) /* merging-masking only */             \
        movox_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulosMld(W(XS), W(PS), W(MT), W(DT))                                \
        addosMrr(W(XG), W(PS), W(XS))                                       \
        movox_ld(W(XS), Mebp, inf_SCR01(0))

#define fmaosPrr(XG, PS, XS, XT)                                            \
        movox_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulosPrr(W(XS), W(PS), W(XT))                                       \
        addosPrr(W(XG), W(PS), W(XS))                                       \
        movox_ld(W(XS), Mebp, inf_SCR01(0))

#define fmaosPld(XG, PS, XS, MT, DT)                                        \
        movox_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulosPld(W(XS), W(PS), W(MT), W(DT))                                \
        addosPrr(W(XG), W(PS), W(XS))                                       \
        movox_ld(W(XS), Mebp, inf_SCR01(0))

#endif /* RT_SIMD_COMPAT_FMA */

/* fms (G = G - S * T) if (#G != #S && #G != #T) */

#if RT_SIMD_COMPAT_FMS <= 1

#define fmsosMrr(XG, PS, XS, XT)     /* merging-masking only */             \
        EMITW(0x65A02000 | MTM(REG(XG), REG(XS), REG(PS)) | REG(XT) << 16)  \
        EMITW(0x65A02000 | MTM(RYG(XG), RYG(XS), REP(PS)) | RYG(XT) << 16)

#define fmsosMld(XG, PS, XS, MT, DT) /* merging-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65A02000 | MTM(REG(XG), REG(XS), REG(PS)) | TmmM << 16)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65A02000 | MTM(RYG(XG), RYG(XS), REP(PS)) | TmmM << 16)

#define fmsosPrr(XG, PS, XS, XT)                                            \
        EMITW(0x04902000 | MTM(REG(XG), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65A02000 | MTM(REG(XG), REG(XS), REG(PS)) | REG(XT) << 16)  \
        EMITW(0x04902000 | MTM(RYG(XG), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65A02000 | MTM(RYG(XG), RYG(XS), REP(PS)) | RYG(XT) << 16)

#define fmsosPld(XG, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(REG(XG), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65A02000 | MTM(REG(XG), REG(XS), REG(PS)) | TmmM << 16)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(RYG(XG), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65A02000 | MTM(RYG(XG), RYG(XS), REP(PS)) | TmmM << 16)

#endif /* RT_SIMD_COMPAT_FMS */

#if RT_SIMD_COMPAT_FMS == 2

#define fmsosMrr(XG, PS, XS, XT)     /* merging-masking only */             \
        movox_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulosMrr(W(XS), W(PS), W(XT))                                       \
        subosMrr(W(XG), W(PS), W(XS))                                       \
        movox_ld(W(XS), Mebp, inf_SCR01(0))

#define fmsosMld(XG, PS, XS, MT, DT) /* merging-masking only */             \
        movox_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulosMld(W(XS), W(PS), W(MT), W(DT))                                \
        subosMrr(W(XG), W(PS), W(XS))                                       \
        movox_ld(W(XS), Mebp, inf_SCR01(0))

#define fmsosPrr(XG, PS, XS, XT)                                            \
        movox_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulosPrr(W(XS), W(PS), W(XT))                                       \
        subosPrr(W(XG), W(PS), W(XS))                                       \
        movox_ld(W(XS), Mebp, inf_SCR01(0))

#define fmsosPld(XG, PS, XS, MT, DT)                                        \
        movox_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulosPld(W(XS), W(PS), W(MT), W(DT))                                \
        subosPrr(W(XG), W(PS), W(XS))                                       \
        movox_ld(W(XS), Mebp, inf_SCR01(0))

#endif /* RT_SIMD_COMPAT_FMS */

/* ceq (D = S == T ? 1 : 0) */

#define ceqosPrr(PD, XS, XT)                                                \
        EMITW(0x65806000 | MXM(REG(PD), REG(XS), REG(XT)))                  \
        EMITW(0x65806000 | MXM(REP(PD), RYG(XS), RYG(XT)))

#define ceqosPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65806000 | MXM(REG(PD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65806000 | MXM(REP(PD), RYG(XS), TmmM))

#define ceqos4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x65806000 | MXM(REG(PD), REG(XS), REG(XT)) | REG(PS) << 10)  \
        EMITW(0x65806000 | MXM(REP(PD), RYG(XS), RYG(XT)) | REP(PS) << 10)

#define ceqos4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65806000 | MXM(REG(PD), REG(XS), TmmM) | REG(PS) << 10)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65806000 | MXM(REP(PD), RYG(XS), TmmM) | RYG(PS) << 10)

/* cne (D = S != T ? 1 : 0) */

#define cneosPrr(PD, XS, XT)                                                \
        EMITW(0x65806010 | MXM(REG(PD), REG(XS), REG(XT)))                  \
        EMITW(0x65806010 | MXM(REP(PD), RYG(XS), RYG(XT)))

#define cneosPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65806010 | MXM(REG(PD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65806010 | MXM(REP(PD), RYG(XS), TmmM))

#define cneos4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x65806010 | MXM(REG(PD), REG(XS), REG(XT)) | REG(PS) << 10)  \
        EMITW(0x65806010 | MXM(REP(PD), RYG(XS), RYG(XT)) | REP(PS) << 10)

#define cneos4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65806010 | MXM(REG(PD), REG(XS), TmmM) | REG(PS) << 10)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65806010 | MXM(REP(PD), RYG(XS), TmmM) | REP(PS) << 10)

/* clt (D = S < T ? 1 : 0) */

#define cltosPrr(PD, XS, XT)                                                \
        EMITW(0x65804010 | MXM(REG(PD), REG(XT), REG(XS)))                  \
        EMITW(0x65804010 | MXM(REP(PD), RYG(XT), RYG(XS)))

#define cltosPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804010 | MXM(REG(PD), TmmM,    REG(XS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804010 | MXM(REP(PD), TmmM,    RYG(XS)))

#define cltos4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x65804010 | MXM(REG(PD), REG(XT), REG(XS)) | REG(PS) << 10)  \
        EMITW(0x65804010 | MXM(REP(PD), RYG(XT), RYG(XS)) | REP(PS) << 10)

#define cltos4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804010 | MXM(REG(PD), TmmM,    REG(XS)) | REG(PS) << 10)  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804010 | MXM(REP(PD), TmmM,    RYG(XS)) | REP(PS) << 10)

/* cle (D = S <= T ? 1 : 0) */

#define cleosPrr(PD, XS, XT)                                                \
        EMITW(0x65804000 | MXM(REG(PD), REG(XT), REG(XS)))                  \
        EMITW(0x65804000 | MXM(REP(PD), RYG(XT), RYG(XS)))

#define cleosPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804000 | MXM(REG(PD), TmmM,    REG(XS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804000 | MXM(REP(PD), TmmM,    RYG(XS)))

#define cleos4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x65804000 | MXM(REG(PD), REG(XT), REG(XS)) | REG(PS) << 10)  \
        EMITW(0x65804000 | MXM(REP(PD), RYG(XT), RYG(XS)) | REP(PS) << 10)

#define cleos4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804000 | MXM(REG(PD), TmmM,    REG(XS)) | REG(PS) << 10)  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804000 | MXM(REP(PD), TmmM,    RYG(XS)) | REP(PS) << 10)

/* cgt (D = S > T ? 1 : 0) */

#define cgtosPrr(PD, XS, XT)                                                \
        EMITW(0x65804010 | MXM(REG(PD), REG(XS), REG(XT)))                  \
        EMITW(0x65804010 | MXM(REP(PD), RYG(XS), RYG(XT)))

#define cgtosPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804010 | MXM(REG(PD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804010 | MXM(REP(PD), RYG(XS), TmmM))

#define cgtos4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x65804010 | MXM(REG(PD), REG(XS), REG(XT)) | REG(PS) << 10)  \
        EMITW(0x65804010 | MXM(REP(PD), RYG(XS), RYG(XT)) | REG(PS) << 10)

#define cgtos4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804010 | MXM(REG(PD), REG(XS), TmmM) | REG(PS) << 10)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804010 | MXM(REP(PD), RYG(XS), TmmM) | REP(PS) << 10)

/* cge (D = S >= T ? 1 : 0) */

#define cgeosPrr(PD, XS, XT)                                                \
        EMITW(0x65804000 | MXM(REG(PD), REG(XS), REG(XT)))                  \
        EMITW(0x65804000 | MXM(REP(PD), RYG(XS), RYG(XT)))

#define cgeosPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804000 | MXM(REG(PD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804000 | MXM(REP(PD), RYG(XS), TmmM))

#define cgeos4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x65804000 | MXM(REG(PD), REG(XS), REG(XT)) | REG(PS) << 10)  \
        EMITW(0x65804000 | MXM(REP(PD), RYG(XS), RYG(XT)) | REP(PS) << 10)

#define cgeos4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804000 | MXM(REG(PD), REG(XS), TmmM) | REG(PS) << 10)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804000 | MXM(REP(PD), RYG(XS), TmmM) | REP(PS) << 10)

/* mxx (D = mask-from-predicate S), (D = predicate-from-mask S) */

#define mmxox_rr(XD, PS)                                                    \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C000 | MXM(REG(XD), TmmQ,    REG(XD)) | REG(PS) << 10)  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C000 | MXM(RYG(XD), TmmQ,    RYG(XD)) | REP(PS) << 10)

#define mxmox_rr(PD, XS)                                                    \
        EMITW(0x2480A000 | MXM(REG(PD), REG(XS), TmmQ))                     \
        EMITW(0x2480A000 | MXM(REP(PD), RYG(XS), TmmQ))

/* mxj (jump to lb) if (S satisfies mask condition) - NONE, FULL */

#define mxjox_rx(PS, mask, lb)   /* destroys Reax, if S == mask jump lb */  \
        EMITW(0x25A08000 | MXM(Teax,    REG(PS), 0x00))                     \
        EMITW(0x25AC8800 | MXM(Teax,    REP(PS), 0x00))                     \
        xorwxZri(Reax, IM(RT_SIMD_MASK_##mask##32_SVE*RT_SIMD_WIDTH32))     \
        jezxx_lb(lb)

/* mov (D = S), predicated */

#define mxvox_rr(XD, PS, XS)     /* merging-masking only */                 \
        EMITW(0x05A0C000 | MXM(REG(XD), REG(XS), REG(XD)) | REG(PS) << 10)  \
        EMITW(0x05A0C000 | MXM(RYG(XD), RYG(XS), RYG(XD)) | REP(PS) << 10)

#define mxvox_ld(XD, PS, MS, DS) /* zeroing-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS)>>2, C3(DS), EMPTY2)\
        EMITW(0xA5404000 | MXM(REG(XD), MOD(MS), TDxx) | REG(PS) << 10)     \
        EMITW(0x11000000 | MTM(TDxx,    TDxx,    (0x10 * (RT_SIMD/256))>>2))\
        EMITW(0xA5404000 | MXM(RYG(XD), MOD(MS), TDxx) | REP(PS) << 10)

#define mxvox_st(XS, PS, MD, DD) /* merging-masking only */                 \
        AUW(SIB(MD),  EMPTY,  EMPTY,    MOD(MD), VAL(DD)>>2, C3(DD), EMPTY2)\
        EMITW(0xE5404000 | MXM(REG(XS), MOD(MD), TDxx) | REG(PS) << 10)     \
        EMITW(0x11000000 | MTM(TDxx,    TDxx,    (0x10 * (RT_SIMD/256))>>2))\
        EMITW(0xE5404000 | MXM(RYG(XS), MOD(MD), TDxx) | REP(PS) << 10)

#define selox_rr(XD, PS, XS, XT) /* (D = P == 0 ? S : T) */                 \
        EMITW(0x05A0C000 | MXM(REG(XD), REG(XT), REG(XS)) | REG(PS) << 10)  \
        EMITW(0x05A0C000 | MXM(RYG(XD), RYG(XT), RYG(XS)) | REP(PS) << 10)

#define selox_ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x05A0C000 | MXM(REG(XD), TmmM,    REG(XS)) | REG(PS) << 10)  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x05A0C000 | MXM(RYG(XD), TmmM,    RYG(XS)) | REP(PS) << 10)

#define gthox_ld(XD, PS, MS, XT) /* zeroing-masking only */                 \
        EMITW(0x85404000 | MXM(REG(XD), REG(MS), REG(XT)) | REG(PS) << 10)  \
        EMITW(0x85404000 | MXM(RYG(XD), REG(MS), RYG(XT)) | REP(PS) << 10)

#define gtiox_ld(XD, PS, MS, XT) /* zeroing-masking only */                 \
        EMITW(0x85604000 | MXM(REG(XD), REG(MS), REG(XT)) | REG(PS) << 10)  \
        EMITW(0x85604000 | MXM(RYG(XD), REG(MS), RYG(XT)) | REP(PS) << 10)

#define sctox_st(XS, PS, MD, XT) /* merging-masking only */                 \
        EMITW(0xE540C000 | MXM(REG(XS), REG(MD), REG(XT)) | REG(PS) << 10)  \
        EMITW(0xE540C000 | MXM(RYG(XS), REG(MD), RYG(XT)) | REP(PS) << 10)

#define sciox_st(XS, PS, MD, XT) /* merging-masking only */                 \
        EMITW(0xE560C000 | MXM(REG(XS), REG(MD), REG(XT)) | REG(PS) << 10)  \
        EMITW(0xE560C000 | MXM(RYG(XS), REG(MD), RYG(XT)) | REP(PS) << 10)

/* and (G = G & S), (D = S & T) if (#D != #T) */

#define andoxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x049A0000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x049A0000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define andoxMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x049A0000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x049A0000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define andoxPrr(XG, PS, XS)                                                \
        andox4rr(W(XG), W(PS), W(XG), W(XS))

#define andoxPld(XG, PS, MS, DS)                                            \
        andox4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define andox4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x049A0000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x049A0000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define andox4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x049A0000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x049A0000 | MTM(RYG(XD), TmmM,    REP(PS)))

/* orr (G = G | S), (D = S | T) if (#D != #T) */

#define orroxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x04980000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x04980000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define orroxMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04980000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04980000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define orroxPrr(XG, PS, XS)                                                \
        orrox4rr(W(XG), W(PS), W(XG), W(XS))

#define orroxPld(XG, PS, MS, DS)                                            \
        orrox4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define orrox4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04980000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04980000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define orrox4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04980000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04980000 | MTM(RYG(XD), TmmM,    REP(PS)))

/* xor (G = G ^ S), (D = S ^ T) if (#D != #T) */

#define xoroxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x04990000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x04990000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define xoroxMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04990000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04990000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define xoroxPrr(XG, PS, XS)                                                \
        xorox4rr(W(XG), W(PS), W(XG), W(XS))

#define xoroxPld(XG, PS, MS, DS)                                            \
        xorox4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define xorox4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04990000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04990000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define xorox4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04990000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04990000 | MTM(RYG(XD), TmmM,    REP(PS)))

/* not (D = ~S) */

#define notoxMrx(XG, PS)         /* merging-masking only */                 \
        notoxMrr(W(XG), W(PS), W(XG))

#define notoxMrr(XD, PS, XS)     /* merging-masking only */                 \
        EMITW(0x049EA000 | MTM(REG(XD), REG(XS), REG(PS)))                  \
        EMITW(0x049EA000 | MTM(RYG(XD), RYG(XS), REP(PS)))

#define notoxPrx(XG, PS)                                                    \
        notoxPrr(W(XG), W(PS), W(XG))

#define notoxPrr(XD, PS, XS)                                                \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x049EA000 | MTM(REG(XD), REG(XS), REG(PS)))                  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x049EA000 | MTM(RYG(XD), RYG(XS), REP(PS)))

/* add (G = G + S), (D = S + T) if (#D != #T) */

#define addoxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x04800000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x04800000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define addoxMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04800000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04800000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define addoxPrr(XG, PS, XS)                                                \
        addox4rr(W(XG), W(PS), W(XG), W(XS))

#define addoxPld(XG, PS, MS, DS)                                            \
        addox4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define addox4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04800000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04800000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define addox4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04800000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04800000 | MTM(RYG(XD), TmmM,    REP(PS)))

/* sub (G = G - S), (D = S - T) if (#D != #T) */

#define suboxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x04810000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x04810000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define suboxMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04810000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04810000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define suboxPrr(XG, PS, XS)                                                \
        subox4rr(W(XG), W(PS), W(XG), W(XS))

#define suboxPld(XG, PS, MS, DS)                                            \
        subox4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define subox4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04810000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04810000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define subox4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04810000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04810000 | MTM(RYG(XD), TmmM,    REP(PS)))

/* sbr (G = S - G), (D = T - S) if (#D != #T) */

#define sbroxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x04830000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x04830000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define sbroxMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04830000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04830000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define sbroxPrr(XG, PS, XS)                                                \
        sbrox4rr(W(XG), W(PS), W(XG), W(XS))

#define sbroxPld(XG, PS, MS, DS)                                            \
        sbrox4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define sbrox4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04830000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04830000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define sbrox4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04830000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04830000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define sbrox_rr(XG, XS)                                                    \
        sbrox3rr(W(XG), W(XG), W(XS))

#define sbrox_ld(XG, MS, DS)                                                \
        sbrox3ld(W(XG), W(XG), W(MS), W(DS))

#define sbrox3rr(XD, XS, XT)                                                \
        EMITW(0x04A00400 | MXM(REG(XD), REG(XT), REG(XS)))                  \
        EMITW(0x04A00400 | MXM(RYG(XD), RYG(XT), RYG(XS)))

#define sbrox3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04A00400 | MXM(REG(XD), TmmM, REG(XS)))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04A00400 | MXM(RYG(XD), TmmM, RYG(XS)))

/* mul (G = G * S), (D = S * T) if (#D != #T) */

#define muloxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x04900000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x04900000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define muloxMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04900000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04900000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define muloxPrr(XG, PS, XS)                                                \
        mulox4rr(W(XG), W(PS), W(XG), W(XS))

#define muloxPld(XG, PS, MS, DS)                                            \
        mulox4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define mulox4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04900000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04900000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define mulox4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04900000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04900000 | MTM(RYG(XD), TmmM,    REP(PS)))

/* ceq (D = S == T ? 1 : 0) */

#define ceqoxPrr(PD, XS, XT)                                                \
        EMITW(0x2480A000 | MXM(REG(PD), REG(XS), REG(XT)))                  \
        EMITW(0x2480A000 | MXM(REP(PD), RYG(XS), RYG(XT)))

#define ceqoxPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x2480A000 | MXM(REG(PD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x2480A000 | MXM(REP(PD), RYG(XS), TmmM))

#define ceqox4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x2480A000 | MXM(REG(PD), REG(XS), REG(XT)) | REG(PS) << 10)  \
        EMITW(0x2480A000 | MXM(REP(PD), RYG(XS), RYG(XT)) | REP(PS) << 10)

#define ceqox4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x2480A000 | MXM(REG(PD), REG(XS), TmmM) | REG(PS) << 10)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x2480A000 | MXM(REP(PD), RYG(XS), TmmM) | RYG(PS) << 10)

/* cne (D = S != T ? 1 : 0) */

#define cneoxPrr(PD, XS, XT)                                                \
        EMITW(0x2480A010 | MXM(REG(PD), REG(XS), REG(XT)))                  \
        EMITW(0x2480A010 | MXM(REP(PD), RYG(XS), RYG(XT)))

#define cneoxPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x2480A010 | MXM(REG(PD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x2480A010 | MXM(REP(PD), RYG(XS), TmmM))

#define cneox4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x2480A010 | MXM(REG(PD), REG(XS), REG(XT)) | REG(PS) << 10)  \
        EMITW(0x2480A010 | MXM(REP(PD), RYG(XS), RYG(XT)) | REP(PS) << 10)

#define cneox4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x2480A010 | MXM(REG(PD), REG(XS), TmmM) | REG(PS) << 10)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x2480A010 | MXM(REP(PD), RYG(XS), TmmM) | REP(PS) << 10)

/* clt (D = S < T ? 1 : 0), unsigned */

#define cltoxPrr(PD, XS, XT)                                                \
        EMITW(0x24800010 | MXM(REG(PD), REG(XT), REG(XS)))                  \
        EMITW(0x24800010 | MXM(REP(PD), RYG(XT), RYG(XS)))

#define cltoxPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800010 | MXM(REG(PD), TmmM,    REG(XS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800010 | MXM(REP(PD), TmmM,    RYG(XS)))

#define cltox4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x24800010 | MXM(REG(PD), REG(XT), REG(XS)) | REG(PS) << 10)  \
        EMITW(0x24800010 | MXM(REP(PD), RYG(XT), RYG(XS)) | REP(PS) << 10)

#define cltox4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800010 | MXM(REG(PD), TmmM,    REG(XS)) | REG(PS) << 10)  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800010 | MXM(REP(PD), TmmM,    RYG(XS)) | REP(PS) << 10)

/* clt (D = S < T ? 1 : 0), signed */

#define cltonPrr(PD, XS, XT)                                                \
        EMITW(0x24808010 | MXM(REG(PD), REG(XT), REG(XS)))                  \
        EMITW(0x24808010 | MXM(REP(PD), RYG(XT), RYG(XS)))

#define cltonPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808010 | MXM(REG(PD), TmmM,    REG(XS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808010 | MXM(REP(PD), TmmM,    RYG(XS)))

#define clton4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x24808010 | MXM(REG(PD), REG(XT), REG(XS)) | REG(PS) << 10)  \
        EMITW(0x24808010 | MXM(REP(PD), RYG(XT), RYG(XS)) | REP(PS) << 10)

#define clton4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808010 | MXM(REG(PD), TmmM,    REG(XS)) | REG(PS) << 10)  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808010 | MXM(REP(PD), TmmM,    RYG(XS)) | REP(PS) << 10)

/* cle (D = S <= T ? 1 : 0), unsigned */

#define cleoxPrr(PD, XS, XT)                                                \
        EMITW(0x24800000 | MXM(REG(PD), REG(XT), REG(XS)))                  \
        EMITW(0x24800000 | MXM(REP(PD), RYG(XT), RYG(XS)))

#define cleoxPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800000 | MXM(REG(PD), TmmM,    REG(XS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800000 | MXM(REP(PD), TmmM,    RYG(XS)))

#define cleox4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x24800000 | MXM(REG(PD), REG(XT), REG(XS)) | REG(PS) << 10)  \
        EMITW(0x24800000 | MXM(REP(PD), RYG(XT), RYG(XS)) | REP(PS) << 10)

#define cleox4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800000 | MXM(REG(PD), TmmM,    REG(XS)) | REG(PS) << 10)  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800000 | MXM(REP(PD), TmmM,    RYG(XS)) | REP(PS) << 10)

/* cle (D = S <= T ? 1 : 0), signed */

#define cleonPrr(PD, XS, XT)                                                \
        EMITW(0x24808000 | MXM(REG(PD), REG(XT), REG(XS)))                  \
        EMITW(0x24808000 | MXM(REP(PD), RYG(XT), RYG(XS)))

#define cleonPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808000 | MXM(REG(PD), TmmM,    REG(XS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808000 | MXM(REP(PD), TmmM,    RYG(XS)))

#define cleon4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x24808000 | MXM(REG(PD), REG(XT), REG(XS)) | REG(PS) << 10)  \
        EMITW(0x24808000 | MXM(REP(PD), RYG(XT), RYG(XS)) | REP(PS) << 10)

#define cleon4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808000 | MXM(REG(PD), TmmM,    REG(XS)) | REG(PS) << 10)  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808000 | MXM(REP(PD), TmmM,    RYG(XS)) | REP(PS) << 10)

/* cgt (D = S > T ? 1 : 0), unsigned */

#define cgtoxPrr(PD, XS, XT)                                                \
        EMITW(0x24800010 | MXM(REG(PD), REG(XS), REG(XT)))                  \
        EMITW(0x24800010 | MXM(REP(PD), RYG(XS), RYG(XT)))

#define cgtoxPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800010 | MXM(REG(PD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800010 | MXM(REP(PD), RYG(XS), TmmM))

#define cgtox4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x24800010 | MXM(REG(PD), REG(XS), REG(XT)) | REG(PS) << 10)  \
        EMITW(0x24800010 | MXM(REP(PD), RYG(XS), RYG(XT)) | REG(PS) << 10)

#define cgtox4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800010 | MXM(REG(PD), REG(XS), TmmM) | REG(PS) << 10)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800010 | MXM(REP(PD), RYG(XS), TmmM) | REP(PS) << 10)

/* cgt (D = S > T ? 1 : 0), signed */

#define cgtonPrr(PD, XS, XT)                                                \
        EMITW(0x24808010 | MXM(REG(PD), REG(XS), REG(XT)))                  \
        EMITW(0x24808010 | MXM(REP(PD), RYG(XS), RYG(XT)))

#define cgtonPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808010 | MXM(REG(PD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808010 | MXM(REP(PD), RYG(XS), TmmM))

#define cgton4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x24808010 | MXM(REG(PD), REG(XS), REG(XT)) | REG(PS) << 10)  \
        EMITW(0x24808010 | MXM(REP(PD), RYG(XS), RYG(XT)) | REG(PS) << 10)

#define cgton4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808010 | MXM(REG(PD), REG(XS), TmmM) | REG(PS) << 10)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808010 | MXM(REP(PD), RYG(XS), TmmM) | REP(PS) << 10)

/* cge (D = S >= T ? 1 : 0), unsigned */

#define cgeoxPrr(PD, XS, XT)                                                \
        EMITW(0x24800000 | MXM(REG(PD), REG(XS), REG(XT)))                  \
        EMITW(0x24800000 | MXM(REP(PD), RYG(XS), RYG(XT)))

#define cgeoxPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800000 | MXM(REG(PD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800000 | MXM(REP(PD), RYG(XS), TmmM))

#define cgeox4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x24800000 | MXM(REG(PD), REG(XS), REG(XT)) | REG(PS) << 10)  \
        EMITW(0x24800000 | MXM(REP(PD), RYG(XS), RYG(XT)) | REP(PS) << 10)

#define cgeox4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800000 | MXM(REG(PD), REG(XS), TmmM) | REG(PS) << 10)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800000 | MXM(REP(PD), RYG(XS), TmmM) | REP(PS) << 10)

/* cge (D = S >= T ? 1 : 0), signed */

#define cgeonPrr(PD, XS, XT)                                                \
        EMITW(0x24808000 | MXM(REG(PD), REG(XS), REG(XT)))                  \
        EMITW(0x24808000 | MXM(REP(PD), RYG(XS), RYG(XT)))

#define cgeonPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808000 | MXM(REG(PD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808000 | MXM(REP(PD), RYG(XS), TmmM))

#define cgeon4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x24808000 | MXM(REG(PD), REG(XS), REG(XT)) | REG(PS) << 10)  \
        EMITW(0x24808000 | MXM(REP(PD), RYG(XS), RYG(XT)) | REP(PS) << 10)

#define cgeon4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808000 | MXM(REG(PD), REG(XS), TmmM) | REG(PS) << 10)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808000 | MXM(REP(PD), RYG(XS), TmmM) | REP(PS) << 10)

/******************************************************************************/
/**********************************   SIMD   **********************************/
/******************************************************************************/

/* elm (D = S), store first SIMD element with natural alignment
 * allows to decouple scalar subset from SIMD where appropriate */

#define elmox_st(XS, MD, DD) /* 1st elem as in mem with SIMD load/store */  \
        movrs_st(W(XS), W(MD), W(DD))

/***************   packed single-precision generic move/logic   ***************/

/* mov (D = S) */

#define movox_rr(XD, XS)                                                    \
        EMITW(0x04603000 | MXM(REG(XD), REG(XS), REG(XS)))                  \
        EMITW(0x04603000 | MXM(RYG(XD), RYG(XS), RYG(XS)))

#define movox_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(REG(XD), MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x85804000 | MPM(RYG(XD), MOD(MS), VZL(DS), B3(DS), K1(DS)))

#define movox_st(XS, MD, DD)                                                \
        AUW(SIB(MD),  EMPTY,  EMPTY,    MOD(MD), VAL(DD), A1(DD), EMPTY2)   \
        EMITW(0xE5804000 | MPM(REG(XS), MOD(MD), VAL(DD), B3(DD), K1(DD)))  \
        EMITW(0xE5804000 | MPM(RYG(XS), MOD(MD), VZL(DD), B3(DD), K1(DD)))

/* mmv (G = G mask-merge S) where (mask-elem: 0 keeps G, -1 picks S)
 * uses Xmm0 implicitly as a mask register, destroys Xmm0, 0-masked XS elems */

#define mmvox_rr(XG, XS)                                                    \
        EMITW(0x2480A000 | MXM(0x01,    Tmm0,    TmmQ))                     \
        EMITW(0x05A0C400 | MXM(REG(XG), REG(XS), REG(XG)))                  \
        EMITW(0x2480A000 | MXM(0x01,    Tmm0+16, TmmQ))                     \
        EMITW(0x05A0C400 | MXM(RYG(XG), RYG(XS), RYG(XG)))

#define mmvox_ld(XG, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x2480A000 | MXM(0x01,    Tmm0,    TmmQ))                     \
        EMITW(0x05A0C400 | MXM(REG(XG), TmmM,    REG(XG)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x2480A000 | MXM(0x01,    Tmm0+16, TmmQ))                     \
        EMITW(0x05A0C400 | MXM(RYG(XG), TmmM,    RYG(XG)))

#define mmvox_st(XS, MG, DG)                                                \
        AUW(SIB(MG),  EMPTY,  EMPTY,    MOD(MG), VAL(DG), A1(DG), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MG), VAL(DG), B3(DG), K1(DG)))  \
        EMITW(0x2480A000 | MXM(0x01,    Tmm0,    TmmQ))                     \
        EMITW(0x05A0C400 | MXM(TmmM,    REG(XS), TmmM))                     \
        EMITW(0xE5804000 | MPM(TmmM,    MOD(MG), VAL(DG), B3(DG), K1(DG)))  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MG), VZL(DG), B3(DG), K1(DG)))  \
        EMITW(0x2480A000 | MXM(0x01,    Tmm0+16, TmmQ))                     \
        EMITW(0x05A0C400 | MXM(TmmM,    RYG(XS), TmmM))                     \
        EMITW(0xE5804000 | MPM(TmmM,    MOD(MG), VZL(DG), B3(DG), K1(DG)))

/* and (G = G & S), (D = S & T) if (#D != #T) */

#define andox_rr(XG, XS)                                                    \
        andox3rr(W(XG), W(XG), W(XS))

#define andox_ld(XG, MS, DS)                                                \
        andox3ld(W(XG), W(XG), W(MS), W(DS))

#define andox3rr(XD, XS, XT)                                                \
        EMITW(0x04203000 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x04203000 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define andox3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04203000 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04203000 | MXM(RYG(XD), RYG(XS), TmmM))

/* ann (G = ~G & S), (D = ~S & T) if (#D != #T) */

#define annox_rr(XG, XS)                                                    \
        annox3rr(W(XG), W(XG), W(XS))

#define annox_ld(XG, MS, DS)                                                \
        annox3ld(W(XG), W(XG), W(MS), W(DS))

#define annox3rr(XD, XS, XT)                                                \
        EMITW(0x04E03000 | MXM(REG(XD), REG(XT), REG(XS)))                  \
        EMITW(0x04E03000 | MXM(RYG(XD), RYG(XT), RYG(XS)))

#define annox3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04E03000 | MXM(REG(XD), TmmM,    REG(XS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04E03000 | MXM(RYG(XD), TmmM,    RYG(XS)))

/* orr (G = G | S), (D = S | T) if (#D != #T) */

#define orrox_rr(XG, XS)                                                    \
        orrox3rr(W(XG), W(XG), W(XS))

#define orrox_ld(XG, MS, DS)                                                \
        orrox3ld(W(XG), W(XG), W(MS), W(DS))

#define orrox3rr(XD, XS, XT)                                                \
        EMITW(0x04603000 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x04603000 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define orrox3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04603000 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04603000 | MXM(RYG(XD), RYG(XS), TmmM))

/* orn (G = ~G | S), (D = ~S | T) if (#D != #T) */

#define ornox_rr(XG, XS)                                                    \
        notox_rx(W(XG))                                                     \
        orrox_rr(W(XG), W(XS))

#define ornox_ld(XG, MS, DS)                                                \
        notox_rx(W(XG))                                                     \
        orrox_ld(W(XG), W(MS), W(DS))

#define ornox3rr(XD, XS, XT)                                                \
        notox_rr(W(XD), W(XS))                                              \
        orrox_rr(W(XD), W(XT))

#define ornox3ld(XD, XS, MT, DT)                                            \
        notox_rr(W(XD), W(XS))                                              \
        orrox_ld(W(XD), W(MT), W(DT))

/* xor (G = G ^ S), (D = S ^ T) if (#D != #T) */

#define xorox_rr(XG, XS)                                                    \
        xorox3rr(W(XG), W(XG), W(XS))

#define xorox_ld(XG, MS, DS)                                                \
        xorox3ld(W(XG), W(XG), W(MS), W(DS))

#define xorox3rr(XD, XS, XT)                                                \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define xorox3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XS), TmmM))

/* not (G = ~G), (D = ~S) */

#define notox_rx(XG)                                                        \
        notox_rr(W(XG), W(XG))

#define notox_rr(XD, XS)                                                    \
        EMITW(0x049EA000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x049EA000 | MXM(RYG(XD), RYG(XS), 0x00))

/************   packed single-precision floating-point arithmetic   ***********/

/* neg (G = -G), (D = -S) */

#define negos_rx(XG)                                                        \
        negos_rr(W(XG), W(XG))

#define negos_rr(XD, XS)                                                    \
        EMITW(0x049DA000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x049DA000 | MXM(RYG(XD), RYG(XS), 0x00))

/* add (G = G + S), (D = S + T) if (#D != #T) */

#define addos_rr(XG, XS)                                                    \
        addos3rr(W(XG), W(XG), W(XS))

#define addos_ld(XG, MS, DS)                                                \
        addos3ld(W(XG), W(XG), W(MS), W(DS))

#define addos3rr(XD, XS, XT)                                                \
        EMITW(0x65800000 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x65800000 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define addos3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65800000 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65800000 | MXM(RYG(XD), RYG(XS), TmmM))

        /* adp, adh are defined in rtbase.h (first 15-regs only)
         * under "COMMON SIMD INSTRUCTIONS" section */

/* sub (G = G - S), (D = S - T) if (#D != #T) */

#define subos_rr(XG, XS)                                                    \
        subos3rr(W(XG), W(XG), W(XS))

#define subos_ld(XG, MS, DS)                                                \
        subos3ld(W(XG), W(XG), W(MS), W(DS))

#define subos3rr(XD, XS, XT)                                                \
        EMITW(0x65800400 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x65800400 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define subos3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65800400 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65800400 | MXM(RYG(XD), RYG(XS), TmmM))

/* mul (G = G * S), (D = S * T) if (#D != #T) */

#define mulos_rr(XG, XS)                                                    \
        mulos3rr(W(XG), W(XG), W(XS))

#define mulos_ld(XG, MS, DS)                                                \
        mulos3ld(W(XG), W(XG), W(MS), W(DS))

#define mulos3rr(XD, XS, XT)                                                \
        EMITW(0x65800800 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x65800800 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define mulos3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65800800 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65800800 | MXM(RYG(XD), RYG(XS), TmmM))

        /* mlp, mlh are defined in rtbase.h
         * under "COMMON SIMD INSTRUCTIONS" section */

/* div (G = G / S), (D = S / T) if (#D != #T) and on ARMv7 if (#D != #S) */

#define divos_rr(XG, XS)                                                    \
        EMITW(0x658D8000 | MXM(REG(XG), REG(XS), 0x00))                     \
        EMITW(0x658D8000 | MXM(RYG(XG), RYG(XS), 0x00))

#define divos_ld(XG, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x658D8000 | MXM(REG(XG), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x658D8000 | MXM(RYG(XG), TmmM,    0x00))

#define divos3rr(XD, XS, XT)                                                \
        movox_rr(W(XD), W(XS))                                              \
        divos_rr(W(XD), W(XT))

#define divos3ld(XD, XS, MT, DT)                                            \
        movox_rr(W(XD), W(XS))                                              \
        divos_ld(W(XD), W(MT), W(DT))

/* sqr (D = sqrt S) */

#define sqros_rr(XD, XS)                                                    \
        EMITW(0x658DA000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x658DA000 | MXM(RYG(XD), RYG(XS), 0x00))

#define sqros_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x658DA000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x658DA000 | MXM(RYG(XD), TmmM,    0x00))

/* cbr (D = cbrt S) */

        /* cbe, cbs, cbr are defined in rtbase.h
         * under "COMMON SIMD INSTRUCTIONS" section */

/* rcp (D = 1.0 / S)
 * accuracy/behavior may vary across supported targets, use accordingly */

#if RT_SIMD_COMPAT_RCP != 1

#define rceos_rr(XD, XS)                                                    \
        EMITW(0x658E3000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x658E3000 | MXM(RYG(XD), RYG(XS), 0x00))

#define rcsos_rr(XG, XS) /* destroys XS */                                  \
        EMITW(0x65801800 | MXM(REG(XS), REG(XS), REG(XG)))                  \
        EMITW(0x65800800 | MXM(REG(XG), REG(XG), REG(XS)))                  \
        EMITW(0x65801800 | MXM(RYG(XS), RYG(XS), RYG(XG)))                  \
        EMITW(0x65800800 | MXM(RYG(XG), RYG(XG), RYG(XS)))

#endif /* RT_SIMD_COMPAT_RCP */

        /* rce, rcs, rcp are defined in rtconf.h
         * under "COMMON SIMD INSTRUCTIONS" section */

/* rsq (D = 1.0 / sqrt S)
 * accuracy/behavior may vary across supported targets, use accordingly */

#if RT_SIMD_COMPAT_RSQ != 1

#define rseos_rr(XD, XS)                                                    \
        EMITW(0x658F3000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x658F3000 | MXM(RYG(XD), RYG(XS), 0x00))

#define rssos_rr(XG, XS) /* destroys XS */                                  \
        EMITW(0x65800800 | MXM(REG(XS), REG(XS), REG(XG)))                  \
        EMITW(0x65801C00 | MXM(REG(XS), REG(XS), REG(XG)))                  \
        EMITW(0x65800800 | MXM(REG(XG), REG(XG), REG(XS)))                  \
        EMITW(0x65800800 | MXM(RYG(XS), RYG(XS), RYG(XG)))                  \
        EMITW(0x65801C00 | MXM(RYG(XS), RYG(XS), RYG(XG)))                  \
        EMITW(0x65800800 | MXM(RYG(XG), RYG(XG), RYG(XS)))

#endif /* RT_SIMD_COMPAT_RSQ */

        /* rse, rss, rsq are defined in rtconf.h
         * under "COMMON SIMD INSTRUCTIONS" section */

/* fma (G = G + S * T) if (#G != #S && #G != #T)
 * NOTE: x87 fpu-fallbacks for fma/fms use round-to-nearest mode by default,
 * enable RT_SIMD_COMPAT_FMR for current SIMD rounding mode to be honoured */

#if RT_SIMD_COMPAT_FMA <= 1

#define fmaos_rr(XG, XS, XT)                                                \
        EMITW(0x65A00000 | MXM(REG(XG), REG(XS), REG(XT)))                  \
        EMITW(0x65A00000 | MXM(RYG(XG), RYG(XS), RYG(XT)))

#define fmaos_ld(XG, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65A00000 | MXM(REG(XG), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65A00000 | MXM(RYG(XG), RYG(XS), TmmM))

#endif /* RT_SIMD_COMPAT_FMA */

/* fms (G = G - S * T) if (#G != #S && #G != #T)
 * NOTE: due to final negation being outside of rounding on all POWER systems
 * only symmetric rounding modes (RN, RZ) are compatible across all targets */

#if RT_SIMD_COMPAT_FMS <= 1

#define fmsos_rr(XG, XS, XT)                                                \
        EMITW(0x65A02000 | MXM(REG(XG), REG(XS), REG(XT)))                  \
        EMITW(0x65A02000 | MXM(RYG(XG), RYG(XS), RYG(XT)))

#define fmsos_ld(XG, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65A02000 | MXM(REG(XG), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65A02000 | MXM(RYG(XG), RYG(XS), TmmM))

#endif /* RT_SIMD_COMPAT_FMS */

/*************   packed single-precision floating-point compare   *************/

/* min (G = G < S ? G : S), (D = S < T ? S : T) if (#D != #T) */

#define minos_rr(XG, XS)                                                    \
        EMITW(0x65878000 | MXM(REG(XG), REG(XS), 0x00))                     \
        EMITW(0x65878000 | MXM(RYG(XG), RYG(XS), 0x00))

#define minos_ld(XG, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65878000 | MXM(REG(XG), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65878000 | MXM(RYG(XG), TmmM,    0x00))

#define minos3rr(XD, XS, XT)                                                \
        movox_rr(W(XD), W(XS))                                              \
        minos_rr(W(XD), W(XT))

#define minos3ld(XD, XS, MT, DT)                                            \
        movox_rr(W(XD), W(XS))                                              \
        minos_ld(W(XD), W(MT), W(DT))

        /* mnp, mnh are defined in rtbase.h
         * under "COMMON SIMD INSTRUCTIONS" section */

/* max (G = G > S ? G : S), (D = S > T ? S : T) if (#D != #T) */

#define maxos_rr(XG, XS)                                                    \
        EMITW(0x65868000 | MXM(REG(XG), REG(XS), 0x00))                     \
        EMITW(0x65868000 | MXM(RYG(XG), RYG(XS), 0x00))

#define maxos_ld(XG, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65868000 | MXM(REG(XG), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65868000 | MXM(RYG(XG), TmmM,    0x00))

#define maxos3rr(XD, XS, XT)                                                \
        movox_rr(W(XD), W(XS))                                              \
        maxos_rr(W(XD), W(XT))

#define maxos3ld(XD, XS, MT, DT)                                            \
        movox_rr(W(XD), W(XS))                                              \
        maxos_ld(W(XD), W(MT), W(DT))

        /* mxp, mxh are defined in rtbase.h
         * under "COMMON SIMD INSTRUCTIONS" section */

/* ceq (G = G == S ? -1 : 0), (D = S == T ? -1 : 0) if (#D != #T) */

#define ceqos_rr(XG, XS)                                                    \
        ceqos3rr(W(XG), W(XG), W(XS))

#define ceqos_ld(XG, MS, DS)                                                \
        ceqos3ld(W(XG), W(XG), W(MS), W(DS))

#define ceqos3rr(XD, XS, XT)                                                \
        EMITW(0x65806000 | MXM(0x01,    REG(XS), REG(XT)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x65806000 | MXM(0x01,    RYG(XS), RYG(XT)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

#define ceqos3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65806000 | MXM(0x01,    REG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65806000 | MXM(0x01,    RYG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

/* cne (G = G != S ? -1 : 0), (D = S != T ? -1 : 0) if (#D != #T) */

#define cneos_rr(XG, XS)                                                    \
        cneos3rr(W(XG), W(XG), W(XS))

#define cneos_ld(XG, MS, DS)                                                \
        cneos3ld(W(XG), W(XG), W(MS), W(DS))

#define cneos3rr(XD, XS, XT)                                                \
        EMITW(0x65806010 | MXM(0x01,    REG(XS), REG(XT)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x65806010 | MXM(0x01,    RYG(XS), RYG(XT)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

#define cneos3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65806010 | MXM(0x01,    REG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65806010 | MXM(0x01,    RYG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

/* clt (G = G < S ? -1 : 0), (D = S < T ? -1 : 0) if (#D != #T) */

#define cltos_rr(XG, XS)                                                    \
        cltos3rr(W(XG), W(XG), W(XS))

#define cltos_ld(XG, MS, DS)                                                \
        cltos3ld(W(XG), W(XG), W(MS), W(DS))

#define cltos3rr(XD, XS, XT)                                                \
        EMITW(0x65804010 | MXM(0x01,    REG(XT), REG(XS)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x65804010 | MXM(0x01,    RYG(XT), RYG(XS)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

#define cltos3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804010 | MXM(0x01,    TmmM,    REG(XS)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804010 | MXM(0x01,    TmmM,    RYG(XS)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

/* cle (G = G <= S ? -1 : 0), (D = S <= T ? -1 : 0) if (#D != #T) */

#define cleos_rr(XG, XS)                                                    \
        cleos3rr(W(XG), W(XG), W(XS))

#define cleos_ld(XG, MS, DS)                                                \
        cleos3ld(W(XG), W(XG), W(MS), W(DS))

#define cleos3rr(XD, XS, XT)                                                \
        EMITW(0x65804000 | MXM(0x01,    REG(XT), REG(XS)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x65804000 | MXM(0x01,    RYG(XT), RYG(XS)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

#define cleos3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804000 | MXM(0x01,    TmmM,    REG(XS)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804000 | MXM(0x01,    TmmM,    RYG(XS)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

/* cgt (G = G > S ? -1 : 0), (D = S > T ? -1 : 0) if (#D != #T) */

#define cgtos_rr(XG, XS)                                                    \
        cgtos3rr(W(XG), W(XG), W(XS))

#define cgtos_ld(XG, MS, DS)                                                \
        cgtos3ld(W(XG), W(XG), W(MS), W(DS))

#define cgtos3rr(XD, XS, XT)                                                \
        EMITW(0x65804010 | MXM(0x01,    REG(XS), REG(XT)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x65804010 | MXM(0x01,    RYG(XS), RYG(XT)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

#define cgtos3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804010 | MXM(0x01,    REG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804010 | MXM(0x01,    RYG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

/* cge (G = G >= S ? -1 : 0), (D = S >= T ? -1 : 0) if (#D != #T) */

#define cgeos_rr(XG, XS)                                                    \
        cgeos3rr(W(XG), W(XG), W(XS))

#define cgeos_ld(XG, MS, DS)                                                \
        cgeos3ld(W(XG), W(XG), W(MS), W(DS))

#define cgeos3rr(XD, XS, XT)                                                \
        EMITW(0x65804000 | MXM(0x01,    REG(XS), REG(XT)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x65804000 | MXM(0x01,    RYG(XS), RYG(XT)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

#define cgeos3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804000 | MXM(0x01,    REG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65804000 | MXM(0x01,    RYG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

/* mkj (jump to lb) if (S satisfies mask condition) */

#define RT_SIMD_MASK_NONE32_SVE     0x00    /* none satisfy the condition */
#define RT_SIMD_MASK_FULL32_SVE     0x01    /*  all satisfy the condition */

#define mkjox_rx(XS, mask, lb)   /* destroys Reax, if S == mask jump lb */  \
        EMITW(0x04203000 | MXM(TmmM,    REG(XS), RYG(XS)) |                 \
                     (1 - RT_SIMD_MASK_##mask##32_SVE) << 22)               \
        EMITW(0x04982000 | MXM(TmmM,    TmmM,    0x00) |                    \
                          RT_SIMD_MASK_##mask##32_SVE << 17)                \
        EMITW(0x0E043C00 | MXM(TEax,    TmmM,    0x00))                     \
        addwxZri(Reax, IB(RT_SIMD_MASK_##mask##32_SVE))                     \
        jezxx_lb(lb)

/*************   packed single-precision floating-point convert   *************/

/* cvz (D = fp-to-signed-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks)
 * NOTE: due to compatibility with legacy targets, fp32 SIMD fp-to-int
 * round instructions are only accurate within 32-bit signed int range */

#define rnzos_rr(XD, XS)     /* round towards zero */                       \
        EMITW(0x6583A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6583A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define rnzos_ld(XD, MS, DS) /* round towards zero */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6583A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6583A000 | MXM(RYG(XD), TmmM,    0x00))

#define cvzos_rr(XD, XS)     /* round towards zero */                       \
        EMITW(0x659CA000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x659CA000 | MXM(RYG(XD), RYG(XS), 0x00))

#define cvzos_ld(XD, MS, DS) /* round towards zero */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x659CA000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x659CA000 | MXM(RYG(XD), TmmM,    0x00))

/* cvp (D = fp-to-signed-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: due to compatibility with legacy targets, fp32 SIMD fp-to-int
 * round instructions are only accurate within 32-bit signed int range */

#define rnpos_rr(XD, XS)     /* round towards +inf */                       \
        EMITW(0x6581A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6581A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define rnpos_ld(XD, MS, DS) /* round towards +inf */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6581A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6581A000 | MXM(RYG(XD), TmmM,    0x00))

#define cvpos_rr(XD, XS)     /* round towards +inf */                       \
        rnpos_rr(W(XD), W(XS))                                              \
        cvzos_rr(W(XD), W(XD))

#define cvpos_ld(XD, MS, DS) /* round towards +inf */                       \
        rnpos_ld(W(XD), W(MS), W(DS))                                       \
        cvzos_rr(W(XD), W(XD))

/* cvm (D = fp-to-signed-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: due to compatibility with legacy targets, fp32 SIMD fp-to-int
 * round instructions are only accurate within 32-bit signed int range */

#define rnmos_rr(XD, XS)     /* round towards -inf */                       \
        EMITW(0x6582A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6582A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define rnmos_ld(XD, MS, DS) /* round towards -inf */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6582A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6582A000 | MXM(RYG(XD), TmmM,    0x00))

#define cvmos_rr(XD, XS)     /* round towards -inf */                       \
        rnmos_rr(W(XD), W(XS))                                              \
        cvzos_rr(W(XD), W(XD))

#define cvmos_ld(XD, MS, DS) /* round towards -inf */                       \
        rnmos_ld(W(XD), W(MS), W(DS))                                       \
        cvzos_rr(W(XD), W(XD))

/* cvn (D = fp-to-signed-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: due to compatibility with legacy targets, fp32 SIMD fp-to-int
 * round instructions are only accurate within 32-bit signed int range */

#define rnnos_rr(XD, XS)     /* round towards near */                       \
        EMITW(0x6580A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6580A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define rnnos_ld(XD, MS, DS) /* round towards near */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6580A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6580A000 | MXM(RYG(XD), TmmM,    0x00))

#define cvnos_rr(XD, XS)     /* round towards near */                       \
        rnnos_rr(W(XD), W(XS))                                              \
        cvzos_rr(W(XD), W(XD))

#define cvnos_ld(XD, MS, DS) /* round towards near */                       \
        rnnos_ld(W(XD), W(MS), W(DS))                                       \
        cvzos_rr(W(XD), W(XD))

/* cvt (D = fp-to-signed-int S)
 * rounding mode comes from fp control register (set in FCTRL blocks)
 * NOTE: ROUNDZ is not supported on pre-VSX POWER systems, use cvz
 * NOTE: due to compatibility with legacy targets, fp32 SIMD fp-to-int
 * round instructions are only accurate within 32-bit signed int range */

#define rndos_rr(XD, XS)                                                    \
        EMITW(0x6587A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6587A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define rndos_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6587A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6587A000 | MXM(RYG(XD), TmmM,    0x00))

#define cvtos_rr(XD, XS)                                                    \
        rndos_rr(W(XD), W(XS))                                              \
        cvzos_rr(W(XD), W(XD))

#define cvtos_ld(XD, MS, DS)                                                \
        rndos_ld(W(XD), W(MS), W(DS))                                       \
        cvzos_rr(W(XD), W(XD))

/* cvr (D = fp-to-signed-int S)
 * rounding mode is encoded directly (cannot be used in FCTRL blocks)
 * NOTE: on targets with full-IEEE SIMD fp-arithmetic the ROUND*_F mode
 * isn't always taken into account when used within full-IEEE ASM block
 * NOTE: due to compatibility with legacy targets, fp32 SIMD fp-to-int
 * round instructions are only accurate within 32-bit signed int range */

#define rnros_rr(XD, XS, mode)                                              \
        EMITW(0x6580A000 | MXM(REG(XD), REG(XS), 0x00) |                    \
                                        RT_SIMD_MODE_##mode << 16)          \
        EMITW(0x6580A000 | MXM(RYG(XD), RYG(XS), 0x00) |                    \
                                        RT_SIMD_MODE_##mode << 16)

#define cvros_rr(XD, XS, mode)                                              \
        rnros_rr(W(XD), W(XS), mode)                                        \
        cvzos_rr(W(XD), W(XD))

/* cvn (D = signed-int-to-fp S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks) */

#define cvnon_rr(XD, XS)     /* round towards near */                       \
        cvton_rr(W(XD), W(XS))

#define cvnon_ld(XD, MS, DS) /* round towards near */                       \
        cvton_ld(W(XD), W(MS), W(DS))

/* cvt (D = signed-int-to-fp S)
 * rounding mode comes from fp control register (set in FCTRL blocks)
 * NOTE: only default ROUNDN is supported on pre-VSX POWER systems */

#define cvton_rr(XD, XS)                                                    \
        EMITW(0x6594A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6594A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define cvton_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6594A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6594A000 | MXM(RYG(XD), TmmM,    0x00))

/* cvn (D = unsigned-int-to-fp S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks) */

#define cvnox_rr(XD, XS)     /* round towards near */                       \
        cvtox_rr(W(XD), W(XS))

#define cvnox_ld(XD, MS, DS) /* round towards near */                       \
        cvtox_ld(W(XD), W(MS), W(DS))

/* cvt (D = unsigned-int-to-fp S)
 * rounding mode comes from fp control register (set in FCTRL blocks)
 * NOTE: only default ROUNDN is supported on pre-VSX POWER systems */

#define cvtox_rr(XD, XS)                                                    \
        EMITW(0x6595A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6595A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define cvtox_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6595A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6595A000 | MXM(RYG(XD), TmmM,    0x00))

/* cuz (D = fp-to-unsigned-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks)
 * NOTE: due to compatibility with legacy targets, fp32 SIMD fp-to-int
 * round instructions are only accurate within 32-bit unsigned int range */

#define ruzos_rr(XD, XS)     /* round towards zero */                       \
        EMITW(0x6583A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6583A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define ruzos_ld(XD, MS, DS) /* round towards zero */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6583A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6583A000 | MXM(RYG(XD), TmmM,    0x00))

#define cuzos_rr(XD, XS)     /* round towards zero */                       \
        EMITW(0x659DA000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x659DA000 | MXM(RYG(XD), RYG(XS), 0x00))

#define cuzos_ld(XD, MS, DS) /* round towards zero */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x659DA000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x659DA000 | MXM(RYG(XD), TmmM,    0x00))

/* cup (D = fp-to-unsigned-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: due to compatibility with legacy targets, fp32 SIMD fp-to-int
 * round instructions are only accurate within 32-bit unsigned int range */

#define rupos_rr(XD, XS)     /* round towards +inf */                       \
        EMITW(0x6581A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6581A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define rupos_ld(XD, MS, DS) /* round towards +inf */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6581A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6581A000 | MXM(RYG(XD), TmmM,    0x00))

#define cupos_rr(XD, XS)     /* round towards +inf */                       \
        rupos_rr(W(XD), W(XS))                                              \
        cuzos_rr(W(XD), W(XD))

#define cupos_ld(XD, MS, DS) /* round towards +inf */                       \
        rupos_ld(W(XD), W(MS), W(DS))                                       \
        cuzos_rr(W(XD), W(XD))

/* cum (D = fp-to-unsigned-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: due to compatibility with legacy targets, fp32 SIMD fp-to-int
 * round instructions are only accurate within 32-bit unsigned int range */

#define rumos_rr(XD, XS)     /* round towards -inf */                       \
        EMITW(0x6582A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6582A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define rumos_ld(XD, MS, DS) /* round towards -inf */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6582A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6582A000 | MXM(RYG(XD), TmmM,    0x00))

#define cumos_rr(XD, XS)     /* round towards -inf */                       \
        rumos_rr(W(XD), W(XS))                                              \
        cuzos_rr(W(XD), W(XD))

#define cumos_ld(XD, MS, DS) /* round towards -inf */                       \
        rumos_ld(W(XD), W(MS), W(DS))                                       \
        cuzos_rr(W(XD), W(XD))

/* cun (D = fp-to-unsigned-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: due to compatibility with legacy targets, fp32 SIMD fp-to-int
 * round instructions are only accurate within 32-bit unsigned int range */

#define runos_rr(XD, XS)     /* round towards near */                       \
        EMITW(0x6580A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6580A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define runos_ld(XD, MS, DS) /* round towards near */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6580A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6580A000 | MXM(RYG(XD), TmmM,    0x00))

#define cunos_rr(XD, XS)     /* round towards near */                       \
        runos_rr(W(XD), W(XS))                                              \
        cuzos_rr(W(XD), W(XD))

#define cunos_ld(XD, MS, DS) /* round towards near */                       \
        runos_ld(W(XD), W(MS), W(DS))                                       \
        cuzos_rr(W(XD), W(XD))

/* cut (D = fp-to-unsigned-int S)
 * rounding mode comes from fp control register (set in FCTRL blocks)
 * NOTE: ROUNDZ is not supported on pre-VSX POWER systems, use cuz
 * NOTE: due to compatibility with legacy targets, fp32 SIMD fp-to-int
 * round instructions are only accurate within 32-bit unsigned int range */

#define rudos_rr(XD, XS)                                                    \
        EMITW(0x6587A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6587A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define rudos_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6587A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6587A000 | MXM(RYG(XD), TmmM,    0x00))

#define cutos_rr(XD, XS)                                                    \
        rudos_rr(W(XD), W(XS))                                              \
        cuzos_rr(W(XD), W(XD))

#define cutos_ld(XD, MS, DS)                                                \
        rudos_ld(W(XD), W(MS), W(DS))                                       \
        cuzos_rr(W(XD), W(XD))

/* cur (D = fp-to-unsigned-int S)
 * rounding mode is encoded directly (cannot be used in FCTRL blocks)
 * NOTE: on targets with full-IEEE SIMD fp-arithmetic the ROUND*_F mode
 * isn't always taken into account when used within full-IEEE ASM block
 * NOTE: due to compatibility with legacy targets, fp32 SIMD fp-to-int
 * round instructions are only accurate within 32-bit unsigned int range */

#define ruros_rr(XD, XS, mode)                                              \
        EMITW(0x6580A000 | MXM(REG(XD), REG(XS), 0x00) |                    \
                                        RT_SIMD_MODE_##mode << 16)          \
        EMITW(0x6580A000 | MXM(RYG(XD), RYG(XS), 0x00) |                    \
                                        RT_SIMD_MODE_##mode << 16)

#define curos_rr(XD, XS, mode)                                              \
        ruros_rr(W(XD), W(XS), mode)                                        \
        cuzos_rr(W(XD), W(XD))

/************   packed single-precision integer arithmetic/shifts   ***********/

/* add (G = G + S), (D = S + T) if (#D != #T) */

#define addox_rr(XG, XS)                                                    \
        addox3rr(W(XG), W(XG), W(XS))

#define addox_ld(XG, MS, DS)                                                \
        addox3ld(W(XG), W(XG), W(MS), W(DS))

#define addox3rr(XD, XS, XT)                                                \
        EMITW(0x04A00000 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x04A00000 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define addox3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04A00000 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04A00000 | MXM(RYG(XD), RYG(XS), TmmM))

/* sub (G = G - S), (D = S - T) if (#D != #T) */

#define subox_rr(XG, XS)                                                    \
        subox3rr(W(XG), W(XG), W(XS))

#define subox_ld(XG, MS, DS)                                                \
        subox3ld(W(XG), W(XG), W(MS), W(DS))

#define subox3rr(XD, XS, XT)                                                \
        EMITW(0x04A00400 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x04A00400 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define subox3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04A00400 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04A00400 | MXM(RYG(XD), RYG(XS), TmmM))

/* mul (G = G * S), (D = S * T) if (#D != #T) */

#define mulox_rr(XG, XS)                                                    \
        EMITW(0x04900000 | MXM(REG(XG), REG(XS), 0x00))                     \
        EMITW(0x04900000 | MXM(RYG(XG), RYG(XS), 0x00))

#define mulox_ld(XG, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04900000 | MXM(REG(XG), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04900000 | MXM(RYG(XG), TmmM,    0x00))

#define mulox3rr(XD, XS, XT)                                                \
        movox_rr(W(XD), W(XS))                                              \
        mulox_rr(W(XD), W(XT))

#define mulox3ld(XD, XS, MT, DT)                                            \
        movox_rr(W(XD), W(XS))                                              \
        mulox_ld(W(XD), W(MT), W(DT))

        /* div, rem are defined in rtbase.h
         * under "COMMON SIMD INSTRUCTIONS" section */

/* div (G = G / S), (D = S / T) if (#D != #T), unsigned */

#undef  divox_rr
#undef  divox_ld
#undef  divox3rr
#undef  divox3ld

#define divox_rr(XG, XS)                                                    \
        EMITW(0x04950000 | MXM(REG(XG), REG(XS), 0x00))                     \
        EMITW(0x04950000 | MXM(RYG(XG), RYG(XS), 0x00))

#define divox_ld(XG, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04950000 | MXM(REG(XG), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04950000 | MXM(RYG(XG), TmmM,    0x00))

#define divox3rr(XD, XS, XT)                                                \
        movox_rr(W(XD), W(XS))                                              \
        divox_rr(W(XD), W(XT))

#define divox3ld(XD, XS, MT, DT)                                            \
        movox_rr(W(XD), W(XS))                                              \
        divox_ld(W(XD), W(MT), W(DT))

/* div (G = G / S), (D = S / T) if (#D != #T), signed */

#undef  divon_rr
#undef  divon_ld
#undef  divon3rr
#undef  divon3ld

#define divon_rr(XG, XS)                                                    \
        EMITW(0x04940000 | MXM(REG(XG), REG(XS), 0x00))                     \
        EMITW(0x04940000 | MXM(RYG(XG), RYG(XS), 0x00))

#define divon_ld(XG, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04940000 | MXM(REG(XG), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04940000 | MXM(RYG(XG), TmmM,    0x00))

#define divon3rr(XD, XS, XT)                                                \
        movox_rr(W(XD), W(XS))                                              \
        divon_rr(W(XD), W(XT))

#define divon3ld(XD, XS, MT, DT)                                            \
        movox_rr(W(XD), W(XS))                                              \
        divon_ld(W(XD), W(MT), W(DT))

/* rem (G = G % S), (D = S % T) if (#D != #T), unsigned */

#undef  remox_rr
#undef  remox_ld
#undef  remox3rr
#undef  remox3ld

#define remox_rr(XG, XS)                                                    \
        EMITW(0x04603000 | MXM(TmmM,    REG(XG), REG(XG)))                  \
        EMITW(0x04950000 | MXM(REG(XG), REG(XS), 0x00))                     \
        EMITW(0x0480E000 | MXM(REG(XG), TmmM,    REG(XS)))                  \
        EMITW(0x04603000 | MXM(TmmM,    RYG(XG), RYG(XG)))                  \
        EMITW(0x04950000 | MXM(RYG(XG), RYG(XS), 0x00))                     \
        EMITW(0x0480E000 | MXM(RYG(XG), TmmM,    RYG(XS)))

#define remox_ld(XG, MS, DS)                                                \
        movox_st(W(XG), Mebp, inf_SCR01(0))                                 \
        divox_ld(W(XG), W(MS), W(DS))                                       \
        mulox_ld(W(XG), W(MS), W(DS))                                       \
        sbrox_ld(W(XG), Mebp, inf_SCR01(0))

#define remox3rr(XD, XS, XT)                                                \
        movox_rr(W(XD), W(XS))                                              \
        remox_rr(W(XD), W(XT))

#define remox3ld(XD, XS, MT, DT)                                            \
        movox_rr(W(XD), W(XS))                                              \
        remox_ld(W(XD), W(MT), W(DT))

/* rem (G = G % S), (D = S % T) if (#D != #T), signed */

#undef  remon_rr
#undef  remon_ld
#undef  remon3rr
#undef  remon3ld

#define remon_rr(XG, XS)                                                    \
        EMITW(0x04603000 | MXM(TmmM,    REG(XG), REG(XG)))                  \
        EMITW(0x04940000 | MXM(REG(XG), REG(XS), 0x00))                     \
        EMITW(0x0480E000 | MXM(REG(XG), TmmM,    REG(XS)))                  \
        EMITW(0x04603000 | MXM(TmmM,    RYG(XG), RYG(XG)))                  \
        EMITW(0x04940000 | MXM(RYG(XG), RYG(XS), 0x00))                     \
        EMITW(0x0480E000 | MXM(RYG(XG), TmmM,    RYG(XS)))

#define remon_ld(XG, MS, DS)                                                \
        movox_st(W(XG), Mebp, inf_SCR01(0))                                 \
        divon_ld(W(XG), W(MS), W(DS))                                       \
        mulox_ld(W(XG), W(MS), W(DS))                                       \
        sbrox_ld(W(XG), Mebp, inf_SCR01(0))

#define remon3rr(XD, XS, XT)                                                \
        movox_rr(W(XD), W(XS))                                              \
        remon_rr(W(XD), W(XT))

#define remon3ld(XD, XS, MT, DT)                                            \
        movox_rr(W(XD), W(XS))                                              \
        remon_ld(W(XD), W(MT), W(DT))

/* shl (G = G << S), (D = S << T) if (#D != #T) - plain, unsigned
 * for maximum compatibility: shift count must be modulo elem-size */

#define shlox_ri(XG, IS)     /* emits shift-right with out-of-range args */ \
        shlox3ri(W(XG), W(XG), W(IS))

#define shlox_ld(XG, MS, DS) /* loads SIMD, uses first elem, rest zeroed */ \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), C1(DS), EMPTY2)   \
        EMITW(0xB8400000 | MDM(TMxx,    MOD(MS), VAL(DS), B1(DS), P1(DS)))  \
        EMITW(0x05A03800 | MXM(TmmM,    TMxx,    0x00))                     \
        EMITW(0x04938000 | MXM(REG(XG), TmmM,    0x00))                     \
        EMITW(0x04938000 | MXM(RYG(XG), TmmM,    0x00))

#define shlox3ri(XD, XS, IT)                                                \
        EMITW(0x04609400 | MXM(REG(XD), REG(XS), 0x00) |                    \
        (M(VAL(IT) < 32) & 0x00000800) | (M(VAL(IT) > 31) & 0x00000000) |   \
        (M(VAL(IT) < 32) & ((0x1F & VAL(IT)) << 16)))                       \
        EMITW(0x04609400 | MXM(RYG(XD), RYG(XS), 0x00) |                    \
        (M(VAL(IT) < 32) & 0x00000800) | (M(VAL(IT) > 31) & 0x00000000) |   \
        (M(VAL(IT) < 32) & ((0x1F & VAL(IT)) << 16)))

#define shlox3ld(XD, XS, MT, DT)                                            \
        movox_rr(W(XD), W(XS))                                              \
        shlox_ld(W(XD), W(MT), W(DT))

/* shr (G = G >> S), (D = S >> T) if (#D != #T) - plain, unsigned
 * for maximum compatibility: shift count must be modulo elem-size */

#define shrox_ri(XG, IS)     /* emits shift-left for immediate-zero args */ \
        shrox3ri(W(XG), W(XG), W(IS))

#define shrox_ld(XG, MS, DS) /* loads SIMD, uses first elem, rest zeroed */ \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), C1(DS), EMPTY2)   \
        EMITW(0xB8400000 | MDM(TMxx,    MOD(MS), VAL(DS), B1(DS), P1(DS)))  \
        EMITW(0x05A03800 | MXM(TmmM,    TMxx,    0x00))                     \
        EMITW(0x04918000 | MXM(REG(XG), TmmM,    0x00))                     \
        EMITW(0x04918000 | MXM(RYG(XG), TmmM,    0x00))

#define shrox3ri(XD, XS, IT)                                                \
        EMITW(0x04609400 | MXM(REG(XD), REG(XS), 0x00) |                    \
        (M(VAL(IT) == 0) & 0x00000800) | (M(VAL(IT) != 0) & 0x00000000) |   \
        (M(VAL(IT) < 32) & ((0x1F &-VAL(IT)) << 16)))                       \
        EMITW(0x04609400 | MXM(RYG(XD), RYG(XS), 0x00) |                    \
        (M(VAL(IT) == 0) & 0x00000800) | (M(VAL(IT) != 0) & 0x00000000) |   \
        (M(VAL(IT) < 32) & ((0x1F &-VAL(IT)) << 16)))

#define shrox3ld(XD, XS, MT, DT)                                            \
        movox_rr(W(XD), W(XS))                                              \
        shrox_ld(W(XD), W(MT), W(DT))

/* shr (G = G >> S), (D = S >> T) if (#D != #T) - plain, signed
 * for maximum compatibility: shift count must be modulo elem-size */

#define shron_ri(XG, IS)     /* emits shift-left for immediate-zero args */ \
        shron3ri(W(XG), W(XG), W(IS))

#define shron_ld(XG, MS, DS) /* loads SIMD, uses first elem, rest zeroed */ \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), C1(DS), EMPTY2)   \
        EMITW(0xB8400000 | MDM(TMxx,    MOD(MS), VAL(DS), B1(DS), P1(DS)))  \
        EMITW(0x05A03800 | MXM(TmmM,    TMxx,    0x00))                     \
        EMITW(0x04908000 | MXM(REG(XG), TmmM,    0x00))                     \
        EMITW(0x04908000 | MXM(RYG(XG), TmmM,    0x00))

#define shron3ri(XD, XS, IT)                                                \
        EMITW(0x04609000 | MXM(REG(XD), REG(XS), 0x00) |                    \
        (M(VAL(IT) == 0) & 0x00000C00) | (M(VAL(IT) != 0) & 0x00000000) |   \
        (M(VAL(IT) < 32) & ((0x1F &-VAL(IT)) << 16)))                       \
        EMITW(0x04609000 | MXM(RYG(XD), RYG(XS), 0x00) |                    \
        (M(VAL(IT) == 0) & 0x00000C00) | (M(VAL(IT) != 0) & 0x00000000) |   \
        (M(VAL(IT) < 32) & ((0x1F &-VAL(IT)) << 16)))

#define shron3ld(XD, XS, MT, DT)                                            \
        movox_rr(W(XD), W(XS))                                              \
        shron_ld(W(XD), W(MT), W(DT))

/* svl (G = G << S), (D = S << T) if (#D != #T) - variable, unsigned
 * for maximum compatibility: shift count must be modulo elem-size */

#define svlox_rr(XG, XS)     /* variable shift with per-elem count */       \
        EMITW(0x04938000 | MXM(REG(XG), REG(XS), 0x00))                     \
        EMITW(0x04938000 | MXM(RYG(XG), RYG(XS), 0x00))

#define svlox_ld(XG, MS, DS) /* variable shift with per-elem count */       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04938000 | MXM(REG(XG), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04938000 | MXM(RYG(XG), TmmM,    0x00))

#define svlox3rr(XD, XS, XT)                                                \
        movox_rr(W(XD), W(XS))                                              \
        svlox_rr(W(XD), W(XT))

#define svlox3ld(XD, XS, MT, DT)                                            \
        movox_rr(W(XD), W(XS))                                              \
        svlox_ld(W(XD), W(MT), W(DT))

/* svr (G = G >> S), (D = S >> T) if (#D != #T) - variable, unsigned
 * for maximum compatibility: shift count must be modulo elem-size */

#define svrox_rr(XG, XS)     /* variable shift with per-elem count */       \
        EMITW(0x04918000 | MXM(REG(XG), REG(XS), 0x00))                     \
        EMITW(0x04918000 | MXM(RYG(XG), RYG(XS), 0x00))

#define svrox_ld(XG, MS, DS) /* variable shift with per-elem count */       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04918000 | MXM(REG(XG), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04918000 | MXM(RYG(XG), TmmM,    0x00))

#define svrox3rr(XD, XS, XT)                                                \
        movox_rr(W(XD), W(XS))                                              \
        svrox_rr(W(XD), W(XT))

#define svrox3ld(XD, XS, MT, DT)                                            \
        movox_rr(W(XD), W(XS))                                              \
        svrox_ld(W(XD), W(MT), W(DT))

/* svr (G = G >> S), (D = S >> T) if (#D != #T) - variable, signed
 * for maximum compatibility: shift count must be modulo elem-size */

#define svron_rr(XG, XS)     /* variable shift with per-elem count */       \
        EMITW(0x04908000 | MXM(REG(XG), REG(XS), 0x00))                     \
        EMITW(0x04908000 | MXM(RYG(XG), RYG(XS), 0x00))

#define svron_ld(XG, MS, DS) /* variable shift with per-elem count */       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04908000 | MXM(REG(XG), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04908000 | MXM(RYG(XG), TmmM,    0x00))

#define svron3rr(XD, XS, XT)                                                \
        movox_rr(W(XD), W(XS))                                              \
        svron_rr(W(XD), W(XT))

#define svron3ld(XD, XS, MT, DT)                                            \
        movox_rr(W(XD), W(XS))                                              \
        svron_ld(W(XD), W(MT), W(DT))

/****************   packed single-precision integer compare   *****************/

/* min (G = G < S ? G : S), (D = S < T ? S : T) if (#D != #T), unsigned */

#define minox_rr(XG, XS)                                                    \
        EMITW(0x048B0000 | MXM(REG(XG), REG(XS), 0x00))                     \
        EMITW(0x048B0000 | MXM(RYG(XG), RYG(XS), 0x00))

#define minox_ld(XG, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x048B0000 | MXM(REG(XG), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x048B0000 | MXM(RYG(XG), TmmM,    0x00))

#define minox3rr(XD, XS, XT)                                                \
        movox_rr(W(XD), W(XS))                                              \
        minox_rr(W(XD), W(XT))

#define minox3ld(XD, XS, MT, DT)                                            \
        movox_rr(W(XD), W(XS))                                              \
        minox_ld(W(XD), W(MT), W(DT))

/* min (G = G < S ? G : S), (D = S < T ? S : T) if (#D != #T), signed */

#define minon_rr(XG, XS)                                                    \
        EMITW(0x048A0000 | MXM(REG(XG), REG(XS), 0x00))                     \
        EMITW(0x048A0000 | MXM(RYG(XG), RYG(XS), 0x00))

#define minon_ld(XG, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x048A0000 | MXM(REG(XG), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x048A0000 | MXM(RYG(XG), TmmM,    0x00))

#define minon3rr(XD, XS, XT)                                                \
        movox_rr(W(XD), W(XS))                                              \
        minon_rr(W(XD), W(XT))

#define minon3ld(XD, XS, MT, DT)                                            \
        movox_rr(W(XD), W(XS))                                              \
        minon_ld(W(XD), W(MT), W(DT))

/* max (G = G > S ? G : S), (D = S > T ? S : T) if (#D != #T), unsigned */

#define maxox_rr(XG, XS)                                                    \
        EMITW(0x04890000 | MXM(REG(XG), REG(XS), 0x00))                     \
        EMITW(0x04890000 | MXM(RYG(XG), RYG(XS), 0x00))

#define maxox_ld(XG, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04890000 | MXM(REG(XG), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04890000 | MXM(RYG(XG), TmmM,    0x00))

#define maxox3rr(XD, XS, XT)                                                \
        movox_rr(W(XD), W(XS))                                              \
        maxox_rr(W(XD), W(XT))

#define maxox3ld(XD, XS, MT, DT)                                            \
        movox_rr(W(XD), W(XS))                                              \
        maxox_ld(W(XD), W(MT), W(DT))

/* max (G = G > S ? G : S), (D = S > T ? S : T) if (#D != #T), signed */

#define maxon_rr(XG, XS)                                                    \
        EMITW(0x04880000 | MXM(REG(XG), REG(XS), 0x00))                     \
        EMITW(0x04880000 | MXM(RYG(XG), RYG(XS), 0x00))

#define maxon_ld(XG, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04880000 | MXM(REG(XG), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04880000 | MXM(RYG(XG), TmmM,    0x00))

#define maxon3rr(XD, XS, XT)                                                \
        movox_rr(W(XD), W(XS))                                              \
        maxon_rr(W(XD), W(XT))

#define maxon3ld(XD, XS, MT, DT)                                            \
        movox_rr(W(XD), W(XS))                                              \
        maxon_ld(W(XD), W(MT), W(DT))

/* ceq (G = G == S ? -1 : 0), (D = S == T ? -1 : 0) if (#D != #T) */

#define ceqox_rr(XG, XS)                                                    \
        ceqox3rr(W(XG), W(XG), W(XS))

#define ceqox_ld(XG, MS, DS)                                                \
        ceqox3ld(W(XG), W(XG), W(MS), W(DS))

#define ceqox3rr(XD, XS, XT)                                                \
        EMITW(0x2480A000 | MXM(0x01,    REG(XS), REG(XT)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x2480A000 | MXM(0x01,    RYG(XS), RYG(XT)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

#define ceqox3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x2480A000 | MXM(0x01,    REG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x2480A000 | MXM(0x01,    RYG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

/* cne (G = G != S ? -1 : 0), (D = S != T ? -1 : 0) if (#D != #T) */

#define cneox_rr(XG, XS)                                                    \
        cneox3rr(W(XG), W(XG), W(XS))

#define cneox_ld(XG, MS, DS)                                                \
        cneox3ld(W(XG), W(XG), W(MS), W(DS))

#define cneox3rr(XD, XS, XT)                                                \
        EMITW(0x2480A010 | MXM(0x01,    REG(XS), REG(XT)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x2480A010 | MXM(0x01,    RYG(XS), RYG(XT)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

#define cneox3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x2480A010 | MXM(0x01,    REG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x2480A010 | MXM(0x01,    RYG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

/* clt (G = G < S ? -1 : 0), (D = S < T ? -1 : 0) if (#D != #T), unsigned */

#define cltox_rr(XG, XS)                                                    \
        cltox3rr(W(XG), W(XG), W(XS))

#define cltox_ld(XG, MS, DS)                                                \
        cltox3ld(W(XG), W(XG), W(MS), W(DS))

#define cltox3rr(XD, XS, XT)                                                \
        EMITW(0x24800010 | MXM(0x01,    REG(XT), REG(XS)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x24800010 | MXM(0x01,    RYG(XT), RYG(XS)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

#define cltox3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800010 | MXM(0x01,    TmmM,    REG(XS)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800010 | MXM(0x01,    TmmM,    RYG(XS)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

/* clt (G = G < S ? -1 : 0), (D = S < T ? -1 : 0) if (#D != #T), signed */

#define clton_rr(XG, XS)                                                    \
        clton3rr(W(XG), W(XG), W(XS))

#define clton_ld(XG, MS, DS)                                                \
        clton3ld(W(XG), W(XG), W(MS), W(DS))

#define clton3rr(XD, XS, XT)                                                \
        EMITW(0x24808010 | MXM(0x01,    REG(XT), REG(XS)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x24808010 | MXM(0x01,    RYG(XT), RYG(XS)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

#define clton3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808010 | MXM(0x01,    TmmM,    REG(XS)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808010 | MXM(0x01,    TmmM,    RYG(XS)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

/* cle (G = G <= S ? -1 : 0), (D = S <= T ? -1 : 0) if (#D != #T), unsigned */

#define cleox_rr(XG, XS)                                                    \
        cleox3rr(W(XG), W(XG), W(XS))

#define cleox_ld(XG, MS, DS)                                                \
        cleox3ld(W(XG), W(XG), W(MS), W(DS))

#define cleox3rr(XD, XS, XT)                                                \
        EMITW(0x24800000 | MXM(0x01,    REG(XT), REG(XS)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x24800000 | MXM(0x01,    RYG(XT), RYG(XS)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

#define cleox3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800000 | MXM(0x01,    TmmM,    REG(XS)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800000 | MXM(0x01,    TmmM,    RYG(XS)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

/* cle (G = G <= S ? -1 : 0), (D = S <= T ? -1 : 0) if (#D != #T), signed */

#define cleon_rr(XG, XS)                                                    \
        cleon3rr(W(XG), W(XG), W(XS))

#define cleon_ld(XG, MS, DS)                                                \
        cleon3ld(W(XG), W(XG), W(MS), W(DS))

#define cleon3rr(XD, XS, XT)                                                \
        EMITW(0x24808000 | MXM(0x01,    REG(XT), REG(XS)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x24808000 | MXM(0x01,    RYG(XT), RYG(XS)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

#define cleon3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808000 | MXM(0x01,    TmmM,    REG(XS)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808000 | MXM(0x01,    TmmM,    RYG(XS)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

/* cgt (G = G > S ? -1 : 0), (D = S > T ? -1 : 0) if (#D != #T), unsigned */

#define cgtox_rr(XG, XS)                                                    \
        cgtox3rr(W(XG), W(XG), W(XS))

#define cgtox_ld(XG, MS, DS)                                                \
        cgtox3ld(W(XG), W(XG), W(MS), W(DS))

#define cgtox3rr(XD, XS, XT)                                                \
        EMITW(0x24800010 | MXM(0x01,    REG(XS), REG(XT)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x24800010 | MXM(0x01,    RYG(XS), RYG(XT)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

#define cgtox3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800010 | MXM(0x01,    REG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800010 | MXM(0x01,    RYG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

/* cgt (G = G > S ? -1 : 0), (D = S > T ? -1 : 0) if (#D != #T), signed */

#define cgton_rr(XG, XS)                                                    \
        cgton3rr(W(XG), W(XG), W(XS))

#define cgton_ld(XG, MS, DS)                                                \
        cgton3ld(W(XG), W(XG), W(MS), W(DS))

#define cgton3rr(XD, XS, XT)                                                \
        EMITW(0x24808010 | MXM(0x01,    REG(XS), REG(XT)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x24808010 | MXM(0x01,    RYG(XS), RYG(XT)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

#define cgton3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808010 | MXM(0x01,    REG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808010 | MXM(0x01,    RYG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

/* cge (G = G >= S ? -1 : 0), (D = S >= T ? -1 : 0) if (#D != #T), unsigned */

#define cgeox_rr(XG, XS)                                                    \
        cgeox3rr(W(XG), W(XG), W(XS))

#define cgeox_ld(XG, MS, DS)                                                \
        cgeox3ld(W(XG), W(XG), W(MS), W(DS))

#define cgeox3rr(XD, XS, XT)                                                \
        EMITW(0x24800000 | MXM(0x01,    REG(XS), REG(XT)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x24800000 | MXM(0x01,    RYG(XS), RYG(XT)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

#define cgeox3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800000 | MXM(0x01,    REG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24800000 | MXM(0x01,    RYG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

/* cge (G = G >= S ? -1 : 0), (D = S >= T ? -1 : 0) if (#D != #T), signed */

#define cgeon_rr(XG, XS)                                                    \
        cgeon3rr(W(XG), W(XG), W(XS))

#define cgeon_ld(XG, MS, DS)                                                \
        cgeon3ld(W(XG), W(XG), W(MS), W(DS))

#define cgeon3rr(XD, XS, XT)                                                \
        EMITW(0x24808000 | MXM(0x01,    REG(XS), REG(XT)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x24808000 | MXM(0x01,    RYG(XS), RYG(XT)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

#define cgeon3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808000 | MXM(0x01,    REG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x05A0C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24808000 | MXM(0x01,    RYG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x05A0C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

/******************************************************************************/
/********************************   INTERNAL   ********************************/
/******************************************************************************/

/* sregs */

#undef  sregs_sa
#define sregs_sa() /* save all SIMD regs, destroys Reax */                  \
        movxx_ld(Reax, Mebp, inf_REGS)                                      \
        movox_st(Xmm0, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_st(Xmm1, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_st(Xmm2, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_st(Xmm3, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_st(Xmm4, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_st(Xmm5, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_st(Xmm6, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_st(Xmm7, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_st(Xmm8, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_st(Xmm9, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_st(XmmA, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_st(XmmB, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_st(XmmC, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_st(XmmD, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_st(XmmE, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        EMITW(0xE5804000 | MXM(TmmQ,    TEax,    0x00))                     \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        EMITW(0xE5804000 | MXM(TmmM,    TEax,    0x00))                     \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        EMITW(0xE5800000 | MXM(0x00,    TEax,    0x00))                     \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        EMITW(0xE5800000 | MXM(0x01,    TEax,    0x00))

#undef  sregs_la
#define sregs_la() /* load all SIMD regs, destroys Reax */                  \
        movxx_ld(Reax, Mebp, inf_REGS)                                      \
        movox_ld(Xmm0, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_ld(Xmm1, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_ld(Xmm2, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_ld(Xmm3, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_ld(Xmm4, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_ld(Xmm5, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_ld(Xmm6, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_ld(Xmm7, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_ld(Xmm8, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_ld(Xmm9, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_ld(XmmA, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_ld(XmmB, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_ld(XmmC, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_ld(XmmD, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        movox_ld(XmmE, Oeax, PLAIN)                                         \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        EMITW(0x85804000 | MXM(TmmQ,    TEax,    0x00))                     \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        EMITW(0x85804000 | MXM(TmmM,    TEax,    0x00))                     \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        EMITW(0x85800000 | MXM(0x00,    TEax,    0x00))                     \
        addxx_ri(Reax, IM(RT_SIMD_WIDTH32*4))                               \
        EMITW(0x85800000 | MXM(0x01,    TEax,    0x00))

#endif /* RT_SVEX2 */

#endif /* RT_SIMD_CODE */

#endif /* RT_RTARCH_A32_SVEX2V1_H */

/******************************************************************************/
/******************************************************************************/
/******************************************************************************/
