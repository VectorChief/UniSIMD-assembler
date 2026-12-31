/******************************************************************************/
/* Copyright (c) 2013-2026 VectorChief (at github, bitbucket, sourceforge)    */
/* Distributed under the MIT software license, see the accompanying           */
/* file COPYING or http://www.opensource.org/licenses/mit-license.php         */
/******************************************************************************/

#ifndef RT_RTARCH_X64_512X2V2_H
#define RT_RTARCH_X64_512X2V2_H

#include "rtarch_x32_512x2v2.h"
#include "rtarch_xHB_512x2v2.h"
#include "rtarch_xHF_512x2v2.h"

/******************************************************************************/
/*********************************   LEGEND   *********************************/
/******************************************************************************/

/*
 * rtarch_x64_512x2v2.h: Implementation of x86_64 fp64 AVX512F/DQ paired ops.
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

#if (RT_AWEX2 >= 1 && RT_AWEX2 <= 2)

#if (RT_AWEX2 == 1)

#define ck1qx_rm(XS, MT, DT) /* not portable, do not use outside */         \
        EVW(0,             3, REN(XS), K, 1, 2) EMITB(0x29)                 \
        MRM(0x01,       0x03, 0x07)

#define mz1qx_ld(XD, MS, DS) /* not portable, do not use outside */         \
        EZW(RXB(XD),       3,    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(REG(XD),    0x03, 0x07)

#define mxmqx_ld(PD, XS, MT, DT) /* not portable, do not use outside */     \
        EVW(0,             3, REN(XS), K, 1, 2) EMITB(0x29)                 \
        MRM(REG(PD),    0x03, 0x07)                                         \
        EVW(0,             3, REM(XS), K, 1, 2) EMITB(0x29)                 \
        MRM(REP(PD),    0x03, 0x07)

#define mmxqx_ld(XD, PS, MT, DT) /* not portable, do not use outside */     \
        EPW(REG(PS),    0x01, RXB(XD),       3, 0x00, K,1,1) EMITB(0x28)    \
        MRM(REG(XD),    0x03, 0x07)                                         \
        EPW(REP(PS),    0x01, RMB(XD),       3, 0x00, K,1,1) EMITB(0x28)    \
        MRM(REG(XD),    0x03, 0x07)

#else  /* (RT_AWEX2 == 2) */

#define ck1qx_rm(XS, MT, DT) /* not portable, do not use outside */         \
        EVW(0,       RXB(XS),    0x00, K, 2, 2) EMITB(0x39)                 \
        MRM(0x01,    MOD(XS), REG(XS))

#define mz1qx_ld(XD, MS, DS) /* not portable, do not use outside */         \
        EVW(RXB(XD),       0,    0x00, K, 2, 2) EMITB(0x38)                 \
        MRM(REG(XD),    0x03,    0x01)

#define mxmqx_ld(PD, XS, MT, DT) /* not portable, do not use outside */     \
        EVW(0,       RXB(XS),    0x00, K, 2, 2) EMITB(0x39)                 \
        MRM(REG(PD), MOD(XS), REG(XS))                                      \
        EVW(0,       RMB(XS),    0x00, K, 2, 2) EMITB(0x39)                 \
        MRM(REP(PD), MOD(XS), REG(XS))

#define mmxqx_ld(XD, PS, MT, DT) /* not portable, do not use outside */     \
        EVW(RXB(XD),       0,    0x00, K, 2, 2) EMITB(0x38)                 \
        MRM(REG(XD),    0x03, REG(PS))                                      \
        EVW(RMB(XD),       0,    0x00, K, 2, 2) EMITB(0x38)                 \
        MRM(REG(XD),    0x03, REP(PS))

#endif /* (RT_AWEX2 == 2) */

/******************************************************************************/
/********************************   EXTERNAL   ********************************/
/******************************************************************************/

/* fidelity engine - predicated scalable full-sized (64-bit) subsets below */

/* preliminary implementation of predicated targets: ARM-SVE and AVX-512 only
 * for regular (unpredicated) cross-compatible SIMD refer to the next section
 * use RT_RX flag defined in rtbase.h for predicated SIMD in app code-base */

/* predicates defined in 32-bit headers, SIMD registers in *32_128 headers */

/* mov (D = S) */

#define movqk_rr(PD, PS)                                                    \
        VEX(0,             0,    0x00, 0, 1, 1) EMITB(0x90)                 \
        MRM(REG(PD),    0x03, REG(PS))                                      \
        VEX(0,             0,    0x00, 0, 1, 1) EMITB(0x90)                 \
        MRM(REP(PD),    0x03, REP(PS))

#define truqk_rx(PD) /* set to ones */                                      \
        xorqk_rr(W(PD), W(PD))                                              \
        notqk_rr(W(PD), W(PD))

#define flsqk_rx(PD) /* set to zero */                                      \
        xorqk_rr(W(PD), W(PD))

/* and (G = G & S), (D = S & T) */

#define andqk_rr(PG, PS)                                                    \
        andqk3rr(W(PG), W(PG), W(PS))

#define andqk3rr(PD, PS, PT)                                                \
        VEX(0,             0, REG(PS), 1, 1, 1) EMITB(0x41)                 \
        MRM(REG(PD),    0x03, REG(PT))                                      \
        VEX(0,             0, REP(PS), 1, 1, 1) EMITB(0x41)                 \
        MRM(REP(PD),    0x03, REP(PT))

/* orr (G = G | S), (D = S | T) */

#define orrqk_rr(PG, PS)                                                    \
        orrqk3rr(W(PG), W(PG), W(PS))

#define orrqk3rr(PD, PS, PT)                                                \
        VEX(0,             0, REG(PS), 1, 1, 1) EMITB(0x45)                 \
        MRM(REG(PD),    0x03, REG(PT))                                      \
        VEX(0,             0, REP(PS), 1, 1, 1) EMITB(0x45)                 \
        MRM(REP(PD),    0x03, REP(PT))

/* xor (G = G ^ S), (D = S ^ T) */

#define xorqk_rr(PG, PS)                                                    \
        xorqk3rr(W(PG), W(PG), W(PS))

#define xorqk3rr(PD, PS, PT)                                                \
        VEX(0,             0, REG(PS), 1, 1, 1) EMITB(0x47)                 \
        MRM(REG(PD),    0x03, REG(PT))                                      \
        VEX(0,             0, REP(PS), 1, 1, 1) EMITB(0x47)                 \
        MRM(REP(PD),    0x03, REP(PT))

/* not (G = ~G), (D = ~S) */

#define notqk_rx(PG)                                                        \
        notqk_rr(W(PG), W(PG))

#define notqk_rr(PD, PS)                                                    \
        VEX(0,             0,    0x00, 0, 1, 1) EMITB(0x44)                 \
        MRM(REG(PD),    0x03, REG(PS))                                      \
        VEX(0,             0,    0x00, 0, 1, 1) EMITB(0x44)                 \
        MRM(REP(PD),    0x03, REP(PS))

#if (RT_AWEX2 == 1)

/* and (G = G & S), (D = S & T) if (#D != #T) */

#define andqsMrr(XG, PS, XS)     /* merging-masking only */                 \
        andqxMrr(W(XG), W(PS), W(XS))

#define andqsMld(XG, PS, MS, DS) /* merging-masking only */                 \
        andqxMld(W(XG), W(PS), W(MS), W(DS))

#define andqsPrr(XG, PS, XS)                                                \
        andqxPrr(W(XG), W(PS), W(XS))

#define andqsPld(XG, PS, MS, DS)                                            \
        andqxPld(W(XG), W(PS), W(MS), W(DS))

#define andqs4rr(XD, PS, XS, XT)                                            \
        andqx4rr(W(XD), W(PS), W(XS), W(XT))

#define andqs4ld(XD, PS, XS, MT, DT)                                        \
        andqx4ld(W(XD), W(PS), W(XS), W(MT), W(DT))

/* orr (G = G | S), (D = S | T) if (#D != #T) */

#define orrqsMrr(XG, PS, XS)     /* merging-masking only */                 \
        orrqxMrr(W(XG), W(PS), W(XS))

#define orrqsMld(XG, PS, MS, DS) /* merging-masking only */                 \
        orrqxMld(W(XG), W(PS), W(MS), W(DS))

#define orrqsPrr(XG, PS, XS)                                                \
        orrqxPrr(W(XG), W(PS), W(XS))

#define orrqsPld(XG, PS, MS, DS)                                            \
        orrqxPld(W(XG), W(PS), W(MS), W(DS))

#define orrqs4rr(XD, PS, XS, XT)                                            \
        orrqx4rr(W(XD), W(PS), W(XS), W(XT))

#define orrqs4ld(XD, PS, XS, MT, DT)                                        \
        orrqx4ld(W(XD), W(PS), W(XS), W(MT), W(DT))

/* xor (G = G ^ S), (D = S ^ T) if (#D != #T) */

#define xorqsMrr(XG, PS, XS)     /* merging-masking only */                 \
        xorqxMrr(W(XG), W(PS), W(XS))

#define xorqsMld(XG, PS, MS, DS) /* merging-masking only */                 \
        xorqxMld(W(XG), W(PS), W(MS), W(DS))

#define xorqsPrr(XG, PS, XS)                                                \
        xorqxPrr(W(XG), W(PS), W(XS))

#define xorqsPld(XG, PS, MS, DS)                                            \
        xorqxPld(W(XG), W(PS), W(MS), W(DS))

#define xorqs4rr(XD, PS, XS, XT)                                            \
        xorqx4rr(W(XD), W(PS), W(XS), W(XT))

#define xorqs4ld(XD, PS, XS, MT, DT)                                        \
        xorqx4ld(W(XD), W(PS), W(XS), W(MT), W(DT))

/* not (G = ~G), (D = ~S) */

#define notqsMrx(XG, PS)         /* merging-masking only */                 \
        notqxMrx(W(XG), W(PS))

#define notqsMrr(XD, PS, XS)     /* merging-masking only */                 \
        notqxMrr(W(XD), W(PS), W(XS))

#define notqsPrx(XG, PS)                                                    \
        notqxPrx(W(XG), W(PS))

#define notqsPrr(XD, PS, XS)                                                \
        notqxPrr(W(XD), W(PS), W(XS))

#else /* RT_AWEX2 == 2 */

/* and (G = G & S), (D = S & T) if (#D != #T) */

#define andqsMrr(XG, PS, XS)     /* merging-masking only */                 \
        EPW(REG(PS), 0,       RXB(XG), RXB(XS), REN(XG), K,1,1) EMITB(0x54) \
        MRM(REG(XG), MOD(XS), REG(XS))                                      \
        EPW(REP(PS), 0,       RMB(XG), RMB(XS), REM(XG), K,1,1) EMITB(0x54) \
        MRM(REG(XG), MOD(XS), REG(XS))

#define andqsMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EPW(REG(PS), 0,       RXB(XG), RXB(MS), REN(XG), K,1,1) EMITB(0x54) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPW(REP(PS), 0,       RMB(XG), RXB(MS), REM(XG), K,1,1) EMITB(0x54) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define andqsPrr(XG, PS, XS)                                                \
        andqs4rr(W(XG), W(PS), W(XG), W(XS))

#define andqsPld(XG, PS, MS, DS)                                            \
        andqs4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define andqs4rr(XD, PS, XS, XT)                                            \
        EPW(REG(PS), MOD(PS), RXB(XD), RXB(XT), REN(XS), K,1,1) EMITB(0x54) \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EPW(REP(PS), MOD(PS), RMB(XD), RMB(XT), REM(XS), K,1,1) EMITB(0x54) \
        MRM(REG(XD), MOD(XT), REG(XT))

#define andqs4ld(XD, PS, XS, MT, DT)                                        \
    ADR EPW(REG(PS), MOD(PS), RXB(XD), RXB(MT), REN(XS), K,1,1) EMITB(0x54) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EPW(REP(PS), MOD(PS), RMB(XD), RXB(MT), REM(XS), K,1,1) EMITB(0x54) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* orr (G = G | S), (D = S | T) if (#D != #T) */

#define orrqsMrr(XG, PS, XS)     /* merging-masking only */                 \
        EPW(REG(PS), 0,       RXB(XG), RXB(XS), REN(XG), K,1,1) EMITB(0x56) \
        MRM(REG(XG), MOD(XS), REG(XS))                                      \
        EPW(REP(PS), 0,       RMB(XG), RMB(XS), REM(XG), K,1,1) EMITB(0x56) \
        MRM(REG(XG), MOD(XS), REG(XS))

#define orrqsMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EPW(REG(PS), 0,       RXB(XG), RXB(MS), REN(XG), K,1,1) EMITB(0x56) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPW(REP(PS), 0,       RMB(XG), RXB(MS), REM(XG), K,1,1) EMITB(0x56) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define orrqsPrr(XG, PS, XS)                                                \
        orrqs4rr(W(XG), W(PS), W(XG), W(XS))

#define orrqsPld(XG, PS, MS, DS)                                            \
        orrqs4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define orrqs4rr(XD, PS, XS, XT)                                            \
        EPW(REG(PS), MOD(PS), RXB(XD), RXB(XT), REN(XS), K,1,1) EMITB(0x56) \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EPW(REP(PS), MOD(PS), RMB(XD), RMB(XT), REM(XS), K,1,1) EMITB(0x56) \
        MRM(REG(XD), MOD(XT), REG(XT))

#define orrqs4ld(XD, PS, XS, MT, DT)                                        \
    ADR EPW(REG(PS), MOD(PS), RXB(XD), RXB(MT), REN(XS), K,1,1) EMITB(0x56) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EPW(REP(PS), MOD(PS), RMB(XD), RXB(MT), REM(XS), K,1,1) EMITB(0x56) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* xor (G = G ^ S), (D = S ^ T) if (#D != #T) */

#define xorqsMrr(XG, PS, XS)     /* merging-masking only */                 \
        EPW(REG(PS), 0,       RXB(XG), RXB(XS), REN(XG), K,1,1) EMITB(0x57) \
        MRM(REG(XG), MOD(XS), REG(XS))                                      \
        EPW(REP(PS), 0,       RMB(XG), RMB(XS), REM(XG), K,1,1) EMITB(0x57) \
        MRM(REG(XG), MOD(XS), REG(XS))

#define xorqsMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EPW(REG(PS), 0,       RXB(XG), RXB(MS), REN(XG), K,1,1) EMITB(0x57) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPW(REP(PS), 0,       RMB(XG), RXB(MS), REM(XG), K,1,1) EMITB(0x57) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define xorqsPrr(XG, PS, XS)                                                \
        xorqs4rr(W(XG), W(PS), W(XG), W(XS))

#define xorqsPld(XG, PS, MS, DS)                                            \
        xorqs4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define xorqs4rr(XD, PS, XS, XT)                                            \
        EPW(REG(PS), MOD(PS), RXB(XD), RXB(XT), REN(XS), K,1,1) EMITB(0x57) \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EPW(REP(PS), MOD(PS), RMB(XD), RMB(XT), REM(XS), K,1,1) EMITB(0x57) \
        MRM(REG(XD), MOD(XT), REG(XT))

#define xorqs4ld(XD, PS, XS, MT, DT)                                        \
    ADR EPW(REG(PS), MOD(PS), RXB(XD), RXB(MT), REN(XS), K,1,1) EMITB(0x57) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EPW(REP(PS), MOD(PS), RMB(XD), RXB(MT), REM(XS), K,1,1) EMITB(0x57) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* not (G = ~G), (D = ~S) */

#define notqsMrx(XG, PS)         /* merging-masking only */                 \
        notqsMrr(W(XG), W(PS), W(XG))

#define notqsMrr(XD, PS, XS)     /* merging-masking only */                 \
        EPW(REG(PS), 0,       RXB(XD),       3, REN(XS), K,1,1) EMITB(0x55) \
        MRM(REG(XD),    0x03, 0x07)                                         \
        EPW(REP(PS), 0,       RMB(XD),       3, REM(XS), K,1,1) EMITB(0x55) \
        MRM(REG(XD),    0x03, 0x07)

#define notqsPrx(XG, PS)                                                    \
        notqsPrr(W(XG), W(PS), W(XG))

#define notqsPrr(XD, PS, XS)                                                \
        EPW(REG(PS), MOD(PS), RXB(XD),       3, REN(XS), K,1,1) EMITB(0x55) \
        MRM(REG(XD),    0x03, 0x07)                                         \
        EPW(REP(PS), MOD(PS), RMB(XD),       3, REM(XS), K,1,1) EMITB(0x55) \
        MRM(REG(XD),    0x03, 0x07)

#endif /* RT_AWEX2 == 2 */

/* add (G = G + S), (D = S + T) if (#D != #T) */

#define addqsMrr(XG, PS, XS)     /* merging-masking only */                 \
        EPW(REG(PS), 0,       RXB(XG), RXB(XS), REN(XG), K,1,1) EMITB(0x58) \
        MRM(REG(XG), MOD(XS), REG(XS))                                      \
        EPW(REP(PS), 0,       RMB(XG), RMB(XS), REM(XG), K,1,1) EMITB(0x58) \
        MRM(REG(XG), MOD(XS), REG(XS))

#define addqsMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EPW(REG(PS), 0,       RXB(XG), RXB(MS), REN(XG), K,1,1) EMITB(0x58) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPW(REP(PS), 0,       RMB(XG), RXB(MS), REM(XG), K,1,1) EMITB(0x58) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define addqsPrr(XG, PS, XS)                                                \
        addqs4rr(W(XG), W(PS), W(XG), W(XS))

#define addqsPld(XG, PS, MS, DS)                                            \
        addqs4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define addqs4rr(XD, PS, XS, XT)                                            \
        EPW(REG(PS), MOD(PS), RXB(XD), RXB(XT), REN(XS), K,1,1) EMITB(0x58) \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EPW(REP(PS), MOD(PS), RMB(XD), RMB(XT), REM(XS), K,1,1) EMITB(0x58) \
        MRM(REG(XD), MOD(XT), REG(XT))

#define addqs4ld(XD, PS, XS, MT, DT)                                        \
    ADR EPW(REG(PS), MOD(PS), RXB(XD), RXB(MT), REN(XS), K,1,1) EMITB(0x58) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EPW(REP(PS), MOD(PS), RMB(XD), RXB(MT), REM(XS), K,1,1) EMITB(0x58) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* sub (G = G - S), (D = S - T) if (#D != #T) */

#define subqsMrr(XG, PS, XS)     /* merging-masking only */                 \
        EPW(REG(PS), 0,       RXB(XG), RXB(XS), REN(XG), K,1,1) EMITB(0x5C) \
        MRM(REG(XG), MOD(XS), REG(XS))                                      \
        EPW(REP(PS), 0,       RMB(XG), RMB(XS), REM(XG), K,1,1) EMITB(0x5C) \
        MRM(REG(XG), MOD(XS), REG(XS))

#define subqsMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EPW(REG(PS), 0,       RXB(XG), RXB(MS), REN(XG), K,1,1) EMITB(0x5C) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPW(REP(PS), 0,       RMB(XG), RXB(MS), REM(XG), K,1,1) EMITB(0x5C) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define subqsPrr(XG, PS, XS)                                                \
        subqs4rr(W(XG), W(PS), W(XG), W(XS))

#define subqsPld(XG, PS, MS, DS)                                            \
        subqs4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define subqs4rr(XD, PS, XS, XT)                                            \
        EPW(REG(PS), MOD(PS), RXB(XD), RXB(XT), REN(XS), K,1,1) EMITB(0x5C) \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EPW(REP(PS), MOD(PS), RMB(XD), RMB(XT), REM(XS), K,1,1) EMITB(0x5C) \
        MRM(REG(XD), MOD(XT), REG(XT))

#define subqs4ld(XD, PS, XS, MT, DT)                                        \
    ADR EPW(REG(PS), MOD(PS), RXB(XD), RXB(MT), REN(XS), K,1,1) EMITB(0x5C) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EPW(REP(PS), MOD(PS), RMB(XD), RXB(MT), REM(XS), K,1,1) EMITB(0x5C) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* sbr (G = S - G), (D = T - S) if (#D != #T) */

#define sbrqsMrr(XG, PS, XS)     /* merging-masking only */                 \
        EPW(REG(PS), 0,       RXB(XG), RXB(XG), REN(XS), K,1,1) EMITB(0x5C) \
        MRM(REG(XG), MOD(XG), REG(XG))                                      \
        EPW(REP(PS), 0,       RMB(XG), RMB(XG), REM(XS), K,1,1) EMITB(0x5C) \
        MRM(REG(XG), MOD(XG), REG(XG))

#define sbrqsMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EVW(3,       RXB(MS),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
        EPW(REG(PS), 0,       RXB(XG), RXB(XG),    0x1E, K,1,1) EMITB(0x5C) \
        MRM(REG(XG), MOD(XG), REG(XG))                                      \
    ADR EVW(3,       RXB(MS),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)                                 \
        EPW(REP(PS), 0,       RMB(XG), RMB(XG),    0x1E, K,1,1) EMITB(0x5C) \
        MRM(REG(XG), MOD(XG), REG(XG))

#define sbrqsPrr(XG, PS, XS)                                                \
        sbrqs4rr(W(XG), W(PS), W(XG), W(XS))

#define sbrqsPld(XG, PS, MS, DS)                                            \
        sbrqs4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define sbrqs4rr(XD, PS, XS, XT)                                            \
        EPW(REG(PS), MOD(PS), RXB(XD), RXB(XS), REN(XT), K,1,1) EMITB(0x5C) \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EPW(REP(PS), MOD(PS), RMB(XD), RMB(XS), REM(XT), K,1,1) EMITB(0x5C) \
        MRM(REG(XD), MOD(XS), REG(XS))

#define sbrqs4ld(XD, PS, XS, MT, DT)                                        \
    ADR EVW(3,       RXB(MT),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
        EPW(REG(PS), MOD(PS), RXB(XD), RXB(XS),    0x1E, K,1,1) EMITB(0x5C) \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
    ADR EVW(3,       RXB(MT),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)                                 \
        EPW(REP(PS), MOD(PS), RMB(XD), RMB(XS),    0x1E, K,1,1) EMITB(0x5C) \
        MRM(REG(XD), MOD(XS), REG(XS))

#define sbrqs_rr(XG, XS)                                                    \
        sbrqs3rr(W(XG), W(XG), W(XS))

#define sbrqs_ld(XG, MS, DS)                                                \
        sbrqs3ld(W(XG), W(XG), W(MS), W(DS))

#define sbrqs3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XS), REN(XT), K, 1, 1) EMITB(0x5C)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EVW(RMB(XD), RMB(XS), REM(XT), K, 1, 1) EMITB(0x5C)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define sbrqs3ld(XD, XS, MT, DT)                                            \
    ADR EVW(3,       RXB(MT),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
        EVW(RXB(XD), RXB(XS),    0x1E, K, 1, 1) EMITB(0x5C)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
    ADR EVW(3,       RXB(MT),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)                                 \
        EVW(RMB(XD), RMB(XS),    0x1E, K, 1, 1) EMITB(0x5C)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

/* mul (G = G * S), (D = S * T) if (#D != #T) */

#define mulqsMrr(XG, PS, XS)     /* merging-masking only */                 \
        EPW(REG(PS), 0,       RXB(XG), RXB(XS), REN(XG), K,1,1) EMITB(0x59) \
        MRM(REG(XG), MOD(XS), REG(XS))                                      \
        EPW(REP(PS), 0,       RMB(XG), RMB(XS), REM(XG), K,1,1) EMITB(0x59) \
        MRM(REG(XG), MOD(XS), REG(XS))

#define mulqsMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EPW(REG(PS), 0,       RXB(XG), RXB(MS), REN(XG), K,1,1) EMITB(0x59) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPW(REP(PS), 0,       RMB(XG), RXB(MS), REM(XG), K,1,1) EMITB(0x59) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define mulqsPrr(XG, PS, XS)                                                \
        mulqs4rr(W(XG), W(PS), W(XG), W(XS))

#define mulqsPld(XG, PS, MS, DS)                                            \
        mulqs4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define mulqs4rr(XD, PS, XS, XT)                                            \
        EPW(REG(PS), MOD(PS), RXB(XD), RXB(XT), REN(XS), K,1,1) EMITB(0x59) \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EPW(REP(PS), MOD(PS), RMB(XD), RMB(XT), REM(XS), K,1,1) EMITB(0x59) \
        MRM(REG(XD), MOD(XT), REG(XT))

#define mulqs4ld(XD, PS, XS, MT, DT)                                        \
    ADR EPW(REG(PS), MOD(PS), RXB(XD), RXB(MT), REN(XS), K,1,1) EMITB(0x59) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EPW(REP(PS), MOD(PS), RMB(XD), RXB(MT), REM(XS), K,1,1) EMITB(0x59) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* div (G = G / S), (D = S / T) if (#D != #T) */

#define divqsMrr(XG, PS, XS)     /* merging-masking only */                 \
        EPW(REG(PS), 0,       RXB(XG), RXB(XS), REN(XG), K,1,1) EMITB(0x5E) \
        MRM(REG(XG), MOD(XS), REG(XS))                                      \
        EPW(REP(PS), 0,       RMB(XG), RMB(XS), REM(XG), K,1,1) EMITB(0x5E) \
        MRM(REG(XG), MOD(XS), REG(XS))

#define divqsMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EPW(REG(PS), 0,       RXB(XG), RXB(MS), REN(XG), K,1,1) EMITB(0x5E) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPW(REP(PS), 0,       RMB(XG), RXB(MS), REM(XG), K,1,1) EMITB(0x5E) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define divqsPrr(XG, PS, XS)                                                \
        divqs4rr(W(XG), W(PS), W(XG), W(XS))

#define divqsPld(XG, PS, MS, DS)                                            \
        divqs4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define divqs4rr(XD, PS, XS, XT)                                            \
        EPW(REG(PS), MOD(PS), RXB(XD), RXB(XT), REN(XS), K,1,1) EMITB(0x5E) \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EPW(REP(PS), MOD(PS), RMB(XD), RMB(XT), REM(XS), K,1,1) EMITB(0x5E) \
        MRM(REG(XD), MOD(XT), REG(XT))

#define divqs4ld(XD, PS, XS, MT, DT)                                        \
    ADR EPW(REG(PS), MOD(PS), RXB(XD), RXB(MT), REN(XS), K,1,1) EMITB(0x5E) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EPW(REP(PS), MOD(PS), RMB(XD), RXB(MT), REM(XS), K,1,1) EMITB(0x5E) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* dvr (G = S / G), (D = T / S) if (#D != #T) */

#define dvrqsMrr(XG, PS, XS)     /* merging-masking only */                 \
        EPW(REG(PS), 0,       RXB(XG), RXB(XG), REN(XS), K,1,1) EMITB(0x5E) \
        MRM(REG(XG), MOD(XG), REG(XG))                                      \
        EPW(REP(PS), 0,       RMB(XG), RMB(XG), REM(XS), K,1,1) EMITB(0x5E) \
        MRM(REG(XG), MOD(XG), REG(XG))

#define dvrqsMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EVW(3,       RXB(MS),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
        EPW(REG(PS), 0,       RXB(XG), RXB(XG),    0x1E, K,1,1) EMITB(0x5E) \
        MRM(REG(XG), MOD(XG), REG(XG))                                      \
    ADR EVW(3,       RXB(MS),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)                                 \
        EPW(REP(PS), 0,       RMB(XG), RMB(XG),    0x1E, K,1,1) EMITB(0x5E) \
        MRM(REG(XG), MOD(XG), REG(XG))

#define dvrqsPrr(XG, PS, XS)                                                \
        dvrqs4rr(W(XG), W(PS), W(XG), W(XS))

#define dvrqsPld(XG, PS, MS, DS)                                            \
        dvrqs4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define dvrqs4rr(XD, PS, XS, XT)                                            \
        EPW(REG(PS), MOD(PS), RXB(XD), RXB(XS), REN(XT), K,1,1) EMITB(0x5E) \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EPW(REP(PS), MOD(PS), RMB(XD), RMB(XS), REM(XT), K,1,1) EMITB(0x5E) \
        MRM(REG(XD), MOD(XS), REG(XS))

#define dvrqs4ld(XD, PS, XS, MT, DT)                                        \
    ADR EVW(3,       RXB(MT),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
        EPW(REG(PS), MOD(PS), RXB(XD), RXB(XS),    0x1E, K,1,1) EMITB(0x5E) \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
    ADR EVW(3,       RXB(MT),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)                                 \
        EPW(REP(PS), MOD(PS), RMB(XD), RMB(XS),    0x1E, K,1,1) EMITB(0x5E) \
        MRM(REG(XD), MOD(XS), REG(XS))

#define dvrqs_rr(XG, XS)                                                    \
        dvrqs3rr(W(XG), W(XG), W(XS))

#define dvrqs_ld(XG, MS, DS)                                                \
        dvrqs3ld(W(XG), W(XG), W(MS), W(DS))

#define dvrqs3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XS), REN(XT), K, 1, 1) EMITB(0x5E)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EVW(RMB(XD), RMB(XS), REM(XT), K, 1, 1) EMITB(0x5E)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define dvrqs3ld(XD, XS, MT, DT)                                            \
    ADR EVW(3,       RXB(MT),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
        EVW(RXB(XD), RXB(XS),    0x1E, K, 1, 1) EMITB(0x5E)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
    ADR EVW(3,       RXB(MT),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)                                 \
        EVW(RMB(XD), RMB(XS),    0x1E, K, 1, 1) EMITB(0x5E)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

/* sqr (D = sqrt S) */

#define sqrqsMrr(XD, PS, XS)     /* merging-masking only */                 \
        EPW(REG(PS), 0,       RXB(XD), RXB(XS),    0x00, K,1,1) EMITB(0x51) \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EPW(REP(PS), 0,       RMB(XD), RMB(XS),    0x00, K,1,1) EMITB(0x51) \
        MRM(REG(XD), MOD(XS), REG(XS))

#define sqrqsMld(XD, PS, MS, DS) /* merging-masking only */                 \
    ADR EPW(REG(PS), 0,       RXB(XD), RXB(MS),    0x00, K,1,1) EMITB(0x51) \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPW(REP(PS), 0,       RMB(XD), RXB(MS),    0x00, K,1,1) EMITB(0x51) \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define sqrqsPrr(XD, PS, XS)                                                \
        EPW(REG(PS), MOD(PS), RXB(XD), RXB(XS),    0x00, K,1,1) EMITB(0x51) \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EPW(REP(PS), MOD(PS), RMB(XD), RMB(XS),    0x00, K,1,1) EMITB(0x51) \
        MRM(REG(XD), MOD(XS), REG(XS))

#define sqrqsPld(XD, PS, MS, DS)                                            \
    ADR EPW(REG(PS), MOD(PS), RXB(XD), RXB(MS),    0x00, K,1,1) EMITB(0x51) \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPW(REP(PS), MOD(PS), RMB(XD), RXB(MS),    0x00, K,1,1) EMITB(0x51) \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

/* fma (G = G + S * T) if (#G != #S && #G != #T) */

#if RT_SIMD_COMPAT_FMA <= 1

#define fmaqsMrr(XG, PS, XS, XT)     /* merging-masking only */             \
        EPW(REG(PS), 0,       RXB(XG), RXB(XT), REN(XS), K,1,2) EMITB(0xB8) \
        MRM(REG(XG), MOD(XT), REG(XT))                                      \
        EPW(REP(PS), 0,       RMB(XG), RMB(XT), REM(XS), K,1,2) EMITB(0xB8) \
        MRM(REG(XG), MOD(XT), REG(XT))

#define fmaqsMld(XG, PS, XS, MT, DT) /* merging-masking only */             \
    ADR EPW(REG(PS), 0,       RXB(XG), RXB(MT), REN(XS), K,1,2) EMITB(0xB8) \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EPW(REP(PS), 0,       RMB(XG), RXB(MT), REM(XS), K,1,2) EMITB(0xB8) \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

#define fmaqsPrr(XG, PS, XS, XT)                                            \
        EPW(REG(PS), MOD(PS), RXB(XG), RXB(XT), REN(XS), K,1,2) EMITB(0xB8) \
        MRM(REG(XG), MOD(XT), REG(XT))                                      \
        EPW(REP(PS), MOD(PS), RMB(XG), RMB(XT), REM(XS), K,1,2) EMITB(0xB8) \
        MRM(REG(XG), MOD(XT), REG(XT))

#define fmaqsPld(XG, PS, XS, MT, DT)                                        \
    ADR EPW(REG(PS), MOD(PS), RXB(XG), RXB(MT), REN(XS), K,1,2) EMITB(0xB8) \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EPW(REP(PS), MOD(PS), RMB(XG), RXB(MT), REM(XS), K,1,2) EMITB(0xB8) \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

#endif /* RT_SIMD_COMPAT_FMA */

#if RT_SIMD_COMPAT_FMA == 2

#define fmaqsMrr(XG, PS, XS, XT)     /* merging-masking only */             \
        movqx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulqsMrr(W(XS), W(PS), W(XT))                                       \
        addqsMrr(W(XG), W(PS), W(XS))                                       \
        movqx_ld(W(XS), Mebp, inf_SCR01(0))

#define fmaqsMld(XG, PS, XS, MT, DT) /* merging-masking only */             \
        movqx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulqsMld(W(XS), W(PS), W(MT), W(DT))                                \
        addqsMrr(W(XG), W(PS), W(XS))                                       \
        movqx_ld(W(XS), Mebp, inf_SCR01(0))

#define fmaqsPrr(XG, PS, XS, XT)                                            \
        movqx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulqsPrr(W(XS), W(PS), W(XT))                                       \
        addqsPrr(W(XG), W(PS), W(XS))                                       \
        movqx_ld(W(XS), Mebp, inf_SCR01(0))

#define fmaqsPld(XG, PS, XS, MT, DT)                                        \
        movqx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulqsPld(W(XS), W(PS), W(MT), W(DT))                                \
        addqsPrr(W(XG), W(PS), W(XS))                                       \
        movqx_ld(W(XS), Mebp, inf_SCR01(0))

#endif /* RT_SIMD_COMPAT_FMA */

/* fms (G = G - S * T) if (#G != #S && #G != #T) */

#if RT_SIMD_COMPAT_FMS <= 1

#define fmsqsMrr(XG, PS, XS, XT)     /* merging-masking only */             \
        EPW(REG(PS), 0,       RXB(XG), RXB(XT), REN(XS), K,1,2) EMITB(0xBC) \
        MRM(REG(XG), MOD(XT), REG(XT))                                      \
        EPW(REP(PS), 0,       RMB(XG), RMB(XT), REM(XS), K,1,2) EMITB(0xBC) \
        MRM(REG(XG), MOD(XT), REG(XT))

#define fmsqsMld(XG, PS, XS, MT, DT) /* merging-masking only */             \
    ADR EPW(REG(PS), 0,       RXB(XG), RXB(MT), REN(XS), K,1,2) EMITB(0xBC) \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EPW(REP(PS), 0,       RMB(XG), RXB(MT), REM(XS), K,1,2) EMITB(0xBC) \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

#define fmsqsPrr(XG, PS, XS, XT)                                            \
        EPW(REG(PS), MOD(PS), RXB(XG), RXB(XT), REN(XS), K,1,2) EMITB(0xBC) \
        MRM(REG(XG), MOD(XT), REG(XT))                                      \
        EPW(REP(PS), MOD(PS), RMB(XG), RMB(XT), REM(XS), K,1,2) EMITB(0xBC) \
        MRM(REG(XG), MOD(XT), REG(XT))

#define fmsqsPld(XG, PS, XS, MT, DT)                                        \
    ADR EPW(REG(PS), MOD(PS), RXB(XG), RXB(MT), REN(XS), K,1,2) EMITB(0xBC) \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EPW(REP(PS), MOD(PS), RMB(XG), RXB(MT), REM(XS), K,1,2) EMITB(0xBC) \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

#endif /* RT_SIMD_COMPAT_FMS */

#if RT_SIMD_COMPAT_FMS == 2

#define fmsqsMrr(XG, PS, XS, XT)     /* merging-masking only */             \
        movqx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulqsMrr(W(XS), W(PS), W(XT))                                       \
        subqsMrr(W(XG), W(PS), W(XS))                                       \
        movqx_ld(W(XS), Mebp, inf_SCR01(0))

#define fmsqsMld(XG, PS, XS, MT, DT) /* merging-masking only */             \
        movqx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulqsMld(W(XS), W(PS), W(MT), W(DT))                                \
        subqsMrr(W(XG), W(PS), W(XS))                                       \
        movqx_ld(W(XS), Mebp, inf_SCR01(0))

#define fmsqsPrr(XG, PS, XS, XT)                                            \
        movqx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulqsPrr(W(XS), W(PS), W(XT))                                       \
        subqsPrr(W(XG), W(PS), W(XS))                                       \
        movqx_ld(W(XS), Mebp, inf_SCR01(0))

#define fmsqsPld(XG, PS, XS, MT, DT)                                        \
        movqx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulqsPld(W(XS), W(PS), W(MT), W(DT))                                \
        subqsPrr(W(XG), W(PS), W(XS))                                       \
        movqx_ld(W(XS), Mebp, inf_SCR01(0))

#endif /* RT_SIMD_COMPAT_FMS */

/* ceq (D = S == T ? 1 : 0) */

#define ceqqsPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))

#define ceqqsPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x00))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x00))

#define ceqqs4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,1) EMITB(0xC2) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,1) EMITB(0xC2) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))

#define ceqqs4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,1) EMITB(0xC2) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x00))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,1) EMITB(0xC2) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x00))

/* cne (D = S != T ? 1 : 0) */

#define cneqsPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))

#define cneqsPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x04))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x04))

#define cneqs4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,1) EMITB(0xC2) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,1) EMITB(0xC2) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))

#define cneqs4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,1) EMITB(0xC2) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x04))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,1) EMITB(0xC2) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x04))

/* clt (D = S < T ? 1 : 0) */

#define cltqsPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))

#define cltqsPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x01))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x01))

#define cltqs4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,1) EMITB(0xC2) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,1) EMITB(0xC2) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))

#define cltqs4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,1) EMITB(0xC2) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x01))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,1) EMITB(0xC2) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x01))

/* cle (D = S <= T ? 1 : 0) */

#define cleqsPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))

#define cleqsPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x02))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x02))

#define cleqs4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,1) EMITB(0xC2) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,1) EMITB(0xC2) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))

#define cleqs4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,1) EMITB(0xC2) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x02))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,1) EMITB(0xC2) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x02))

/* cgt (D = S > T ? 1 : 0) */

#define cgtqsPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))

#define cgtqsPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x06))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x06))

#define cgtqs4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,1) EMITB(0xC2) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,1) EMITB(0xC2) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))

#define cgtqs4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,1) EMITB(0xC2) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x06))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,1) EMITB(0xC2) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x06))

/* cge (D = S >= T ? 1 : 0) */

#define cgeqsPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))

#define cgeqsPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x05))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x05))

#define cgeqs4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,1) EMITB(0xC2) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,1) EMITB(0xC2) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))

#define cgeqs4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,1) EMITB(0xC2) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x05))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,1) EMITB(0xC2) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x05))

/* mxx (D = mask-from-predicate S), (D = predicate-from-mask S) */

#define mmxqx_rr(XD, PS)                                                    \
        mmxqx_ld(W(XD), W(PS), Mebp, inf_GPC07)

#define mxmqx_rr(PD, XS)                                                    \
        mxmqx_ld(W(PD), W(XS), Mebp, inf_GPC07)

/* mxj (jump to lb) if (S satisfies mask condition) - NONE, FULL */

#define mxjqx_rx(PS, mask, lb)   /* destroys Reax, if S == mask jump lb */  \
        mkxzx_rx(Reax, W(PS))                                               \
        REX(1,             0) EMITB(0x8B)                                   \
        MRM(0x07,       0x03, 0x00)                                         \
        mkxzx_rx(Reax, Y(PS))                                               \
        REX(0,             1)                                               \
        EMITB(0x03 | (0x08 << ((S0(mask, 64, K) & 0x1) << 1)))              \
        MRM(0x00,       0x03, 0x07)                                         \
        cmpwx_ri(Reax, IH(S0(mask, 64, K)))                                 \
        jeqxx_lb(lb)

#define mkxzx_rx(RD, PS)     /* not portable, do not use outside */         \
        VEX(RXB(RD),       0,    0x00, 0, 1, 1) EMITB(0x93)                 \
        MRM(REG(RD),    0x03, REG(PS))

/* mov (D = S), predicated */

#define mxvqx_rr(XD, PS, XS)     /* merging-masking only */                 \
        EPW(REG(PS), 0,       RXB(XD), RXB(XS), 0x00, K,1,1) EMITB(0x28)    \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EPW(REP(PS), 0,       RMB(XD), RMB(XS), 0x00, K,1,1) EMITB(0x28)    \
        MRM(REG(XD), MOD(XS), REG(XS))

#define mxvqx_ld(XD, PS, MS, DS) /* zeroing-masking only */                 \
    ADR EPW(REG(PS), 1,       RXB(XD), RXB(MS), 0x00, K,1,1) EMITB(0x28)    \
        MRM(REG(XD), MOD(MS), REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPW(REP(PS), 1,       RMB(XD), RXB(MS), 0x00, K,1,1) EMITB(0x28)    \
        MRM(REG(XD), MOD(MS), REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define mxvqx_st(XS, PS, MD, DD) /* merging-masking only */                 \
    ADR EPW(REG(PS), 0,       RXB(XS), RXB(MD), 0x00, K,1,1) EMITB(0x29)    \
        MRM(REG(XS), MOD(MD), REG(MD))                                      \
        AUX(SIB(MD), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPW(REP(PS), 0,       RMB(XS), RXB(MD), 0x00, K,1,1) EMITB(0x29)    \
        MRM(REG(XS), MOD(MD), REG(MD))                                      \
        AUX(SIB(MD), EMITW(VZL(DS)), EMPTY)

#define selqx_rr(XD, PS, XS, XT) /* (D = P == 0 ? S : T) */                 \
        EPW(REG(PS), 0,       RXB(XD), RXB(XT), REN(XS), K,1,2) EMITB(0x65) \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EPW(REP(PS), 0,       RMB(XD), RMB(XT), REM(XS), K,1,2) EMITB(0x65) \
        MRM(REG(XD), MOD(XT), REG(XT))

#define selqx_ld(XD, PS, XS, MT, DT)                                        \
        EPW(REG(PS), 0,       RXB(XD), RXB(MT), REN(XS), K,1,2) EMITB(0x65) \
        MRM(REG(XD), MOD(MT), REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DS)), EMPTY)                                 \
        EPW(REP(PS), 0,       RMB(XD), RXB(MT), REM(XS), K,1,2) EMITB(0x65) \
        MRM(REG(XD), MOD(MT), REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DS)), EMPTY)

#define gthqx_ld(XD, PS, MS, XT) /* zeroing-masking only */                 \
        VEX(0,             0,    0x00, 0, 0, 1) EMITB(0x90)                 \
        MRM(1,          0x03, REG(PS))                                      \
    ADR EPW(1,  1, RXB(XD), R1B(MS)|R1B(XT)<<1,    0x00, K,1,2) EMITB(0x93) \
        MRM(REG(XD),    0x00,(REN(MS)&0x08)|0x04)                           \
        EMITB(0x0<<6|REG(XT)<<3|REG(MS)) /* <- VSIB */                      \
        VEX(0,             0,    0x00, 0, 0, 1) EMITB(0x90)                 \
        MRM(1,          0x03, REP(PS))                                      \
    ADR EPW(1,  1, RMB(XD), R1B(MS)|R1B(XT)<<1,    0x10, K,1,2) EMITB(0x93) \
        MRM(REG(XD),    0x00,(REN(MS)&0x08)|0x04)                           \
        EMITB(0x0<<6|REG(XT)<<3|REG(MS)) /* <- VSIB */

#define gtiqx_ld(XD, PS, MS, XT) /* zeroing-masking only */                 \
        VEX(0,             0,    0x00, 0, 0, 1) EMITB(0x90)                 \
        MRM(1,          0x03, REG(PS))                                      \
    ADR EPW(1,  1, RXB(XD), R1B(MS)|R1B(XT)<<1,    0x00, K,1,2) EMITB(0x93) \
        MRM(REG(XD),    0x00,(REN(MS)&0x08)|0x04)                           \
        EMITB(0x3<<6|REG(XT)<<3|REG(MS)) /* <- VSIB */                      \
        VEX(0,             0,    0x00, 0, 0, 1) EMITB(0x90)                 \
        MRM(1,          0x03, REP(PS))                                      \
    ADR EPW(1,  1, RMB(XD), R1B(MS)|R1B(XT)<<1,    0x10, K,1,2) EMITB(0x93) \
        MRM(REG(XD),    0x00,(REN(MS)&0x08)|0x04)                           \
        EMITB(0x3<<6|REG(XT)<<3|REG(MS)) /* <- VSIB */

#define sctqx_st(XS, PS, MD, XT) /* merging-masking only */                 \
        VEX(0,             0,    0x00, 0, 0, 1) EMITB(0x90)                 \
        MRM(1,          0x03, REG(PS))                                      \
    ADR EPW(1,  0, RXB(XS), R1B(MD)|R1B(XT)<<1,    0x00, K,1,2) EMITB(0xA3) \
        MRM(REG(XS),    0x00,(REN(MD)&0x08)|0x04)                           \
        EMITB(0x0<<6|REG(XT)<<3|REG(MD)) /* <- VSIB */                      \
        VEX(0,             0,    0x00, 0, 0, 1) EMITB(0x90)                 \
        MRM(1,          0x03, REP(PS))                                      \
    ADR EPW(1,  0, RMB(XS), R1B(MD)|R1B(XT)<<1,    0x10, K,1,2) EMITB(0xA3) \
        MRM(REG(XS),    0x00,(REN(MD)&0x08)|0x04)                           \
        EMITB(0x0<<6|REG(XT)<<3|REG(MD)) /* <- VSIB */

#define sciqx_st(XS, PS, MD, XT) /* merging-masking only */                 \
        VEX(0,             0,    0x00, 0, 0, 1) EMITB(0x90)                 \
        MRM(1,          0x03, REG(PS))                                      \
    ADR EPW(1,  0, RXB(XS), R1B(MD)|R1B(XT)<<1,    0x00, K,1,2) EMITB(0xA3) \
        MRM(REG(XS),    0x00,(REN(MD)&0x08)|0x04)                           \
        EMITB(0x3<<6|REG(XT)<<3|REG(MD)) /* <- VSIB */                      \
        VEX(0,             0,    0x00, 0, 0, 1) EMITB(0x90)                 \
        MRM(1,          0x03, REP(PS))                                      \
    ADR EPW(1,  0, RMB(XS), R1B(MD)|R1B(XT)<<1,    0x10, K,1,2) EMITB(0xA3) \
        MRM(REG(XS),    0x00,(REN(MD)&0x08)|0x04)                           \
        EMITB(0x3<<6|REG(XT)<<3|REG(MD)) /* <- VSIB */

/* and (G = G & S), (D = S & T) if (#D != #T) */

#define andqxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EPW(REG(PS), 0,       RXB(XG), RXB(XS), REN(XG), K,1,1) EMITB(0xDB) \
        MRM(REG(XG), MOD(XS), REG(XS))                                      \
        EPW(REP(PS), 0,       RMB(XG), RMB(XS), REM(XG), K,1,1) EMITB(0xDB) \
        MRM(REG(XG), MOD(XS), REG(XS))

#define andqxMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EPW(REG(PS), 0,       RXB(XG), RXB(MS), REN(XG), K,1,1) EMITB(0xDB) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPW(REP(PS), 0,       RMB(XG), RXB(MS), REM(XG), K,1,1) EMITB(0xDB) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define andqxPrr(XG, PS, XS)                                                \
        andqx4rr(W(XG), W(PS), W(XG), W(XS))

#define andqxPld(XG, PS, MS, DS)                                            \
        andqx4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define andqx4rr(XD, PS, XS, XT)                                            \
        EPW(REG(PS), MOD(PS), RXB(XD), RXB(XT), REN(XS), K,1,1) EMITB(0xDB) \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EPW(REP(PS), MOD(PS), RMB(XD), RMB(XT), REM(XS), K,1,1) EMITB(0xDB) \
        MRM(REG(XD), MOD(XT), REG(XT))

#define andqx4ld(XD, PS, XS, MT, DT)                                        \
    ADR EPW(REG(PS), MOD(PS), RXB(XD), RXB(MT), REN(XS), K,1,1) EMITB(0xDB) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EPW(REP(PS), MOD(PS), RMB(XD), RXB(MT), REM(XS), K,1,1) EMITB(0xDB) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* orr (G = G | S), (D = S | T) if (#D != #T) */

#define orrqxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EPW(REG(PS), 0,       RXB(XG), RXB(XS), REN(XG), K,1,1) EMITB(0xEB) \
        MRM(REG(XG), MOD(XS), REG(XS))                                      \
        EPW(REP(PS), 0,       RMB(XG), RMB(XS), REM(XG), K,1,1) EMITB(0xEB) \
        MRM(REG(XG), MOD(XS), REG(XS))

#define orrqxMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EPW(REG(PS), 0,       RXB(XG), RXB(MS), REN(XG), K,1,1) EMITB(0xEB) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPW(REP(PS), 0,       RMB(XG), RXB(MS), REM(XG), K,1,1) EMITB(0xEB) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define orrqxPrr(XG, PS, XS)                                                \
        orrqx4rr(W(XG), W(PS), W(XG), W(XS))

#define orrqxPld(XG, PS, MS, DS)                                            \
        orrqx4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define orrqx4rr(XD, PS, XS, XT)                                            \
        EPW(REG(PS), MOD(PS), RXB(XD), RXB(XT), REN(XS), K,1,1) EMITB(0xEB) \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EPW(REP(PS), MOD(PS), RMB(XD), RMB(XT), REM(XS), K,1,1) EMITB(0xEB) \
        MRM(REG(XD), MOD(XT), REG(XT))

#define orrqx4ld(XD, PS, XS, MT, DT)                                        \
    ADR EPW(REG(PS), MOD(PS), RXB(XD), RXB(MT), REN(XS), K,1,1) EMITB(0xEB) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EPW(REP(PS), MOD(PS), RMB(XD), RXB(MT), REM(XS), K,1,1) EMITB(0xEB) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* xor (G = G ^ S), (D = S ^ T) if (#D != #T) */

#define xorqxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EPW(REG(PS), 0,       RXB(XG), RXB(XS), REN(XG), K,1,1) EMITB(0xEF) \
        MRM(REG(XG), MOD(XS), REG(XS))                                      \
        EPW(REP(PS), 0,       RMB(XG), RMB(XS), REM(XG), K,1,1) EMITB(0xEF) \
        MRM(REG(XG), MOD(XS), REG(XS))

#define xorqxMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EPW(REG(PS), 0,       RXB(XG), RXB(MS), REN(XG), K,1,1) EMITB(0xEF) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPW(REP(PS), 0,       RMB(XG), RXB(MS), REM(XG), K,1,1) EMITB(0xEF) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define xorqxPrr(XG, PS, XS)                                                \
        xorqx4rr(W(XG), W(PS), W(XG), W(XS))

#define xorqxPld(XG, PS, MS, DS)                                            \
        xorqx4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define xorqx4rr(XD, PS, XS, XT)                                            \
        EPW(REG(PS), MOD(PS), RXB(XD), RXB(XT), REN(XS), K,1,1) EMITB(0xEF) \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EPW(REP(PS), MOD(PS), RMB(XD), RMB(XT), REM(XS), K,1,1) EMITB(0xEF) \
        MRM(REG(XD), MOD(XT), REG(XT))

#define xorqx4ld(XD, PS, XS, MT, DT)                                        \
    ADR EPW(REG(PS), MOD(PS), RXB(XD), RXB(MT), REN(XS), K,1,1) EMITB(0xEF) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EPW(REP(PS), MOD(PS), RMB(XD), RXB(MT), REM(XS), K,1,1) EMITB(0xEF) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* not (G = ~G), (D = ~S) */

#define notqxMrx(XG, PS)         /* merging-masking only */                 \
        notqxMrr(W(XG), W(PS), W(XG))

#define notqxMrr(XD, PS, XS)     /* merging-masking only */                 \
        EPW(REG(PS), 0,       RXB(XD),       3, REN(XS), K,1,1) EMITB(0xDF) \
        MRM(REG(XD),    0x03, 0x07)                                         \
        EPW(REP(PS), 0,       RMB(XD),       3, REM(XS), K,1,1) EMITB(0xDF) \
        MRM(REG(XD),    0x03, 0x07)

#define notqxPrx(XG, PS)                                                    \
        notqxPrr(W(XG), W(PS), W(XG))

#define notqxPrr(XD, PS, XS)                                                \
        EPW(REG(PS), MOD(PS), RXB(XD),       3, REN(XS), K,1,1) EMITB(0xDF) \
        MRM(REG(XD),    0x03, 0x07)                                         \
        EPW(REP(PS), MOD(PS), RMB(XD),       3, REM(XS), K,1,1) EMITB(0xDF) \
        MRM(REG(XD),    0x03, 0x07)

/* add (G = G + S), (D = S + T) if (#D != #T) */

#define addqxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EPW(REG(PS), 0,       RXB(XG), RXB(XS), REN(XG), K,1,1) EMITB(0xD4) \
        MRM(REG(XG), MOD(XS), REG(XS))                                      \
        EPW(REP(PS), 0,       RMB(XG), RMB(XS), REM(XG), K,1,1) EMITB(0xD4) \
        MRM(REG(XG), MOD(XS), REG(XS))

#define addqxMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EPW(REG(PS), 0,       RXB(XG), RXB(MS), REN(XG), K,1,1) EMITB(0xD4) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPW(REP(PS), 0,       RMB(XG), RXB(MS), REM(XG), K,1,1) EMITB(0xD4) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define addqxPrr(XG, PS, XS)                                                \
        addqx4rr(W(XG), W(PS), W(XG), W(XS))

#define addqxPld(XG, PS, MS, DS)                                            \
        addqx4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define addqx4rr(XD, PS, XS, XT)                                            \
        EPW(REG(PS), MOD(PS), RXB(XD), RXB(XT), REN(XS), K,1,1) EMITB(0xD4) \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EPW(REP(PS), MOD(PS), RMB(XD), RMB(XT), REM(XS), K,1,1) EMITB(0xD4) \
        MRM(REG(XD), MOD(XT), REG(XT))

#define addqx4ld(XD, PS, XS, MT, DT)                                        \
    ADR EPW(REG(PS), MOD(PS), RXB(XD), RXB(MT), REN(XS), K,1,1) EMITB(0xD4) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EPW(REP(PS), MOD(PS), RMB(XD), RXB(MT), REM(XS), K,1,1) EMITB(0xD4) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* sub (G = G - S), (D = S - T) if (#D != #T) */

#define subqxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EPW(REG(PS), 0,       RXB(XG), RXB(XS), REN(XG), K,1,1) EMITB(0xFB) \
        MRM(REG(XG), MOD(XS), REG(XS))                                      \
        EPW(REP(PS), 0,       RMB(XG), RMB(XS), REM(XG), K,1,1) EMITB(0xFB) \
        MRM(REG(XG), MOD(XS), REG(XS))

#define subqxMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EPW(REG(PS), 0,       RXB(XG), RXB(MS), REN(XG), K,1,1) EMITB(0xFB) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPW(REP(PS), 0,       RMB(XG), RXB(MS), REM(XG), K,1,1) EMITB(0xFB) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define subqxPrr(XG, PS, XS)                                                \
        subqx4rr(W(XG), W(PS), W(XG), W(XS))

#define subqxPld(XG, PS, MS, DS)                                            \
        subqx4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define subqx4rr(XD, PS, XS, XT)                                            \
        EPW(REG(PS), MOD(PS), RXB(XD), RXB(XT), REN(XS), K,1,1) EMITB(0xFB) \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EPW(REP(PS), MOD(PS), RMB(XD), RMB(XT), REM(XS), K,1,1) EMITB(0xFB) \
        MRM(REG(XD), MOD(XT), REG(XT))

#define subqx4ld(XD, PS, XS, MT, DT)                                        \
    ADR EPW(REG(PS), MOD(PS), RXB(XD), RXB(MT), REN(XS), K,1,1) EMITB(0xFB) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EPW(REP(PS), MOD(PS), RMB(XD), RXB(MT), REM(XS), K,1,1) EMITB(0xFB) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* sbr (G = S - G), (D = T - S) if (#D != #T) */

#define sbrqxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EPW(REG(PS), 0,       RXB(XG), RXB(XG), REN(XS), K,1,1) EMITB(0xFB) \
        MRM(REG(XG), MOD(XG), REG(XG))                                      \
        EPW(REP(PS), 0,       RMB(XG), RMB(XG), REM(XS), K,1,1) EMITB(0xFB) \
        MRM(REG(XG), MOD(XG), REG(XG))

#define sbrqxMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EVW(3,       RXB(MS),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
        EPW(REG(PS), 0,       RXB(XG), RXB(XG),    0x1E, K,1,1) EMITB(0xFB) \
        MRM(REG(XG), MOD(XG), REG(XG))                                      \
    ADR EVW(3,       RXB(MS),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)                                 \
        EPW(REP(PS), 0,       RMB(XG), RMB(XG),    0x1E, K,1,1) EMITB(0xFB) \
        MRM(REG(XG), MOD(XG), REG(XG))

#define sbrqxPrr(XG, PS, XS)                                                \
        sbrqx4rr(W(XG), W(PS), W(XG), W(XS))

#define sbrqxPld(XG, PS, MS, DS)                                            \
        sbrqx4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define sbrqx4rr(XD, PS, XS, XT)                                            \
        EPW(REG(PS), MOD(PS), RXB(XD), RXB(XS), REN(XT), K,1,1) EMITB(0xFB) \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EPW(REP(PS), MOD(PS), RMB(XD), RMB(XS), REM(XT), K,1,1) EMITB(0xFB) \
        MRM(REG(XD), MOD(XS), REG(XS))

#define sbrqx4ld(XD, PS, XS, MT, DT)                                        \
    ADR EVW(3,       RXB(MT),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
        EPW(REG(PS), MOD(PS), RXB(XD), RXB(XS),    0x1E, K,1,1) EMITB(0xFB) \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
    ADR EVW(3,       RXB(MT),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)                                 \
        EPW(REP(PS), MOD(PS), RMB(XD), RMB(XS),    0x1E, K,1,1) EMITB(0xFB) \
        MRM(REG(XD), MOD(XS), REG(XS))

#define sbrqx_rr(XG, XS)                                                    \
        sbrqx3rr(W(XG), W(XG), W(XS))

#define sbrqx_ld(XG, MS, DS)                                                \
        sbrqx3ld(W(XG), W(XG), W(MS), W(DS))

#define sbrqx3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XS), REN(XT), K, 1, 1) EMITB(0xFB)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EVW(RMB(XD), RMB(XS), REM(XT), K, 1, 1) EMITB(0xFB)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define sbrqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(3,       RXB(MT),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
        EVW(RXB(XD), RXB(XS),    0x1E, K, 1, 1) EMITB(0xFB)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
    ADR EVW(3,       RXB(MT),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)                                 \
        EVW(RMB(XD), RMB(XS),    0x1E, K, 1, 1) EMITB(0xFB)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

/* mul (G = G * S), (D = S * T) if (#D != #T) */

#if (RT_AWEX2 < 2)

#define mulqxMrr(XG, PS, XS)     /* merging-masking only */                 \
        movqx_st(W(XG), Mebp, inf_SCR01(0))                                 \
        movqx_st(W(XS), Mebp, inf_SCR02(0))                                 \
        mulqx_xx()                                                          \
        mxvqxMld(W(XG), W(PS), Mebp, inf_SCR01(0))

#define mulqxMld(XG, PS, MS, DS) /* merging-masking only */                 \
        movqx_st(W(XG), Mebp, inf_SCR01(0))                                 \
        movqx_ld(W(XG), W(MS), W(DS))                                       \
        movqx_st(W(XG), Mebp, inf_SCR02(0))                                 \
        movqx_ld(W(XG), Mebp, inf_SCR01(0))                                 \
        mulqx_xx()                                                          \
        mxvqxMld(W(XG), W(PS), Mebp, inf_SCR01(0))

#define mulqxPrr(XG, PS, XS)                                                \
        mulqx4rr(W(XG), W(PS), W(XG), W(XS))

#define mulqxPld(XG, PS, MS, DS)                                            \
        mulqx4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define mulqx4rr(XD, PS, XS, XT)                                            \
        movqx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        movqx_st(W(XT), Mebp, inf_SCR02(0))                                 \
        mulqx_xx()                                                          \
        mxvqxPld(W(XD), W(PS), Mebp, inf_SCR01(0))

#define mulqx4ld(XD, PS, XS, MT, DT)                                        \
        movqx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        movqx_ld(W(XS), W(MT), W(DT))                                       \
        movqx_st(W(XS), Mebp, inf_SCR02(0))                                 \
        movqx_ld(W(XS), Mebp, inf_SCR01(0))                                 \
        mulqx_xx()                                                          \
        mxvqxPld(W(XD), W(PS), Mebp, inf_SCR01(0))

#define mxvqxMld(XD, PS, MS, DS) /* not portable, do not use outside */     \
    ADR EPW(REG(PS), 0,       RXB(XD), RXB(MS), 0x00, K,1,1) EMITB(0x28)    \
        MRM(REG(XD), MOD(MS), REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPW(REP(PS), 0,       RMB(XD), RXB(MS), 0x00, K,1,1) EMITB(0x28)    \
        MRM(REG(XD), MOD(MS), REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define mxvqxPld(XD, PS, MS, DS) /* not portable, do not use outside */     \
    ADR EPW(REG(PS), MOD(PS), RXB(XD), RXB(MS), 0x00, K,1,1) EMITB(0x28)    \
        MRM(REG(XD), MOD(MS), REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPW(REP(PS), MOD(PS), RMB(XD), RXB(MS), 0x00, K,1,1) EMITB(0x28)    \
        MRM(REG(XD), MOD(MS), REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#else /* RT_AWEX2 >= 2 */

#define mulqxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EPW(REG(PS), 0,       RXB(XG), RXB(XS), REN(XG), K,1,2) EMITB(0x40) \
        MRM(REG(XG), MOD(XS), REG(XS))                                      \
        EPW(REP(PS), 0,       RMB(XG), RMB(XS), REM(XG), K,1,2) EMITB(0x40) \
        MRM(REG(XG), MOD(XS), REG(XS))

#define mulqxMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EPW(REG(PS), 0,       RXB(XG), RXB(MS), REN(XG), K,1,2) EMITB(0x40) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPW(REP(PS), 0,       RMB(XG), RXB(MS), REM(XG), K,1,2) EMITB(0x40) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define mulqxPrr(XG, PS, XS)                                                \
        mulqx4rr(W(XG), W(PS), W(XG), W(XS))

#define mulqxPld(XG, PS, MS, DS)                                            \
        mulqx4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define mulqx4rr(XD, PS, XS, XT)                                            \
        EPW(REG(PS), MOD(PS), RXB(XD), RXB(XT), REN(XS), K,1,2) EMITB(0x40) \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EPW(REP(PS), MOD(PS), RMB(XD), RMB(XT), REM(XS), K,1,2) EMITB(0x40) \
        MRM(REG(XD), MOD(XT), REG(XT))

#define mulqx4ld(XD, PS, XS, MT, DT)                                        \
    ADR EPW(REG(PS), MOD(PS), RXB(XD), RXB(MT), REN(XS), K,1,2) EMITB(0x40) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EPW(REP(PS), MOD(PS), RMB(XD), RXB(MT), REM(XS), K,1,2) EMITB(0x40) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

#endif /* RT_AWEX2 >= 2 */

/* ceq (D = S == T ? 1 : 0) */

#define ceqqxPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))

#define ceqqxPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x00))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x00))

#define ceqqx4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,3) EMITB(0x1E) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,3) EMITB(0x1E) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))

#define ceqqx4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,3) EMITB(0x1E) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x00))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,3) EMITB(0x1E) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x00))

/* cne (D = S != T ? 1 : 0) */

#define cneqxPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))

#define cneqxPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x04))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x04))

#define cneqx4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,3) EMITB(0x1E) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,3) EMITB(0x1E) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))

#define cneqx4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,3) EMITB(0x1E) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x04))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,3) EMITB(0x1E) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x04))

/* clt (D = S < T ? 1 : 0), unsigned */

#define cltqxPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))

#define cltqxPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x01))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x01))

#define cltqx4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,3) EMITB(0x1E) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,3) EMITB(0x1E) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))

#define cltqx4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,3) EMITB(0x1E) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x01))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,3) EMITB(0x1E) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x01))

/* clt (D = S < T ? 1 : 0), signed */

#define cltqnPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))

#define cltqnPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x01))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x01))

#define cltqn4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,3) EMITB(0x1F) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,3) EMITB(0x1F) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))

#define cltqn4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,3) EMITB(0x1F) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x01))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,3) EMITB(0x1F) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x01))

/* cle (D = S <= T ? 1 : 0), unsigned */

#define cleqxPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))

#define cleqxPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x02))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x02))

#define cleqx4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,3) EMITB(0x1E) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,3) EMITB(0x1E) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))

#define cleqx4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,3) EMITB(0x1E) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x02))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,3) EMITB(0x1E) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x02))

/* cle (D = S <= T ? 1 : 0), signed */

#define cleqnPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))

#define cleqnPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x02))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x02))

#define cleqn4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,3) EMITB(0x1F) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,3) EMITB(0x1F) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))

#define cleqn4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,3) EMITB(0x1F) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x02))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,3) EMITB(0x1F) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x02))

/* cgt (D = S > T ? 1 : 0), unsigned */

#define cgtqxPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))

#define cgtqxPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x06))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x06))

#define cgtqx4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,3) EMITB(0x1E) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,3) EMITB(0x1E) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))

#define cgtqx4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,3) EMITB(0x1E) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x06))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,3) EMITB(0x1E) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x06))

/* cgt (D = S > T ? 1 : 0), signed */

#define cgtqnPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))

#define cgtqnPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x06))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x06))

#define cgtqn4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,3) EMITB(0x1F) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,3) EMITB(0x1F) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))

#define cgtqn4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,3) EMITB(0x1F) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x06))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,3) EMITB(0x1F) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x06))

/* cge (D = S >= T ? 1 : 0), unsigned */

#define cgeqxPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))

#define cgeqxPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x05))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x05))

#define cgeqx4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,3) EMITB(0x1E) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,3) EMITB(0x1E) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))

#define cgeqx4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,3) EMITB(0x1E) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x05))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,3) EMITB(0x1E) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x05))

/* cge (D = S >= T ? 1 : 0), signed */

#define cgeqnPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))

#define cgeqnPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x05))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x05))

#define cgeqn4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,3) EMITB(0x1F) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,3) EMITB(0x1F) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))

#define cgeqn4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,3) EMITB(0x1F) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x05))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,3) EMITB(0x1F) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x05))

/******************************************************************************/
/**********************************   SIMD   **********************************/
/******************************************************************************/

/* elm (D = S), store first SIMD element with natural alignment
 * allows to decouple scalar subset from SIMD where appropriate */

#define elmqx_st(XS, MD, DD) /* 1st elem as in mem with SIMD load/store */  \
        elmjx_st(W(XS), W(MD), W(DD))

/***************   packed double-precision generic move/logic   ***************/

/* mov (D = S) */

#define movqx_rr(XD, XS)                                                    \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define movqx_ld(XD, MS, DS)                                                \
    ADR EVW(RXB(XD), RXB(MS),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MS),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define movqx_st(XS, MD, DD)                                                \
    ADR EVW(RXB(XS), RXB(MD),    0x00, K, 1, 1) EMITB(0x29)                 \
        MRM(REG(XS),    0x02, REG(MD))                                      \
        AUX(SIB(MD), EMITW(VAL(DD)), EMPTY)                                 \
    ADR EVW(RMB(XS), RXB(MD),    0x00, K, 1, 1) EMITB(0x29)                 \
        MRM(REG(XS),    0x02, REG(MD))                                      \
        AUX(SIB(MD), EMITW(VZL(DD)), EMPTY)

/* mmv (G = G mask-merge S) where (mask-elem: 0 keeps G, -1 picks S)
 * uses Xmm0 implicitly as a mask register, destroys Xmm0, 0-masked XS elems */

#define mmvqx_rr(XG, XS)                                                    \
        ck1qx_rm(Xmm0, Mebp, inf_GPC07)                                     \
        EKW(RXB(XG), RXB(XS),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(REG(XG), MOD(XS), REG(XS))                                      \
        ck1qx_rm(XmmG, Mebp, inf_GPC07)                                     \
        EKW(RMB(XG), RMB(XS),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(REG(XG), MOD(XS), REG(XS))

#define mmvqx_ld(XG, MS, DS)                                                \
        ck1qx_rm(Xmm0, Mebp, inf_GPC07)                                     \
    ADR EKW(RXB(XG), RXB(MS),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
        ck1qx_rm(XmmG, Mebp, inf_GPC07)                                     \
    ADR EKW(RMB(XG), RXB(MS),    0x00, K, 1, 1) EMITB(0x28)                 \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define mmvqx_st(XS, MG, DG)                                                \
        ck1qx_rm(Xmm0, Mebp, inf_GPC07)                                     \
    ADR EKW(RXB(XS), RXB(MG),    0x00, K, 1, 1) EMITB(0x29)                 \
        MRM(REG(XS),    0x02, REG(MG))                                      \
        AUX(SIB(MG), EMITW(VAL(DG)), EMPTY)                                 \
        ck1qx_rm(XmmG, Mebp, inf_GPC07)                                     \
    ADR EKW(RMB(XS), RXB(MG),    0x00, K, 1, 1) EMITB(0x29)                 \
        MRM(REG(XS),    0x02, REG(MG))                                      \
        AUX(SIB(MG), EMITW(VZL(DG)), EMPTY)

#if (RT_AWEX2 < 2)

/* and (G = G & S), (D = S & T) if (#D != #T) */

#define andqx_rr(XG, XS)                                                    \
        andqx3rr(W(XG), W(XG), W(XS))

#define andqx_ld(XG, MS, DS)                                                \
        andqx3ld(W(XG), W(XG), W(MS), W(DS))

#define andqx3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 1) EMITB(0xDB)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 1) EMITB(0xDB)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define andqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 1) EMITB(0xDB)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 1) EMITB(0xDB)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* ann (G = ~G & S), (D = ~S & T) if (#D != #T) */

#define annqx_rr(XG, XS)                                                    \
        annqx3rr(W(XG), W(XG), W(XS))

#define annqx_ld(XG, MS, DS)                                                \
        annqx3ld(W(XG), W(XG), W(MS), W(DS))

#define annqx3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 1) EMITB(0xDF)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 1) EMITB(0xDF)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define annqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 1) EMITB(0xDF)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 1) EMITB(0xDF)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* orr (G = G | S), (D = S | T) if (#D != #T) */

#define orrqx_rr(XG, XS)                                                    \
        orrqx3rr(W(XG), W(XG), W(XS))

#define orrqx_ld(XG, MS, DS)                                                \
        orrqx3ld(W(XG), W(XG), W(MS), W(DS))

#define orrqx3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 1) EMITB(0xEB)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 1) EMITB(0xEB)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define orrqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 1) EMITB(0xEB)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 1) EMITB(0xEB)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* orn (G = ~G | S), (D = ~S | T) if (#D != #T) */

#define ornqx_rr(XG, XS)                                                    \
        notqx_rx(W(XG))                                                     \
        orrqx_rr(W(XG), W(XS))

#define ornqx_ld(XG, MS, DS)                                                \
        notqx_rx(W(XG))                                                     \
        orrqx_ld(W(XG), W(MS), W(DS))

#define ornqx3rr(XD, XS, XT)                                                \
        notqx_rr(W(XD), W(XS))                                              \
        orrqx_rr(W(XD), W(XT))

#define ornqx3ld(XD, XS, MT, DT)                                            \
        notqx_rr(W(XD), W(XS))                                              \
        orrqx_ld(W(XD), W(MT), W(DT))

/* xor (G = G ^ S), (D = S ^ T) if (#D != #T) */

#define xorqx_rr(XG, XS)                                                    \
        xorqx3rr(W(XG), W(XG), W(XS))

#define xorqx_ld(XG, MS, DS)                                                \
        xorqx3ld(W(XG), W(XG), W(MS), W(DS))

#define xorqx3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 1) EMITB(0xEF)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 1) EMITB(0xEF)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define xorqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 1) EMITB(0xEF)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 1) EMITB(0xEF)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

#else /* RT_AWEX2 >= 2 */

/* and (G = G & S), (D = S & T) if (#D != #T) */

#define andqx_rr(XG, XS)                                                    \
        andqx3rr(W(XG), W(XG), W(XS))

#define andqx_ld(XG, MS, DS)                                                \
        andqx3ld(W(XG), W(XG), W(MS), W(DS))

#define andqx3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 1) EMITB(0x54)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 1) EMITB(0x54)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define andqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 1) EMITB(0x54)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 1) EMITB(0x54)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* ann (G = ~G & S), (D = ~S & T) if (#D != #T) */

#define annqx_rr(XG, XS)                                                    \
        annqx3rr(W(XG), W(XG), W(XS))

#define annqx_ld(XG, MS, DS)                                                \
        annqx3ld(W(XG), W(XG), W(MS), W(DS))

#define annqx3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 1) EMITB(0x55)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 1) EMITB(0x55)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define annqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 1) EMITB(0x55)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 1) EMITB(0x55)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* orr (G = G | S), (D = S | T) if (#D != #T) */

#define orrqx_rr(XG, XS)                                                    \
        orrqx3rr(W(XG), W(XG), W(XS))

#define orrqx_ld(XG, MS, DS)                                                \
        orrqx3ld(W(XG), W(XG), W(MS), W(DS))

#define orrqx3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 1) EMITB(0x56)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 1) EMITB(0x56)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define orrqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 1) EMITB(0x56)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 1) EMITB(0x56)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* orn (G = ~G | S), (D = ~S | T) if (#D != #T) */

#define ornqx_rr(XG, XS)                                                    \
        notqx_rx(W(XG))                                                     \
        orrqx_rr(W(XG), W(XS))

#define ornqx_ld(XG, MS, DS)                                                \
        notqx_rx(W(XG))                                                     \
        orrqx_ld(W(XG), W(MS), W(DS))

#define ornqx3rr(XD, XS, XT)                                                \
        notqx_rr(W(XD), W(XS))                                              \
        orrqx_rr(W(XD), W(XT))

#define ornqx3ld(XD, XS, MT, DT)                                            \
        notqx_rr(W(XD), W(XS))                                              \
        orrqx_ld(W(XD), W(MT), W(DT))

/* xor (G = G ^ S), (D = S ^ T) if (#D != #T) */

#define xorqx_rr(XG, XS)                                                    \
        xorqx3rr(W(XG), W(XG), W(XS))

#define xorqx_ld(XG, MS, DS)                                                \
        xorqx3ld(W(XG), W(XG), W(MS), W(DS))

#define xorqx3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 1) EMITB(0x57)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 1) EMITB(0x57)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define xorqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 1) EMITB(0x57)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 1) EMITB(0x57)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

#endif /* RT_AWEX2 >= 2 */

/* not (G = ~G), (D = ~S) */

#define notqx_rx(XG)                                                        \
        notqx_rr(W(XG), W(XG))

#define notqx_rr(XD, XS)                                                    \
        EVW(RXB(XD),       3, REN(XS), K, 1, 1) EMITB(0x55)                 \
        MRM(REG(XD),    0x03, 0x07)                                         \
        EVW(RMB(XD),       3, REM(XS), K, 1, 1) EMITB(0x55)                 \
        MRM(REG(XD),    0x03, 0x07)

/************   packed double-precision floating-point arithmetic   ***********/

/* neg (G = -G), (D = -S) */

#define negqs_rx(XG)                                                        \
        negqs_rr(W(XG), W(XG))

#define negqs_rr(XD, XS)                                                    \
        xorqx3ld(W(XD), W(XS), Mebp, inf_GPC06_64)

/* add (G = G + S), (D = S + T) if (#D != #T) */

#define addqs_rr(XG, XS)                                                    \
        addqs3rr(W(XG), W(XG), W(XS))

#define addqs_ld(XG, MS, DS)                                                \
        addqs3ld(W(XG), W(XG), W(MS), W(DS))

#define addqs3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 1) EMITB(0x58)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 1) EMITB(0x58)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define addqs3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 1) EMITB(0x58)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 1) EMITB(0x58)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

        /* adp, adh are defined in rtbase.h (first 15-regs only)
         * under "COMMON SIMD INSTRUCTIONS" section */

/* sub (G = G - S), (D = S - T) if (#D != #T) */

#define subqs_rr(XG, XS)                                                    \
        subqs3rr(W(XG), W(XG), W(XS))

#define subqs_ld(XG, MS, DS)                                                \
        subqs3ld(W(XG), W(XG), W(MS), W(DS))

#define subqs3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 1) EMITB(0x5C)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 1) EMITB(0x5C)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define subqs3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 1) EMITB(0x5C)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 1) EMITB(0x5C)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* mul (G = G * S), (D = S * T) if (#D != #T) */

#define mulqs_rr(XG, XS)                                                    \
        mulqs3rr(W(XG), W(XG), W(XS))

#define mulqs_ld(XG, MS, DS)                                                \
        mulqs3ld(W(XG), W(XG), W(MS), W(DS))

#define mulqs3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 1) EMITB(0x59)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 1) EMITB(0x59)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define mulqs3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 1) EMITB(0x59)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 1) EMITB(0x59)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

        /* mlp, mlh are defined in rtbase.h
         * under "COMMON SIMD INSTRUCTIONS" section */

/* div (G = G / S), (D = S / T) if (#D != #T) and on ARMv7 if (#D != #S) */

#define divqs_rr(XG, XS)                                                    \
        divqs3rr(W(XG), W(XG), W(XS))

#define divqs_ld(XG, MS, DS)                                                \
        divqs3ld(W(XG), W(XG), W(MS), W(DS))

#define divqs3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 1) EMITB(0x5E)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 1) EMITB(0x5E)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define divqs3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 1) EMITB(0x5E)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 1) EMITB(0x5E)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* sqr (D = sqrt S) */

#define sqrqs_rr(XD, XS)                                                    \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 1) EMITB(0x51)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 1) EMITB(0x51)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define sqrqs_ld(XD, MS, DS)                                                \
    ADR EVW(RXB(XD), RXB(MS),    0x00, K, 1, 1) EMITB(0x51)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MS),    0x00, K, 1, 1) EMITB(0x51)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

/* cbr (D = cbrt S) */

        /* cbe, cbs, cbr are defined in rtbase.h
         * under "COMMON SIMD INSTRUCTIONS" section */

/* rcp (D = 1.0 / S)
 * accuracy/behavior may vary across supported targets, use accordingly */

#if   RT_SIMD_COMPAT_RCP == 0

#define rceqs_rr(XD, XS)                                                    \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 2) EMITB(0xCA)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 2) EMITB(0xCA)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define rcsqs_rr(XG, XS) /* destroys XS */

#elif RT_SIMD_COMPAT_RCP == 2

#define rceqs_rr(XD, XS)                                                    \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 2) EMITB(0x4C)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 2) EMITB(0x4C)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define rcsqs_rr(XG, XS) /* destroys XS */                                  \
        mulqs_rr(W(XS), W(XG))                                              \
        mulqs_rr(W(XS), W(XG))                                              \
        addqs_rr(W(XG), W(XG))                                              \
        subqs_rr(W(XG), W(XS))

#endif /* RT_SIMD_COMPAT_RCP */

        /* rce, rcs, rcp are defined in rtconf.h
         * under "COMMON SIMD INSTRUCTIONS" section */

/* rsq (D = 1.0 / sqrt S)
 * accuracy/behavior may vary across supported targets, use accordingly */

#if   RT_SIMD_COMPAT_RSQ == 0

#define rseqs_rr(XD, XS)                                                    \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 2) EMITB(0xCC)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 2) EMITB(0xCC)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define rssqs_rr(XG, XS) /* destroys XS */

#elif RT_SIMD_COMPAT_RSQ == 2

#define rseqs_rr(XD, XS)                                                    \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 2) EMITB(0x4E)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 2) EMITB(0x4E)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define rssqs_rr(XG, XS) /* destroys XS */                                  \
        mulqs_rr(W(XS), W(XG))                                              \
        mulqs_rr(W(XS), W(XG))                                              \
        subqs_ld(W(XS), Mebp, inf_GPC03_64)                                 \
        mulqs_ld(W(XS), Mebp, inf_GPC02_64)                                 \
        mulqs_rr(W(XG), W(XS))

#endif /* RT_SIMD_COMPAT_RSQ */

        /* rse, rss, rsq are defined in rtconf.h
         * under "COMMON SIMD INSTRUCTIONS" section */

/* fma (G = G + S * T) if (#G != #S && #G != #T)
 * NOTE: x87 fpu-fallbacks for fma/fms use round-to-nearest mode by default,
 * enable RT_SIMD_COMPAT_FMR for current SIMD rounding mode to be honoured */

#if RT_SIMD_COMPAT_FMA <= 1

#define fmaqs_rr(XG, XS, XT)                                                \
        EVW(RXB(XG), RXB(XT), REN(XS), K, 1, 2) EMITB(0xB8)                 \
        MRM(REG(XG), MOD(XT), REG(XT))                                      \
        EVW(RMB(XG), RMB(XT), REM(XS), K, 1, 2) EMITB(0xB8)                 \
        MRM(REG(XG), MOD(XT), REG(XT))

#define fmaqs_ld(XG, XS, MT, DT)                                            \
    ADR EVW(RXB(XG), RXB(MT), REN(XS), K, 1, 2) EMITB(0xB8)                 \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XG), RXB(MT), REM(XS), K, 1, 2) EMITB(0xB8)                 \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

#endif /* RT_SIMD_COMPAT_FMA */

/* fms (G = G - S * T) if (#G != #S && #G != #T)
 * NOTE: due to final negation being outside of rounding on all POWER systems
 * only symmetric rounding modes (RN, RZ) are compatible across all targets */

#if RT_SIMD_COMPAT_FMS <= 1

#define fmsqs_rr(XG, XS, XT)                                                \
        EVW(RXB(XG), RXB(XT), REN(XS), K, 1, 2) EMITB(0xBC)                 \
        MRM(REG(XG), MOD(XT), REG(XT))                                      \
        EVW(RMB(XG), RMB(XT), REM(XS), K, 1, 2) EMITB(0xBC)                 \
        MRM(REG(XG), MOD(XT), REG(XT))

#define fmsqs_ld(XG, XS, MT, DT)                                            \
    ADR EVW(RXB(XG), RXB(MT), REN(XS), K, 1, 2) EMITB(0xBC)                 \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XG), RXB(MT), REM(XS), K, 1, 2) EMITB(0xBC)                 \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

#endif /* RT_SIMD_COMPAT_FMS */

/*************   packed double-precision floating-point compare   *************/

/* min (G = G < S ? G : S), (D = S < T ? S : T) if (#D != #T) */

#define minqs_rr(XG, XS)                                                    \
        minqs3rr(W(XG), W(XG), W(XS))

#define minqs_ld(XG, MS, DS)                                                \
        minqs3ld(W(XG), W(XG), W(MS), W(DS))

#define minqs3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 1) EMITB(0x5D)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 1) EMITB(0x5D)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define minqs3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 1) EMITB(0x5D)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 1) EMITB(0x5D)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

        /* mnp, mnh are defined in rtbase.h
         * under "COMMON SIMD INSTRUCTIONS" section */

/* max (G = G > S ? G : S), (D = S > T ? S : T) if (#D != #T) */

#define maxqs_rr(XG, XS)                                                    \
        maxqs3rr(W(XG), W(XG), W(XS))

#define maxqs_ld(XG, MS, DS)                                                \
        maxqs3ld(W(XG), W(XG), W(MS), W(DS))

#define maxqs3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 1) EMITB(0x5F)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 1) EMITB(0x5F)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define maxqs3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 1) EMITB(0x5F)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 1) EMITB(0x5F)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

        /* mxp, mxh are defined in rtbase.h
         * under "COMMON SIMD INSTRUCTIONS" section */

/* ceq (G = G == S ? -1 : 0), (D = S == T ? -1 : 0) if (#D != #T) */

#define ceqqs_rr(XG, XS)                                                    \
        ceqqs3rr(W(XG), W(XG), W(XS))

#define ceqqs_ld(XG, MS, DS)                                                \
        ceqqs3ld(W(XG), W(XG), W(MS), W(DS))

#define ceqqs3rr(XD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))                                  \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
        EVW(0,       RMB(XT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))                                  \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

#define ceqqs3ld(XD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x00))                           \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x00))                           \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

/* cne (G = G != S ? -1 : 0), (D = S != T ? -1 : 0) if (#D != #T) */

#define cneqs_rr(XG, XS)                                                    \
        cneqs3rr(W(XG), W(XG), W(XS))

#define cneqs_ld(XG, MS, DS)                                                \
        cneqs3ld(W(XG), W(XG), W(MS), W(DS))

#define cneqs3rr(XD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))                                  \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
        EVW(0,       RMB(XT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))                                  \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

#define cneqs3ld(XD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x04))                           \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x04))                           \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

/* clt (G = G < S ? -1 : 0), (D = S < T ? -1 : 0) if (#D != #T) */

#define cltqs_rr(XG, XS)                                                    \
        cltqs3rr(W(XG), W(XG), W(XS))

#define cltqs_ld(XG, MS, DS)                                                \
        cltqs3ld(W(XG), W(XG), W(MS), W(DS))

#define cltqs3rr(XD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
        EVW(0,       RMB(XT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

#define cltqs3ld(XD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x01))                           \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x01))                           \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

/* cle (G = G <= S ? -1 : 0), (D = S <= T ? -1 : 0) if (#D != #T) */

#define cleqs_rr(XG, XS)                                                    \
        cleqs3rr(W(XG), W(XG), W(XS))

#define cleqs_ld(XG, MS, DS)                                                \
        cleqs3ld(W(XG), W(XG), W(MS), W(DS))

#define cleqs3rr(XD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
        EVW(0,       RMB(XT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

#define cleqs3ld(XD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x02))                           \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x02))                           \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

/* cgt (G = G > S ? -1 : 0), (D = S > T ? -1 : 0) if (#D != #T) */

#define cgtqs_rr(XG, XS)                                                    \
        cgtqs3rr(W(XG), W(XG), W(XS))

#define cgtqs_ld(XG, MS, DS)                                                \
        cgtqs3ld(W(XG), W(XG), W(MS), W(DS))

#define cgtqs3rr(XD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))                                  \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
        EVW(0,       RMB(XT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))                                  \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

#define cgtqs3ld(XD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x06))                           \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x06))                           \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

/* cge (G = G >= S ? -1 : 0), (D = S >= T ? -1 : 0) if (#D != #T) */

#define cgeqs_rr(XG, XS)                                                    \
        cgeqs3rr(W(XG), W(XG), W(XS))

#define cgeqs_ld(XG, MS, DS)                                                \
        cgeqs3ld(W(XG), W(XG), W(MS), W(DS))

#define cgeqs3rr(XD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))                                  \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
        EVW(0,       RMB(XT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))                                  \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

#define cgeqs3ld(XD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x05))                           \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 1) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x05))                           \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

/* mkj (jump to lb) if (S satisfies mask condition) */

#define RT_SIMD_MASK_NONE64_512    0x0000   /* none satisfy the condition */
#define RT_SIMD_MASK_FULL64_512    0x00FF   /*  all satisfy the condition */

/* #define mk1wx_rx(RD)                    (defined in 32_1K4-bit header) */

#define mkjqx_rx(XS, mask, lb)   /* destroys Reax, if S == mask jump lb */  \
        ck1qx_rm(W(XS), Mebp, inf_GPC07)                                    \
        mk1wx_rx(Reax)                                                      \
        REX(1,             0) EMITB(0x8B)                                   \
        MRM(0x07,       0x03, 0x00)                                         \
        ck1qx_rm(X(XS), Mebp, inf_GPC07)                                    \
        mk1wx_rx(Reax)                                                      \
        REX(0,             1)                                               \
        EMITB(0x03 | (0x08 << ((S0(mask, 64, K) & 0x1) << 1)))              \
        MRM(0x00,       0x03, 0x07)                                         \
        cmpwx_ri(Reax, IH(S0(mask, 64, K)))                                 \
        jeqxx_lb(lb)

/*************   packed double-precision floating-point convert   *************/

/* cvz (D = fp-to-signed-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks)
 * NOTE: due to compatibility with legacy targets, fp64 SIMD fp-to-int
 * round instructions are only accurate within 64-bit signed int range */

#define rnzqs_rr(XD, XS)     /* round towards zero */                       \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x03))                                  \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x03))

#define rnzqs_ld(XD, MS, DS) /* round towards zero */                       \
    ADR EVW(RXB(XD), RXB(MS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMITB(0x03))                           \
    ADR EVW(RMB(XD), RXB(MS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMITB(0x03))

#if (RT_AWEX2 < 2)

#define cvzqs_rr(XD, XS)     /* round towards zero */                       \
        movqx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        fpuzs_ld(Mebp,  inf_SCR01(0x00))                                    \
        fpuzt_st(Mebp,  inf_SCR01(0x00))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x08))                                    \
        fpuzt_st(Mebp,  inf_SCR01(0x08))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x10))                                    \
        fpuzt_st(Mebp,  inf_SCR01(0x10))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x18))                                    \
        fpuzt_st(Mebp,  inf_SCR01(0x18))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x20))                                    \
        fpuzt_st(Mebp,  inf_SCR01(0x20))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x28))                                    \
        fpuzt_st(Mebp,  inf_SCR01(0x28))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x30))                                    \
        fpuzt_st(Mebp,  inf_SCR01(0x30))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x38))                                    \
        fpuzt_st(Mebp,  inf_SCR01(0x38))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x40))                                    \
        fpuzt_st(Mebp,  inf_SCR01(0x40))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x48))                                    \
        fpuzt_st(Mebp,  inf_SCR01(0x48))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x50))                                    \
        fpuzt_st(Mebp,  inf_SCR01(0x50))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x58))                                    \
        fpuzt_st(Mebp,  inf_SCR01(0x58))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x60))                                    \
        fpuzt_st(Mebp,  inf_SCR01(0x60))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x68))                                    \
        fpuzt_st(Mebp,  inf_SCR01(0x68))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x70))                                    \
        fpuzt_st(Mebp,  inf_SCR01(0x70))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x78))                                    \
        fpuzt_st(Mebp,  inf_SCR01(0x78))                                    \
        movqx_ld(W(XD), Mebp, inf_SCR01(0))

#define cvzqs_ld(XD, MS, DS) /* round towards zero */                       \
        movqx_ld(W(XD), W(MS), W(DS))                                       \
        cvzqs_rr(W(XD), W(XD))

#else /* RT_AWEX2 >= 2 */

#define cvzqs_rr(XD, XS)     /* round towards zero */                       \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 1) EMITB(0x7A)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 1) EMITB(0x7A)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cvzqs_ld(XD, MS, DS) /* round towards zero */                       \
    ADR EVW(RXB(XD), RXB(MS),    0x00, K, 1, 1) EMITB(0x7A)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MS),    0x00, K, 1, 1) EMITB(0x7A)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#endif /* RT_AWEX2 >= 2 */

/* cvp (D = fp-to-signed-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: due to compatibility with legacy targets, fp64 SIMD fp-to-int
 * round instructions are only accurate within 64-bit signed int range */

#define rnpqs_rr(XD, XS)     /* round towards +inf */                       \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))

#define rnpqs_ld(XD, MS, DS) /* round towards +inf */                       \
    ADR EVW(RXB(XD), RXB(MS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMITB(0x02))                           \
    ADR EVW(RMB(XD), RXB(MS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMITB(0x02))

#if (RT_AWEX2 < 2)

#define cvpqs_rr(XD, XS)     /* round towards +inf */                       \
        rnpqs_rr(W(XD), W(XS))                                              \
        cvzqs_rr(W(XD), W(XD))

#define cvpqs_ld(XD, MS, DS) /* round towards +inf */                       \
        rnpqs_ld(W(XD), W(MS), W(DS))                                       \
        cvzqs_rr(W(XD), W(XD))

#else /* RT_AWEX2 >= 2 */

#define cvpqs_rr(XD, XS)     /* round towards +inf */                       \
        ERW(RXB(XD), RXB(XS),    0x00, 2, 1, 1) EMITB(0x7B)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        ERW(RMB(XD), RMB(XS),    0x00, 2, 1, 1) EMITB(0x7B)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cvpqs_ld(XD, MS, DS) /* round towards +inf */                       \
        movqx_ld(W(XD), W(MS), W(DS))                                       \
        cvpqs_rr(W(XD), W(XD))

#endif /* RT_AWEX2 >= 2 */

/* cvm (D = fp-to-signed-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: due to compatibility with legacy targets, fp64 SIMD fp-to-int
 * round instructions are only accurate within 64-bit signed int range */

#define rnmqs_rr(XD, XS)     /* round towards -inf */                       \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))

#define rnmqs_ld(XD, MS, DS) /* round towards -inf */                       \
    ADR EVW(RXB(XD), RXB(MS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMITB(0x01))                           \
    ADR EVW(RMB(XD), RXB(MS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMITB(0x01))

#if (RT_AWEX2 < 2)

#define cvmqs_rr(XD, XS)     /* round towards -inf */                       \
        rnmqs_rr(W(XD), W(XS))                                              \
        cvzqs_rr(W(XD), W(XD))

#define cvmqs_ld(XD, MS, DS) /* round towards -inf */                       \
        rnmqs_ld(W(XD), W(MS), W(DS))                                       \
        cvzqs_rr(W(XD), W(XD))

#else /* RT_AWEX2 >= 2 */

#define cvmqs_rr(XD, XS)     /* round towards -inf */                       \
        ERW(RXB(XD), RXB(XS),    0x00, 1, 1, 1) EMITB(0x7B)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        ERW(RMB(XD), RMB(XS),    0x00, 1, 1, 1) EMITB(0x7B)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cvmqs_ld(XD, MS, DS) /* round towards -inf */                       \
        movqx_ld(W(XD), W(MS), W(DS))                                       \
        cvmqs_rr(W(XD), W(XD))

#endif /* RT_AWEX2 >= 2 */

/* cvn (D = fp-to-signed-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: due to compatibility with legacy targets, fp64 SIMD fp-to-int
 * round instructions are only accurate within 64-bit signed int range */

#define rnnqs_rr(XD, XS)     /* round towards near */                       \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))                                  \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))

#define rnnqs_ld(XD, MS, DS) /* round towards near */                       \
    ADR EVW(RXB(XD), RXB(MS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMITB(0x00))                           \
    ADR EVW(RMB(XD), RXB(MS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMITB(0x00))

#if (RT_AWEX2 < 2)

#define cvnqs_rr(XD, XS)     /* round towards near */                       \
        movqx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        fpuzs_ld(Mebp,  inf_SCR01(0x00))                                    \
        fpuzn_st(Mebp,  inf_SCR01(0x00))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x08))                                    \
        fpuzn_st(Mebp,  inf_SCR01(0x08))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x10))                                    \
        fpuzn_st(Mebp,  inf_SCR01(0x10))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x18))                                    \
        fpuzn_st(Mebp,  inf_SCR01(0x18))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x20))                                    \
        fpuzn_st(Mebp,  inf_SCR01(0x20))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x28))                                    \
        fpuzn_st(Mebp,  inf_SCR01(0x28))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x30))                                    \
        fpuzn_st(Mebp,  inf_SCR01(0x30))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x38))                                    \
        fpuzn_st(Mebp,  inf_SCR01(0x38))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x40))                                    \
        fpuzn_st(Mebp,  inf_SCR01(0x40))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x48))                                    \
        fpuzn_st(Mebp,  inf_SCR01(0x48))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x50))                                    \
        fpuzn_st(Mebp,  inf_SCR01(0x50))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x58))                                    \
        fpuzn_st(Mebp,  inf_SCR01(0x58))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x60))                                    \
        fpuzn_st(Mebp,  inf_SCR01(0x60))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x68))                                    \
        fpuzn_st(Mebp,  inf_SCR01(0x68))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x70))                                    \
        fpuzn_st(Mebp,  inf_SCR01(0x70))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x78))                                    \
        fpuzn_st(Mebp,  inf_SCR01(0x78))                                    \
        movqx_ld(W(XD), Mebp, inf_SCR01(0))

#define cvnqs_ld(XD, MS, DS) /* round towards near */                       \
        movqx_ld(W(XD), W(MS), W(DS))                                       \
        cvnqs_rr(W(XD), W(XD))

#else /* RT_AWEX2 >= 2 */

#define cvnqs_rr(XD, XS)     /* round towards near */                       \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 1) EMITB(0x7B)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 1) EMITB(0x7B)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cvnqs_ld(XD, MS, DS) /* round towards near */                       \
    ADR EVW(RXB(XD), RXB(MS),    0x00, K, 1, 1) EMITB(0x7B)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MS),    0x00, K, 1, 1) EMITB(0x7B)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#endif /* RT_AWEX2 >= 2 */

/* cvt (D = fp-to-signed-int S)
 * rounding mode comes from fp control register (set in FCTRL blocks)
 * NOTE: ROUNDZ is not supported on pre-VSX POWER systems, use cvz
 * NOTE: due to compatibility with legacy targets, fp64 SIMD fp-to-int
 * round instructions are only accurate within 64-bit signed int range */

#define rndqs_rr(XD, XS)                                                    \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))                                  \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))

#define rndqs_ld(XD, MS, DS)                                                \
    ADR EVW(RXB(XD), RXB(MS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMITB(0x04))                           \
    ADR EVW(RMB(XD), RXB(MS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMITB(0x04))

#if (RT_AWEX2 < 2)

#define cvtqs_rr(XD, XS)                                                    \
        rndqs_rr(W(XD), W(XS))                                              \
        cvzqs_rr(W(XD), W(XD))

#define cvtqs_ld(XD, MS, DS)                                                \
        rndqs_ld(W(XD), W(MS), W(DS))                                       \
        cvzqs_rr(W(XD), W(XD))

#else /* RT_AWEX2 >= 2 */

#define cvtqs_rr(XD, XS)                                                    \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 1) EMITB(0x7B)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 1) EMITB(0x7B)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cvtqs_ld(XD, MS, DS)                                                \
    ADR EVW(RXB(XD), RXB(MS),    0x00, K, 1, 1) EMITB(0x7B)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MS),    0x00, K, 1, 1) EMITB(0x7B)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#endif /* RT_AWEX2 >= 2 */

/* cvr (D = fp-to-signed-int S)
 * rounding mode is encoded directly (cannot be used in FCTRL blocks)
 * NOTE: on targets with full-IEEE SIMD fp-arithmetic the ROUND*_F mode
 * isn't always taken into account when used within full-IEEE ASM block
 * NOTE: due to compatibility with legacy targets, fp64 SIMD fp-to-int
 * round instructions are only accurate within 64-bit signed int range */

#define rnrqs_rr(XD, XS, mode)                                              \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(RT_SIMD_MODE_##mode&3))                 \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(RT_SIMD_MODE_##mode&3))

#if (RT_AWEX2 < 2)

#define cvrqs_rr(XD, XS, mode)                                              \
        rnrqs_rr(W(XD), W(XS), mode)                                        \
        cvzqs_rr(W(XD), W(XD))

#else /* RT_AWEX2 >= 2 */

#define cvrqs_rr(XD, XS, mode)                                              \
        ERW(RXB(XD), RXB(XS), 0x00, RT_SIMD_MODE_##mode&3, 1, 1) EMITB(0x7B)\
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        ERW(RMB(XD), RMB(XS), 0x00, RT_SIMD_MODE_##mode&3, 1, 1) EMITB(0x7B)\
        MRM(REG(XD), MOD(XS), REG(XS))

#endif /* RT_AWEX2 >= 2 */

/* cvn (D = signed-int-to-fp S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks) */

#if (RT_AWEX2 < 2)

#define cvnqn_rr(XD, XS)     /* round towards near */                       \
        movqx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        fpuzn_ld(Mebp,  inf_SCR01(0x00))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x00))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x08))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x08))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x10))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x10))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x18))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x18))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x20))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x20))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x28))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x28))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x30))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x30))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x38))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x38))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x40))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x40))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x48))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x48))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x50))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x50))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x58))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x58))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x60))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x60))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x68))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x68))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x70))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x70))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x78))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x78))                                    \
        movqx_ld(W(XD), Mebp, inf_SCR01(0))

#define cvnqn_ld(XD, MS, DS) /* round towards near */                       \
        movqx_ld(W(XD), W(MS), W(DS))                                       \
        cvnqn_rr(W(XD), W(XD))

#else /* RT_AWEX2 >= 2 */

#define cvnqn_rr(XD, XS)     /* round towards near */                       \
        EVW(RXB(XD), RXB(XS),    0x00, K, 2, 1) EMITB(0xE6)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EVW(RMB(XD), RMB(XS),    0x00, K, 2, 1) EMITB(0xE6)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cvnqn_ld(XD, MS, DS) /* round towards near */                       \
    ADR EVW(RXB(XD), RXB(MS),    0x00, K, 2, 1) EMITB(0xE6)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MS),    0x00, K, 2, 1) EMITB(0xE6)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#endif /* RT_AWEX2 >= 2 */

/* cvt (D = signed-int-to-fp S)
 * rounding mode comes from fp control register (set in FCTRL blocks)
 * NOTE: only default ROUNDN is supported on pre-VSX POWER systems */

#if (RT_AWEX2 < 2)

#define cvtqn_rr(XD, XS)                                                    \
        fpucw_st(Mebp,  inf_SCR02(4))                                       \
        mxcsr_st(Mebp,  inf_SCR02(0))                                       \
        shrwx_mi(Mebp,  inf_SCR02(0), IB(3))                                \
        andwx_mi(Mebp,  inf_SCR02(0), IH(0x0C00))                           \
        orrwx_mi(Mebp,  inf_SCR02(0), IB(0x7F))                             \
        fpucw_ld(Mebp,  inf_SCR02(0))                                       \
        cvnqn_rr(W(XD), W(XS))                                              \
        fpucw_ld(Mebp,  inf_SCR02(4))

#define cvtqn_ld(XD, MS, DS)                                                \
        movqx_ld(W(XD), W(MS), W(DS))                                       \
        cvtqn_rr(W(XD), W(XD))

#else /* RT_AWEX2 >= 2 */

#define cvtqn_rr(XD, XS)                                                    \
        EVW(RXB(XD), RXB(XS),    0x00, K, 2, 1) EMITB(0xE6)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EVW(RMB(XD), RMB(XS),    0x00, K, 2, 1) EMITB(0xE6)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cvtqn_ld(XD, MS, DS)                                                \
    ADR EVW(RXB(XD), RXB(MS),    0x00, K, 2, 1) EMITB(0xE6)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MS),    0x00, K, 2, 1) EMITB(0xE6)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#endif /* RT_AWEX2 >= 2 */

/* cvn (D = unsigned-int-to-fp S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks) */

#if (RT_AWEX2 < 2)

#define cvnqx_rr(XD, XS)     /* round towards near */                       \
        movqx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        movwx_mi(Mebp,  inf_SCR02(0x00), IW(0x5F800000))    /* 2^64 fp32 */ \
        fpuzn_ld(Mebp,  inf_SCR01(0x00))                                    \
        cmpwx_mi(Mebp,  inf_SCR01(0x04), IC(0))                             \
        EMITB(0x7D) EMITB(0x07 + x67)                                       \
        addws_ld(Mebp,  inf_SCR02(0x00))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x00))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x08))                                    \
        cmpwx_mi(Mebp,  inf_SCR01(0x0C), IC(0))                             \
        EMITB(0x7D) EMITB(0x07 + x67)                                       \
        addws_ld(Mebp,  inf_SCR02(0x00))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x08))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x10))                                    \
        cmpwx_mi(Mebp,  inf_SCR01(0x14), IC(0))                             \
        EMITB(0x7D) EMITB(0x07 + x67)                                       \
        addws_ld(Mebp,  inf_SCR02(0x00))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x10))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x18))                                    \
        cmpwx_mi(Mebp,  inf_SCR01(0x1C), IC(0))                             \
        EMITB(0x7D) EMITB(0x07 + x67)                                       \
        addws_ld(Mebp,  inf_SCR02(0x00))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x18))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x20))                                    \
        cmpwx_mi(Mebp,  inf_SCR01(0x24), IC(0))                             \
        EMITB(0x7D) EMITB(0x07 + x67)                                       \
        addws_ld(Mebp,  inf_SCR02(0x00))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x20))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x28))                                    \
        cmpwx_mi(Mebp,  inf_SCR01(0x2C), IC(0))                             \
        EMITB(0x7D) EMITB(0x07 + x67)                                       \
        addws_ld(Mebp,  inf_SCR02(0x00))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x28))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x30))                                    \
        cmpwx_mi(Mebp,  inf_SCR01(0x34), IC(0))                             \
        EMITB(0x7D) EMITB(0x07 + x67)                                       \
        addws_ld(Mebp,  inf_SCR02(0x00))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x30))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x38))                                    \
        cmpwx_mi(Mebp,  inf_SCR01(0x3C), IC(0))                             \
        EMITB(0x7D) EMITB(0x07 + x67)                                       \
        addws_ld(Mebp,  inf_SCR02(0x00))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x38))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x40))                                    \
        cmpwx_mi(Mebp,  inf_SCR01(0x44), IC(0))                             \
        EMITB(0x7D) EMITB(0x07 + x67)                                       \
        addws_ld(Mebp,  inf_SCR02(0x00))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x40))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x48))                                    \
        cmpwx_mi(Mebp,  inf_SCR01(0x4C), IC(0))                             \
        EMITB(0x7D) EMITB(0x07 + x67)                                       \
        addws_ld(Mebp,  inf_SCR02(0x00))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x48))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x50))                                    \
        cmpwx_mi(Mebp,  inf_SCR01(0x54), IC(0))                             \
        EMITB(0x7D) EMITB(0x07 + x67)                                       \
        addws_ld(Mebp,  inf_SCR02(0x00))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x50))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x58))                                    \
        cmpwx_mi(Mebp,  inf_SCR01(0x5C), IC(0))                             \
        EMITB(0x7D) EMITB(0x07 + x67)                                       \
        addws_ld(Mebp,  inf_SCR02(0x00))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x58))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x60))                                    \
        cmpwx_mi(Mebp,  inf_SCR01(0x64), IC(0))                             \
        EMITB(0x7D) EMITB(0x07 + x67)                                       \
        addws_ld(Mebp,  inf_SCR02(0x00))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x60))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x68))                                    \
        cmpwx_mi(Mebp,  inf_SCR01(0x6C), IC(0))                             \
        EMITB(0x7D) EMITB(0x07 + x67)                                       \
        addws_ld(Mebp,  inf_SCR02(0x00))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x68))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x70))                                    \
        cmpwx_mi(Mebp,  inf_SCR01(0x74), IC(0))                             \
        EMITB(0x7D) EMITB(0x07 + x67)                                       \
        addws_ld(Mebp,  inf_SCR02(0x00))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x70))                                    \
        fpuzn_ld(Mebp,  inf_SCR01(0x78))                                    \
        cmpwx_mi(Mebp,  inf_SCR01(0x7C), IC(0))                             \
        EMITB(0x7D) EMITB(0x07 + x67)                                       \
        addws_ld(Mebp,  inf_SCR02(0x00))                                    \
        fpuzs_st(Mebp,  inf_SCR01(0x78))                                    \
        movqx_ld(W(XD), Mebp, inf_SCR01(0))

#define cvnqx_ld(XD, MS, DS) /* round towards near */                       \
        movqx_ld(W(XD), W(MS), W(DS))                                       \
        cvnqx_rr(W(XD), W(XD))

#else /* RT_AWEX2 >= 2 */

#define cvnqx_rr(XD, XS)     /* round towards near */                       \
        EVW(RXB(XD), RXB(XS),    0x00, K, 2, 1) EMITB(0x7A)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EVW(RMB(XD), RMB(XS),    0x00, K, 2, 1) EMITB(0x7A)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cvnqx_ld(XD, MS, DS) /* round towards near */                       \
    ADR EVW(RXB(XD), RXB(MS),    0x00, K, 2, 1) EMITB(0x7A)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MS),    0x00, K, 2, 1) EMITB(0x7A)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#endif /* RT_AWEX2 >= 2 */

/* cvt (D = unsigned-int-to-fp S)
 * rounding mode comes from fp control register (set in FCTRL blocks)
 * NOTE: only default ROUNDN is supported on pre-VSX POWER systems */

#if (RT_AWEX2 < 2)

#define cvtqx_rr(XD, XS)                                                    \
        fpucw_st(Mebp,  inf_SCR02(4))                                       \
        mxcsr_st(Mebp,  inf_SCR02(0))                                       \
        shrwx_mi(Mebp,  inf_SCR02(0), IB(3))                                \
        andwx_mi(Mebp,  inf_SCR02(0), IH(0x0C00))                           \
        orrwx_mi(Mebp,  inf_SCR02(0), IB(0x7F))                             \
        fpucw_ld(Mebp,  inf_SCR02(0))                                       \
        cvnqx_rr(W(XD), W(XS))                                              \
        fpucw_ld(Mebp,  inf_SCR02(4))

#define cvtqx_ld(XD, MS, DS)                                                \
        movqx_ld(W(XD), W(MS), W(DS))                                       \
        cvtqx_rr(W(XD), W(XD))

#else /* RT_AWEX2 >= 2 */

#define cvtqx_rr(XD, XS)                                                    \
        EVW(RXB(XD), RXB(XS),    0x00, K, 2, 1) EMITB(0x7A)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EVW(RMB(XD), RMB(XS),    0x00, K, 2, 1) EMITB(0x7A)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cvtqx_ld(XD, MS, DS)                                                \
    ADR EVW(RXB(XD), RXB(MS),    0x00, K, 2, 1) EMITB(0x7A)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MS),    0x00, K, 2, 1) EMITB(0x7A)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#endif /* RT_AWEX2 >= 2 */

/* cuz (D = fp-to-unsigned-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks)
 * NOTE: due to compatibility with legacy targets, fp64 SIMD fp-to-int
 * round instructions are only accurate within 64-bit unsigned int range */

#define ruzqs_rr(XD, XS)     /* round towards zero */                       \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x03))                                  \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x03))

#define ruzqs_ld(XD, MS, DS) /* round towards zero */                       \
    ADR EVW(RXB(XD), RXB(MS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMITB(0x03))                           \
    ADR EVW(RMB(XD), RXB(MS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMITB(0x03))

#if (RT_AWEX2 < 2)

#define cuzqs_rr(XD, XS)     /* round towards zero */                       \
        movqx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        movwx_mi(Mebp,  inf_SCR02(0x00), IW(0x5F000000))    /* 2^63 fp32 */ \
        fpuws_ld(Mebp,  inf_SCR02(0x00))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x00))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzt_st(Mebp,  inf_SCR01(0x00))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzt_st(Mebp,  inf_SCR01(0x00))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x04), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x08))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzt_st(Mebp,  inf_SCR01(0x08))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzt_st(Mebp,  inf_SCR01(0x08))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x0C), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x10))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzt_st(Mebp,  inf_SCR01(0x10))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzt_st(Mebp,  inf_SCR01(0x10))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x14), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x18))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzt_st(Mebp,  inf_SCR01(0x18))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzt_st(Mebp,  inf_SCR01(0x18))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x1C), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x20))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzt_st(Mebp,  inf_SCR01(0x20))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzt_st(Mebp,  inf_SCR01(0x20))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x24), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x28))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzt_st(Mebp,  inf_SCR01(0x28))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzt_st(Mebp,  inf_SCR01(0x28))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x2C), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x30))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzt_st(Mebp,  inf_SCR01(0x30))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzt_st(Mebp,  inf_SCR01(0x30))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x34), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x38))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzt_st(Mebp,  inf_SCR01(0x38))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzt_st(Mebp,  inf_SCR01(0x38))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x3C), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x40))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzt_st(Mebp,  inf_SCR01(0x40))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzt_st(Mebp,  inf_SCR01(0x40))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x44), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x48))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzt_st(Mebp,  inf_SCR01(0x48))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzt_st(Mebp,  inf_SCR01(0x48))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x4C), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x50))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzt_st(Mebp,  inf_SCR01(0x50))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzt_st(Mebp,  inf_SCR01(0x50))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x54), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x58))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzt_st(Mebp,  inf_SCR01(0x58))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzt_st(Mebp,  inf_SCR01(0x58))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x5C), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x60))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzt_st(Mebp,  inf_SCR01(0x60))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzt_st(Mebp,  inf_SCR01(0x60))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x64), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x68))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzt_st(Mebp,  inf_SCR01(0x68))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzt_st(Mebp,  inf_SCR01(0x68))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x6C), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x70))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzt_st(Mebp,  inf_SCR01(0x70))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzt_st(Mebp,  inf_SCR01(0x70))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x74), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x78))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzt_st(Mebp,  inf_SCR01(0x78))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzt_st(Mebp,  inf_SCR01(0x78))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x7C), IW(0x80000000))                    \
        fpuws_st(Mebp,  inf_SCR02(0x00))                                    \
        movqx_ld(W(XD), Mebp, inf_SCR01(0))

#define cuzqs_ld(XD, MS, DS) /* round towards zero */                       \
        movqx_ld(W(XD), W(MS), W(DS))                                       \
        cuzqs_rr(W(XD), W(XD))

#else /* RT_AWEX2 >= 2 */

#define cuzqs_rr(XD, XS)     /* round towards zero */                       \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 1) EMITB(0x78)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 1) EMITB(0x78)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cuzqs_ld(XD, MS, DS) /* round towards zero */                       \
    ADR EVW(RXB(XD), RXB(MS),    0x00, K, 1, 1) EMITB(0x78)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MS),    0x00, K, 1, 1) EMITB(0x78)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#endif /* RT_AWEX2 >= 2 */

/* cup (D = fp-to-unsigned-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: due to compatibility with legacy targets, fp64 SIMD fp-to-int
 * round instructions are only accurate within 64-bit unsigned int range */

#define rupqs_rr(XD, XS)     /* round towards +inf */                       \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))

#define rupqs_ld(XD, MS, DS) /* round towards +inf */                       \
    ADR EVW(RXB(XD), RXB(MS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMITB(0x02))                           \
    ADR EVW(RMB(XD), RXB(MS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMITB(0x02))

#if (RT_AWEX2 < 2)

#define cupqs_rr(XD, XS)     /* round towards +inf */                       \
        rupqs_rr(W(XD), W(XS))                                              \
        cuzqs_rr(W(XD), W(XD))

#define cupqs_ld(XD, MS, DS) /* round towards +inf */                       \
        rupqs_ld(W(XD), W(MS), W(DS))                                       \
        cuzqs_rr(W(XD), W(XD))

#else /* RT_AWEX2 >= 2 */

#define cupqs_rr(XD, XS)     /* round towards +inf */                       \
        ERW(RXB(XD), RXB(XS),    0x00, 2, 1, 1) EMITB(0x79)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        ERW(RMB(XD), RMB(XS),    0x00, 2, 1, 1) EMITB(0x79)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cupqs_ld(XD, MS, DS) /* round towards +inf */                       \
        movqx_ld(W(XD), W(MS), W(DS))                                       \
        cupqs_rr(W(XD), W(XD))

#endif /* RT_AWEX2 >= 2 */

/* cum (D = fp-to-unsigned-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: due to compatibility with legacy targets, fp64 SIMD fp-to-int
 * round instructions are only accurate within 64-bit unsigned int range */

#define rumqs_rr(XD, XS)     /* round towards -inf */                       \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))

#define rumqs_ld(XD, MS, DS) /* round towards -inf */                       \
    ADR EVW(RXB(XD), RXB(MS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMITB(0x01))                           \
    ADR EVW(RMB(XD), RXB(MS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMITB(0x01))

#if (RT_AWEX2 < 2)

#define cumqs_rr(XD, XS)     /* round towards -inf */                       \
        rumqs_rr(W(XD), W(XS))                                              \
        cuzqs_rr(W(XD), W(XD))

#define cumqs_ld(XD, MS, DS) /* round towards -inf */                       \
        rumqs_ld(W(XD), W(MS), W(DS))                                       \
        cuzqs_rr(W(XD), W(XD))

#else /* RT_AWEX2 >= 2 */

#define cumqs_rr(XD, XS)     /* round towards -inf */                       \
        ERW(RXB(XD), RXB(XS),    0x00, 1, 1, 1) EMITB(0x79)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        ERW(RMB(XD), RMB(XS),    0x00, 1, 1, 1) EMITB(0x79)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cumqs_ld(XD, MS, DS) /* round towards -inf */                       \
        movqx_ld(W(XD), W(MS), W(DS))                                       \
        cumqs_rr(W(XD), W(XD))

#endif /* RT_AWEX2 >= 2 */

/* cun (D = fp-to-unsigned-int S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks)
 * NOTE: due to compatibility with legacy targets, fp64 SIMD fp-to-int
 * round instructions are only accurate within 64-bit unsigned int range */

#define runqs_rr(XD, XS)     /* round towards near */                       \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))                                  \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))

#define runqs_ld(XD, MS, DS) /* round towards near */                       \
    ADR EVW(RXB(XD), RXB(MS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMITB(0x00))                           \
    ADR EVW(RMB(XD), RXB(MS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMITB(0x00))

#if (RT_AWEX2 < 2)

#define cunqs_rr(XD, XS)     /* round towards near */                       \
        movqx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        movwx_mi(Mebp,  inf_SCR02(0x00), IW(0x5F000000))    /* 2^63 fp32 */ \
        fpuws_ld(Mebp,  inf_SCR02(0x00))                                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x00))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzn_st(Mebp,  inf_SCR01(0x00))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzn_st(Mebp,  inf_SCR01(0x00))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x04), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x08))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzn_st(Mebp,  inf_SCR01(0x08))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzn_st(Mebp,  inf_SCR01(0x08))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x0C), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x10))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzn_st(Mebp,  inf_SCR01(0x10))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzn_st(Mebp,  inf_SCR01(0x10))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x14), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x18))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzn_st(Mebp,  inf_SCR01(0x18))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzn_st(Mebp,  inf_SCR01(0x18))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x1C), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x20))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzn_st(Mebp,  inf_SCR01(0x20))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzn_st(Mebp,  inf_SCR01(0x20))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x24), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x28))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzn_st(Mebp,  inf_SCR01(0x28))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzn_st(Mebp,  inf_SCR01(0x28))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x2C), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x30))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzn_st(Mebp,  inf_SCR01(0x30))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzn_st(Mebp,  inf_SCR01(0x30))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x34), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x38))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzn_st(Mebp,  inf_SCR01(0x38))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzn_st(Mebp,  inf_SCR01(0x38))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x3C), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x40))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzn_st(Mebp,  inf_SCR01(0x40))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzn_st(Mebp,  inf_SCR01(0x40))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x44), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x48))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzn_st(Mebp,  inf_SCR01(0x48))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzn_st(Mebp,  inf_SCR01(0x48))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x4C), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x50))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzn_st(Mebp,  inf_SCR01(0x50))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzn_st(Mebp,  inf_SCR01(0x50))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x54), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x58))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzn_st(Mebp,  inf_SCR01(0x58))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzn_st(Mebp,  inf_SCR01(0x58))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x5C), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x60))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzn_st(Mebp,  inf_SCR01(0x60))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzn_st(Mebp,  inf_SCR01(0x60))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x64), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x68))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzn_st(Mebp,  inf_SCR01(0x68))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzn_st(Mebp,  inf_SCR01(0x68))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x6C), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x70))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzn_st(Mebp,  inf_SCR01(0x70))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzn_st(Mebp,  inf_SCR01(0x70))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x74), IW(0x80000000))                    \
        fpuzs_ld(Mebp,  inf_SCR01(0x78))                                    \
        cmues_xn(1)                                                         \
        EMITB(0x73) EMITB(0x09 + x67)                                       \
        fpuzn_st(Mebp,  inf_SCR01(0x78))                                    \
        EMITB(0xEB) EMITB(0x14 + x67*2)                                     \
        subes_xn(1)                                                         \
        fpuzn_st(Mebp,  inf_SCR01(0x78))                                    \
        addwx_mi(Mebp,  inf_SCR01(0x7C), IW(0x80000000))                    \
        fpuws_st(Mebp,  inf_SCR02(0x00))                                    \
        movqx_ld(W(XD), Mebp, inf_SCR01(0))

#define cunqs_ld(XD, MS, DS) /* round towards near */                       \
        movqx_ld(W(XD), W(MS), W(DS))                                       \
        cunqs_rr(W(XD), W(XD))

#else /* RT_AWEX2 >= 2 */

#define cunqs_rr(XD, XS)     /* round towards near */                       \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 1) EMITB(0x79)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 1) EMITB(0x79)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cunqs_ld(XD, MS, DS) /* round towards near */                       \
    ADR EVW(RXB(XD), RXB(MS),    0x00, K, 1, 1) EMITB(0x79)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MS),    0x00, K, 1, 1) EMITB(0x79)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#endif /* RT_AWEX2 >= 2 */

/* cut (D = fp-to-unsigned-int S)
 * rounding mode comes from fp control register (set in FCTRL blocks)
 * NOTE: ROUNDZ is not supported on pre-VSX POWER systems, use cuz
 * NOTE: due to compatibility with legacy targets, fp64 SIMD fp-to-int
 * round instructions are only accurate within 64-bit unsigned int range */

#define rudqs_rr(XD, XS)                                                    \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))                                  \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))

#define rudqs_ld(XD, MS, DS)                                                \
    ADR EVW(RXB(XD), RXB(MS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMITB(0x04))                           \
    ADR EVW(RMB(XD), RXB(MS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMITB(0x04))

#if (RT_AWEX2 < 2)

#define cutqs_rr(XD, XS)                                                    \
        rudqs_rr(W(XD), W(XS))                                              \
        cuzqs_rr(W(XD), W(XD))

#define cutqs_ld(XD, MS, DS)                                                \
        rudqs_ld(W(XD), W(MS), W(DS))                                       \
        cuzqs_rr(W(XD), W(XD))

#else /* RT_AWEX2 >= 2 */

#define cutqs_rr(XD, XS)                                                    \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 1) EMITB(0x79)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 1) EMITB(0x79)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cutqs_ld(XD, MS, DS)                                                \
    ADR EVW(RXB(XD), RXB(MS),    0x00, K, 1, 1) EMITB(0x79)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MS),    0x00, K, 1, 1) EMITB(0x79)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#endif /* RT_AWEX2 >= 2 */

/* cur (D = fp-to-unsigned-int S)
 * rounding mode is encoded directly (cannot be used in FCTRL blocks)
 * NOTE: on targets with full-IEEE SIMD fp-arithmetic the ROUND*_F mode
 * isn't always taken into account when used within full-IEEE ASM block
 * NOTE: due to compatibility with legacy targets, fp64 SIMD fp-to-int
 * round instructions are only accurate within 64-bit unsigned int range */

#define rurqs_rr(XD, XS, mode)                                              \
        EVW(RXB(XD), RXB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(RT_SIMD_MODE_##mode&3))                 \
        EVW(RMB(XD), RMB(XS),    0x00, K, 1, 3) EMITB(0x09)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(RT_SIMD_MODE_##mode&3))

#if (RT_AWEX2 < 2)

#define curqs_rr(XD, XS, mode)                                              \
        rurqs_rr(W(XD), W(XS), mode)                                        \
        cuzqs_rr(W(XD), W(XD))

#else /* RT_AWEX2 >= 2 */

#define curqs_rr(XD, XS, mode)                                              \
        ERW(RXB(XD), RXB(XS), 0x00, RT_SIMD_MODE_##mode&3, 1, 1) EMITB(0x79)\
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        ERW(RMB(XD), RMB(XS), 0x00, RT_SIMD_MODE_##mode&3, 1, 1) EMITB(0x79)\
        MRM(REG(XD), MOD(XS), REG(XS))

#endif /* RT_AWEX2 >= 2 */

/************   packed double-precision integer arithmetic/shifts   ***********/

/* add (G = G + S), (D = S + T) if (#D != #T) */

#define addqx_rr(XG, XS)                                                    \
        addqx3rr(W(XG), W(XG), W(XS))

#define addqx_ld(XG, MS, DS)                                                \
        addqx3ld(W(XG), W(XG), W(MS), W(DS))

#define addqx3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 1) EMITB(0xD4)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 1) EMITB(0xD4)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define addqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 1) EMITB(0xD4)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 1) EMITB(0xD4)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* sub (G = G - S), (D = S - T) if (#D != #T) */

#define subqx_rr(XG, XS)                                                    \
        subqx3rr(W(XG), W(XG), W(XS))

#define subqx_ld(XG, MS, DS)                                                \
        subqx3ld(W(XG), W(XG), W(MS), W(DS))

#define subqx3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 1) EMITB(0xFB)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 1) EMITB(0xFB)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define subqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 1) EMITB(0xFB)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 1) EMITB(0xFB)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* mul (G = G * S), (D = S * T) if (#D != #T) */

#if (RT_AWEX2 < 2)

#define mulqx_rr(XG, XS)                                                    \
        mulqx3rr(W(XG), W(XG), W(XS))

#define mulqx_ld(XG, MS, DS)                                                \
        mulqx3ld(W(XG), W(XG), W(MS), W(DS))

#define mulqx3rr(XD, XS, XT)                                                \
        movqx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        movqx_st(W(XT), Mebp, inf_SCR02(0))                                 \
        mulqx_xx()                                                          \
        movqx_ld(W(XD), Mebp, inf_SCR01(0))

#define mulqx3ld(XD, XS, MT, DT)                                            \
        movqx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        movqx_ld(W(XD), W(MT), W(DT))                                       \
        movqx_st(W(XD), Mebp, inf_SCR02(0))                                 \
        mulqx_xx()                                                          \
        movqx_ld(W(XD), Mebp, inf_SCR01(0))

#define mulqx_xx() /* not portable, do not use outside */                   \
        stack_st(Recx)                                                      \
        movzx_ld(Recx,  Mebp, inf_SCR01(0x00))                              \
        mulzx_ld(Recx,  Mebp, inf_SCR02(0x00))                              \
        movzx_st(Recx,  Mebp, inf_SCR01(0x00))                              \
        movzx_ld(Recx,  Mebp, inf_SCR01(0x08))                              \
        mulzx_ld(Recx,  Mebp, inf_SCR02(0x08))                              \
        movzx_st(Recx,  Mebp, inf_SCR01(0x08))                              \
        movzx_ld(Recx,  Mebp, inf_SCR01(0x10))                              \
        mulzx_ld(Recx,  Mebp, inf_SCR02(0x10))                              \
        movzx_st(Recx,  Mebp, inf_SCR01(0x10))                              \
        movzx_ld(Recx,  Mebp, inf_SCR01(0x18))                              \
        mulzx_ld(Recx,  Mebp, inf_SCR02(0x18))                              \
        movzx_st(Recx,  Mebp, inf_SCR01(0x18))                              \
        movzx_ld(Recx,  Mebp, inf_SCR01(0x20))                              \
        mulzx_ld(Recx,  Mebp, inf_SCR02(0x20))                              \
        movzx_st(Recx,  Mebp, inf_SCR01(0x20))                              \
        movzx_ld(Recx,  Mebp, inf_SCR01(0x28))                              \
        mulzx_ld(Recx,  Mebp, inf_SCR02(0x28))                              \
        movzx_st(Recx,  Mebp, inf_SCR01(0x28))                              \
        movzx_ld(Recx,  Mebp, inf_SCR01(0x30))                              \
        mulzx_ld(Recx,  Mebp, inf_SCR02(0x30))                              \
        movzx_st(Recx,  Mebp, inf_SCR01(0x30))                              \
        movzx_ld(Recx,  Mebp, inf_SCR01(0x38))                              \
        mulzx_ld(Recx,  Mebp, inf_SCR02(0x38))                              \
        movzx_st(Recx,  Mebp, inf_SCR01(0x38))                              \
        movzx_ld(Recx,  Mebp, inf_SCR01(0x40))                              \
        mulzx_ld(Recx,  Mebp, inf_SCR02(0x40))                              \
        movzx_st(Recx,  Mebp, inf_SCR01(0x40))                              \
        movzx_ld(Recx,  Mebp, inf_SCR01(0x48))                              \
        mulzx_ld(Recx,  Mebp, inf_SCR02(0x48))                              \
        movzx_st(Recx,  Mebp, inf_SCR01(0x48))                              \
        movzx_ld(Recx,  Mebp, inf_SCR01(0x50))                              \
        mulzx_ld(Recx,  Mebp, inf_SCR02(0x50))                              \
        movzx_st(Recx,  Mebp, inf_SCR01(0x50))                              \
        movzx_ld(Recx,  Mebp, inf_SCR01(0x58))                              \
        mulzx_ld(Recx,  Mebp, inf_SCR02(0x58))                              \
        movzx_st(Recx,  Mebp, inf_SCR01(0x58))                              \
        movzx_ld(Recx,  Mebp, inf_SCR01(0x60))                              \
        mulzx_ld(Recx,  Mebp, inf_SCR02(0x60))                              \
        movzx_st(Recx,  Mebp, inf_SCR01(0x60))                              \
        movzx_ld(Recx,  Mebp, inf_SCR01(0x68))                              \
        mulzx_ld(Recx,  Mebp, inf_SCR02(0x68))                              \
        movzx_st(Recx,  Mebp, inf_SCR01(0x68))                              \
        movzx_ld(Recx,  Mebp, inf_SCR01(0x70))                              \
        mulzx_ld(Recx,  Mebp, inf_SCR02(0x70))                              \
        movzx_st(Recx,  Mebp, inf_SCR01(0x70))                              \
        movzx_ld(Recx,  Mebp, inf_SCR01(0x78))                              \
        mulzx_ld(Recx,  Mebp, inf_SCR02(0x78))                              \
        movzx_st(Recx,  Mebp, inf_SCR01(0x78))                              \
        stack_ld(Recx)

#else /* RT_AWEX2 >= 2 */

#define mulqx_rr(XG, XS)                                                    \
        mulqx3rr(W(XG), W(XG), W(XS))

#define mulqx_ld(XG, MS, DS)                                                \
        mulqx3ld(W(XG), W(XG), W(MS), W(DS))

#define mulqx3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 2) EMITB(0x40)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 2) EMITB(0x40)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define mulqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 2) EMITB(0x40)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 2) EMITB(0x40)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

#endif /* RT_AWEX2 >= 2 */

        /* div, rem are defined in rtbase.h
         * under "COMMON SIMD INSTRUCTIONS" section */

/* shl (G = G << S), (D = S << T) if (#D != #T) - plain, unsigned
 * for maximum compatibility: shift count must be modulo elem-size */

#define shlqx_ri(XG, IS)                                                    \
        shlqx3ri(W(XG), W(XG), W(IS))

#define shlqx_ld(XG, MS, DS) /* loads SIMD, uses first elem, rest zeroed */ \
        shlqx3ld(W(XG), W(XG), W(MS), W(DS))

#define shlqx3ri(XD, XS, IT)                                                \
        EVW(0,       RXB(XS), REN(XD), K, 1, 1) EMITB(0x73)                 \
        MRM(0x06,    MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(VAL(IT)))                               \
        EVW(0,       RMB(XS), REM(XD), K, 1, 1) EMITB(0x73)                 \
        MRM(0x06,    MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(VAL(IT)))

#define shlqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 1) EMITB(0xF3)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 1) EMITB(0xF3)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)

/* shr (G = G >> S), (D = S >> T) if (#D != #T) - plain, unsigned
 * for maximum compatibility: shift count must be modulo elem-size */

#define shrqx_ri(XG, IS)                                                    \
        shrqx3ri(W(XG), W(XG), W(IS))

#define shrqx_ld(XG, MS, DS) /* loads SIMD, uses first elem, rest zeroed */ \
        shrqx3ld(W(XG), W(XG), W(MS), W(DS))

#define shrqx3ri(XD, XS, IT)                                                \
        EVW(0,       RXB(XS), REN(XD), K, 1, 1) EMITB(0x73)                 \
        MRM(0x02,    MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(VAL(IT)))                               \
        EVW(0,       RMB(XS), REM(XD), K, 1, 1) EMITB(0x73)                 \
        MRM(0x02,    MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(VAL(IT)))

#define shrqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 1) EMITB(0xD3)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 1) EMITB(0xD3)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)

/* shr (G = G >> S), (D = S >> T) if (#D != #T) - plain, signed
 * for maximum compatibility: shift count must be modulo elem-size */

#define shrqn_ri(XG, IS)                                                    \
        shrqn3ri(W(XG), W(XG), W(IS))

#define shrqn_ld(XG, MS, DS) /* loads SIMD, uses first elem, rest zeroed */ \
        shrqn3ld(W(XG), W(XG), W(MS), W(DS))

#define shrqn3ri(XD, XS, IT)                                                \
        EVW(0,       RXB(XS), REN(XD), K, 1, 1) EMITB(0x72)                 \
        MRM(0x04,    MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(VAL(IT)))                               \
        EVW(0,       RMB(XS), REM(XD), K, 1, 1) EMITB(0x72)                 \
        MRM(0x04,    MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(VAL(IT)))

#define shrqn3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 1) EMITB(0xE2)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 1) EMITB(0xE2)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)

/* svl (G = G << S), (D = S << T) if (#D != #T) - variable, unsigned
 * for maximum compatibility: shift count must be modulo elem-size */

#define svlqx_rr(XG, XS)     /* variable shift with per-elem count */       \
        svlqx3rr(W(XG), W(XG), W(XS))

#define svlqx_ld(XG, MS, DS) /* variable shift with per-elem count */       \
        svlqx3ld(W(XG), W(XG), W(MS), W(DS))

#define svlqx3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 2) EMITB(0x47)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 2) EMITB(0x47)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define svlqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 2) EMITB(0x47)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 2) EMITB(0x47)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* svr (G = G >> S), (D = S >> T) if (#D != #T) - variable, unsigned
 * for maximum compatibility: shift count must be modulo elem-size */

#define svrqx_rr(XG, XS)     /* variable shift with per-elem count */       \
        svrqx3rr(W(XG), W(XG), W(XS))

#define svrqx_ld(XG, MS, DS) /* variable shift with per-elem count */       \
        svrqx3ld(W(XG), W(XG), W(MS), W(DS))

#define svrqx3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 2) EMITB(0x45)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 2) EMITB(0x45)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define svrqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 2) EMITB(0x45)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 2) EMITB(0x45)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* svr (G = G >> S), (D = S >> T) if (#D != #T) - variable, signed
 * for maximum compatibility: shift count must be modulo elem-size */

#define svrqn_rr(XG, XS)     /* variable shift with per-elem count */       \
        svrqn3rr(W(XG), W(XG), W(XS))

#define svrqn_ld(XG, MS, DS) /* variable shift with per-elem count */       \
        svrqn3ld(W(XG), W(XG), W(MS), W(DS))

#define svrqn3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 2) EMITB(0x46)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 2) EMITB(0x46)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define svrqn3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 2) EMITB(0x46)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 2) EMITB(0x46)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/****************   packed double-precision integer compare   *****************/

/* min (G = G < S ? G : S), (D = S < T ? S : T) if (#D != #T), unsigned */

#define minqx_rr(XG, XS)                                                    \
        minqx3rr(W(XG), W(XG), W(XS))

#define minqx_ld(XG, MS, DS)                                                \
        minqx3ld(W(XG), W(XG), W(MS), W(DS))

#define minqx3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 2) EMITB(0x3B)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 2) EMITB(0x3B)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define minqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 2) EMITB(0x3B)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 2) EMITB(0x3B)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* min (G = G < S ? G : S), (D = S < T ? S : T) if (#D != #T), signed */

#define minqn_rr(XG, XS)                                                    \
        minqn3rr(W(XG), W(XG), W(XS))

#define minqn_ld(XG, MS, DS)                                                \
        minqn3ld(W(XG), W(XG), W(MS), W(DS))

#define minqn3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 2) EMITB(0x39)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 2) EMITB(0x39)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define minqn3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 2) EMITB(0x39)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 2) EMITB(0x39)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* max (G = G > S ? G : S), (D = S > T ? S : T) if (#D != #T), unsigned */

#define maxqx_rr(XG, XS)                                                    \
        maxqx3rr(W(XG), W(XG), W(XS))

#define maxqx_ld(XG, MS, DS)                                                \
        maxqx3ld(W(XG), W(XG), W(MS), W(DS))

#define maxqx3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 2) EMITB(0x3F)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 2) EMITB(0x3F)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define maxqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 2) EMITB(0x3F)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 2) EMITB(0x3F)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* max (G = G > S ? G : S), (D = S > T ? S : T) if (#D != #T), signed */

#define maxqn_rr(XG, XS)                                                    \
        maxqn3rr(W(XG), W(XG), W(XS))

#define maxqn_ld(XG, MS, DS)                                                \
        maxqn3ld(W(XG), W(XG), W(MS), W(DS))

#define maxqn3rr(XD, XS, XT)                                                \
        EVW(RXB(XD), RXB(XT), REN(XS), K, 1, 2) EMITB(0x3D)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EVW(RMB(XD), RMB(XT), REM(XS), K, 1, 2) EMITB(0x3D)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define maxqn3ld(XD, XS, MT, DT)                                            \
    ADR EVW(RXB(XD), RXB(MT), REN(XS), K, 1, 2) EMITB(0x3D)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EVW(RMB(XD), RXB(MT), REM(XS), K, 1, 2) EMITB(0x3D)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* ceq (G = G == S ? -1 : 0), (D = S == T ? -1 : 0) if (#D != #T) */

#define ceqqx_rr(XG, XS)                                                    \
        ceqqx3rr(W(XG), W(XG), W(XS))

#define ceqqx_ld(XG, MS, DS)                                                \
        ceqqx3ld(W(XG), W(XG), W(MS), W(DS))

#define ceqqx3rr(XD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))                                  \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))                                  \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

#define ceqqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x00))                           \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x00))                           \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

/* cne (G = G != S ? -1 : 0), (D = S != T ? -1 : 0) if (#D != #T) */

#define cneqx_rr(XG, XS)                                                    \
        cneqx3rr(W(XG), W(XG), W(XS))

#define cneqx_ld(XG, MS, DS)                                                \
        cneqx3ld(W(XG), W(XG), W(MS), W(DS))

#define cneqx3rr(XD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))                                  \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))                                  \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

#define cneqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x04))                           \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x04))                           \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

/* clt (G = G < S ? -1 : 0), (D = S < T ? -1 : 0) if (#D != #T), unsigned */

#define cltqx_rr(XG, XS)                                                    \
        cltqx3rr(W(XG), W(XG), W(XS))

#define cltqx_ld(XG, MS, DS)                                                \
        cltqx3ld(W(XG), W(XG), W(MS), W(DS))

#define cltqx3rr(XD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

#define cltqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x01))                           \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x01))                           \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

/* clt (G = G < S ? -1 : 0), (D = S < T ? -1 : 0) if (#D != #T), signed */

#define cltqn_rr(XG, XS)                                                    \
        cltqn3rr(W(XG), W(XG), W(XS))

#define cltqn_ld(XG, MS, DS)                                                \
        cltqn3ld(W(XG), W(XG), W(MS), W(DS))

#define cltqn3rr(XD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

#define cltqn3ld(XD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x01))                           \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x01))                           \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

/* cle (G = G <= S ? -1 : 0), (D = S <= T ? -1 : 0) if (#D != #T), unsigned */

#define cleqx_rr(XG, XS)                                                    \
        cleqx3rr(W(XG), W(XG), W(XS))

#define cleqx_ld(XG, MS, DS)                                                \
        cleqx3ld(W(XG), W(XG), W(MS), W(DS))

#define cleqx3rr(XD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

#define cleqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x02))                           \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x02))                           \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

/* cle (G = G <= S ? -1 : 0), (D = S <= T ? -1 : 0) if (#D != #T), signed */

#define cleqn_rr(XG, XS)                                                    \
        cleqn3rr(W(XG), W(XG), W(XS))

#define cleqn_ld(XG, MS, DS)                                                \
        cleqn3ld(W(XG), W(XG), W(MS), W(DS))

#define cleqn3rr(XD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

#define cleqn3ld(XD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x02))                           \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x02))                           \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

/* cgt (G = G > S ? -1 : 0), (D = S > T ? -1 : 0) if (#D != #T), unsigned */

#define cgtqx_rr(XG, XS)                                                    \
        cgtqx3rr(W(XG), W(XG), W(XS))

#define cgtqx_ld(XG, MS, DS)                                                \
        cgtqx3ld(W(XG), W(XG), W(MS), W(DS))

#define cgtqx3rr(XD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))                                  \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))                                  \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

#define cgtqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x06))                           \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x06))                           \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

/* cgt (G = G > S ? -1 : 0), (D = S > T ? -1 : 0) if (#D != #T), signed */

#define cgtqn_rr(XG, XS)                                                    \
        cgtqn3rr(W(XG), W(XG), W(XS))

#define cgtqn_ld(XG, MS, DS)                                                \
        cgtqn3ld(W(XG), W(XG), W(MS), W(DS))

#define cgtqn3rr(XD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))                                  \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))                                  \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

#define cgtqn3ld(XD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x06))                           \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x06))                           \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

/* cge (G = G >= S ? -1 : 0), (D = S >= T ? -1 : 0) if (#D != #T), unsigned */

#define cgeqx_rr(XG, XS)                                                    \
        cgeqx3rr(W(XG), W(XG), W(XS))

#define cgeqx_ld(XG, MS, DS)                                                \
        cgeqx3ld(W(XG), W(XG), W(MS), W(DS))

#define cgeqx3rr(XD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))                                  \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))                                  \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

#define cgeqx3ld(XD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x05))                           \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x1E)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x05))                           \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

/* cge (G = G >= S ? -1 : 0), (D = S >= T ? -1 : 0) if (#D != #T), signed */

#define cgeqn_rr(XG, XS)                                                    \
        cgeqn3rr(W(XG), W(XG), W(XS))

#define cgeqn_ld(XG, MS, DS)                                                \
        cgeqn3ld(W(XG), W(XG), W(MS), W(DS))

#define cgeqn3rr(XD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))                                  \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))                                  \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

#define cgeqn3ld(XD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x05))                           \
        mz1qx_ld(W(XD), Mebp, inf_GPC07)                                    \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x1F)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x05))                           \
        mz1qx_ld(X(XD), Mebp, inf_GPC07)

/******************************************************************************/
/********************************   INTERNAL   ********************************/
/******************************************************************************/

#endif /* RT_AWEX2 */

#endif /* RT_SIMD_CODE */

#endif /* RT_RTARCH_X64_512X2V2_H */

/******************************************************************************/
/******************************************************************************/
/******************************************************************************/
