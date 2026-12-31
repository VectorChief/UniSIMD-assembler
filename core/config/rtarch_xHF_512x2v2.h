/******************************************************************************/
/* Copyright (c) 2013-2026 VectorChief (at github, bitbucket, sourceforge)    */
/* Distributed under the MIT software license, see the accompanying           */
/* file COPYING or http://www.opensource.org/licenses/mit-license.php         */
/******************************************************************************/

#ifndef RT_RTARCH_XHF_512X2V2_H
#define RT_RTARCH_XHF_512X2V2_H

/******************************************************************************/
/*********************************   LEGEND   *********************************/
/******************************************************************************/

/*
 * rtarch_xHF_512x2v2.h: Implementation of x86_64 AVX512F/fp16 paired ops.
 *
 * This file is a part of the unified SIMD assembler framework (rtarch.h)
 * and contains architecture-specific extensions
 * outside of the common assembler core.
 *
 * Recommended naming scheme for instructions:
 *
 * cmdm*_rx - applies [cmd] to var-len packed SIMD: [r]egister (one operand)
 * cmdm*_rr - applies [cmd] to var-len packed SIMD: [r]egister from [r]egister
 *
 * cmdm*_rm - applies [cmd] to var-len packed SIMD: [r]egister from [m]emory
 * cmdm*_ld - applies [cmd] to var-len packed SIMD: as above (friendly alias)
 *
 * cmdg*_** - applies [cmd] to 16-bit elements SIMD args, packed-128-bit
 * cmdgb_** - applies [cmd] to u-char elements SIMD args, packed-128-bit
 * cmdgc_** - applies [cmd] to s-char elements SIMD args, packed-128-bit
 *
 * cmda*_** - applies [cmd] to 16-bit elements SIMD args, packed-256-bit
 * cmdab_** - applies [cmd] to u-char elements SIMD args, packed-256-bit
 * cmdac_** - applies [cmd] to s-char elements SIMD args, packed-256-bit
 *
 * cmdn*_** - applies [cmd] to 16-bit elements ELEM args, scalar-fp-only
 * cmdh*_** - applies [cmd] to 16-bit elements BASE args, BASE-regs-only
 * cmdb*_** - applies [cmd] to  8-bit elements BASE args, BASE-regs-only
 *
 * cmd*x_** - applies [cmd] to SIMD/BASE unsigned integer args, [x] - default
 * cmd*n_** - applies [cmd] to SIMD/BASE   signed integer args, [n] - negatable
 * cmd*s_** - applies [cmd] to SIMD/ELEM floating point   args, [s] - scalable
 *
 * The cmdm*_** (rtconf.h) instructions are intended for SPMD programming model
 * and simultaneously support 16/8-bit data elements (int, fp16 on ARM and x86).
 * In this model data paths are fixed-width, BASE and SIMD data elements are
 * width-compatible, code path divergence is handled via mkj**_** pseudo-ops.
 * Matching 16/8-bit BASE subsets cmdh* / cmdb* are defined in rtarch_*HB.h.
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

#if (RT_AWEX2 == 2)

/******************************************************************************/
/********************************   EXTERNAL   ********************************/
/******************************************************************************/

/* fidelity engine - predicated scalable half-sized (16-bit) subsets below */

/* preliminary implementation of predicated targets: ARM-SVE and AVX-512 only
 * for regular (unpredicated) cross-compatible SIMD refer to the next section
 * use RT_RX flag defined in rtbase.h for predicated SIMD in app code-base */

/* predicates defined in 32-bit headers, SIMD registers in *32_128 headers */

/* mov (D = S) */

#define movmk_rr(PD, PS)                                                    \
        VEW(0,             0,    0x00, 0, 1, 1) EMITB(0x90)                 \
        MRM(REG(PD),    0x03, REG(PS))                                      \
        VEW(0,             0,    0x00, 0, 1, 1) EMITB(0x90)                 \
        MRM(REP(PD),    0x03, REP(PS))

#define trumk_rx(PD) /* set to ones */                                      \
        xormk_rr(W(PD), W(PD))                                              \
        notmk_rr(W(PD), W(PD))

#define flsmk_rx(PD) /* set to zero */                                      \
        xormk_rr(W(PD), W(PD))

/* and (G = G & S), (D = S & T) */

#define andmk_rr(PG, PS)                                                    \
        andmk3rr(W(PG), W(PG), W(PS))

#define andmk3rr(PD, PS, PT)                                                \
        VEW(0,             0, REG(PS), 1, 1, 1) EMITB(0x41)                 \
        MRM(REG(PD),    0x03, REG(PT))                                      \
        VEW(0,             0, REP(PS), 1, 1, 1) EMITB(0x41)                 \
        MRM(REP(PD),    0x03, REP(PT))

/* orr (G = G | S), (D = S | T) */

#define orrmk_rr(PG, PS)                                                    \
        orrmk3rr(W(PG), W(PG), W(PS))

#define orrmk3rr(PD, PS, PT)                                                \
        VEW(0,             0, REG(PS), 1, 1, 1) EMITB(0x45)                 \
        MRM(REG(PD),    0x03, REG(PT))                                      \
        VEW(0,             0, REP(PS), 1, 1, 1) EMITB(0x45)                 \
        MRM(REP(PD),    0x03, REP(PT))

/* xor (G = G ^ S), (D = S ^ T) */

#define xormk_rr(PG, PS)                                                    \
        xormk3rr(W(PG), W(PG), W(PS))

#define xormk3rr(PD, PS, PT)                                                \
        VEW(0,             0, REG(PS), 1, 1, 1) EMITB(0x47)                 \
        MRM(REG(PD),    0x03, REG(PT))                                      \
        VEW(0,             0, REP(PS), 1, 1, 1) EMITB(0x47)                 \
        MRM(REP(PD),    0x03, REP(PT))

/* not (G = ~G), (D = ~S) */

#define notmk_rx(PG)                                                        \
        notmk_rr(W(PG), W(PG))

#define notmk_rr(PD, PS)                                                    \
        VEW(0,             0,    0x00, 0, 1, 1) EMITB(0x44)                 \
        MRM(REG(PD),    0x03, REG(PS))                                      \
        VEW(0,             0,    0x00, 0, 1, 1) EMITB(0x44)                 \
        MRM(REP(PD),    0x03, REP(PS))

/* and (G = G & S), (D = S & T) if (#D != #T) */

#define andmsMrr(XG, PS, XS)     /* merging-masking only */                 \
        andmxMrr(W(XG), W(PS), W(XS))

#define andmsMld(XG, PS, MS, DS) /* merging-masking only */                 \
        andmxMld(W(XG), W(PS), W(MS), W(DS))

#define andmsPrr(XG, PS, XS)                                                \
        andmxPrr(W(XG), W(PS), W(XS))

#define andmsPld(XG, PS, MS, DS)                                            \
        andmxPld(W(XG), W(PS), W(MS), W(DS))

#define andms4rr(XD, PS, XS, XT)                                            \
        andmx4rr(W(XD), W(PS), W(XS), W(XT))

#define andms4ld(XD, PS, XS, MT, DT)                                        \
        andmx4ld(W(XD), W(PS), W(XS), W(MT), W(DT))

/* orr (G = G | S), (D = S | T) if (#D != #T) */

#define orrmsMrr(XG, PS, XS)     /* merging-masking only */                 \
        orrmxMrr(W(XG), W(PS), W(XS))

#define orrmsMld(XG, PS, MS, DS) /* merging-masking only */                 \
        orrmxMld(W(XG), W(PS), W(MS), W(DS))

#define orrmsPrr(XG, PS, XS)                                                \
        orrmxPrr(W(XG), W(PS), W(XS))

#define orrmsPld(XG, PS, MS, DS)                                            \
        orrmxPld(W(XG), W(PS), W(MS), W(DS))

#define orrms4rr(XD, PS, XS, XT)                                            \
        orrmx4rr(W(XD), W(PS), W(XS), W(XT))

#define orrms4ld(XD, PS, XS, MT, DT)                                        \
        orrmx4ld(W(XD), W(PS), W(XS), W(MT), W(DT))

/* xor (G = G ^ S), (D = S ^ T) if (#D != #T) */

#define xormsMrr(XG, PS, XS)     /* merging-masking only */                 \
        xormxMrr(W(XG), W(PS), W(XS))

#define xormsMld(XG, PS, MS, DS) /* merging-masking only */                 \
        xormxMld(W(XG), W(PS), W(MS), W(DS))

#define xormsPrr(XG, PS, XS)                                                \
        xormxPrr(W(XG), W(PS), W(XS))

#define xormsPld(XG, PS, MS, DS)                                            \
        xormxPld(W(XG), W(PS), W(MS), W(DS))

#define xorms4rr(XD, PS, XS, XT)                                            \
        xormx4rr(W(XD), W(PS), W(XS), W(XT))

#define xorms4ld(XD, PS, XS, MT, DT)                                        \
        xormx4ld(W(XD), W(PS), W(XS), W(MT), W(DT))

/* not (G = ~G), (D = ~S) */

#define notmsMrx(XG, PS)         /* merging-masking only */                 \
        notmxMrx(W(XG), W(PS))

#define notmsMrr(XD, PS, XS)     /* merging-masking only */                 \
        notmxMrr(W(XD), W(PS), W(XS))

#define notmsPrx(XG, PS)                                                    \
        notmxPrx(W(XG), W(PS))

#define notmsPrr(XD, PS, XS)                                                \
        notmxPrr(W(XD), W(PS), W(XS))

/* add (G = G + S), (D = S + T) if (#D != #T) */

#define addmsMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMX(REG(PS), 0,       RXB(XG), RXB(XS), REN(XG), K,0,1) EMITB(0x58) \
        MRM(REG(XG), MOD(XS), REG(XS))                                      \
        EMX(REP(PS), 0,       RMB(XG), RMB(XS), REM(XG), K,0,1) EMITB(0x58) \
        MRM(REG(XG), MOD(XS), REG(XS))

#define addmsMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EMX(REG(PS), 0,       RXB(XG), RXB(MS), REN(XG), K,0,1) EMITB(0x58) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EMX(REP(PS), 0,       RMB(XG), RXB(MS), REM(XG), K,0,1) EMITB(0x58) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define addmsPrr(XG, PS, XS)                                                \
        addms4rr(W(XG), W(PS), W(XG), W(XS))

#define addmsPld(XG, PS, MS, DS)                                            \
        addms4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define addms4rr(XD, PS, XS, XT)                                            \
        EMX(REG(PS), MOD(PS), RXB(XD), RXB(XT), REN(XS), K,0,1) EMITB(0x58) \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EMX(REP(PS), MOD(PS), RMB(XD), RMB(XT), REM(XS), K,0,1) EMITB(0x58) \
        MRM(REG(XD), MOD(XT), REG(XT))

#define addms4ld(XD, PS, XS, MT, DT)                                        \
    ADR EMX(REG(PS), MOD(PS), RXB(XD), RXB(MT), REN(XS), K,0,1) EMITB(0x58) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EMX(REP(PS), MOD(PS), RMB(XD), RXB(MT), REM(XS), K,0,1) EMITB(0x58) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* sub (G = G - S), (D = S - T) if (#D != #T) */

#define submsMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMX(REG(PS), 0,       RXB(XG), RXB(XS), REN(XG), K,0,1) EMITB(0x5C) \
        MRM(REG(XG), MOD(XS), REG(XS))                                      \
        EMX(REP(PS), 0,       RMB(XG), RMB(XS), REM(XG), K,0,1) EMITB(0x5C) \
        MRM(REG(XG), MOD(XS), REG(XS))

#define submsMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EMX(REG(PS), 0,       RXB(XG), RXB(MS), REN(XG), K,0,1) EMITB(0x5C) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EMX(REP(PS), 0,       RMB(XG), RXB(MS), REM(XG), K,0,1) EMITB(0x5C) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define submsPrr(XG, PS, XS)                                                \
        subms4rr(W(XG), W(PS), W(XG), W(XS))

#define submsPld(XG, PS, MS, DS)                                            \
        subms4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define subms4rr(XD, PS, XS, XT)                                            \
        EMX(REG(PS), MOD(PS), RXB(XD), RXB(XT), REN(XS), K,0,1) EMITB(0x5C) \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EMX(REP(PS), MOD(PS), RMB(XD), RMB(XT), REM(XS), K,0,1) EMITB(0x5C) \
        MRM(REG(XD), MOD(XT), REG(XT))

#define subms4ld(XD, PS, XS, MT, DT)                                        \
    ADR EMX(REG(PS), MOD(PS), RXB(XD), RXB(MT), REN(XS), K,0,1) EMITB(0x5C) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EMX(REP(PS), MOD(PS), RMB(XD), RXB(MT), REM(XS), K,0,1) EMITB(0x5C) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* sbr (G = S - G), (D = T - S) if (#D != #T) */

#define sbrmsMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMX(REG(PS), 0,       RXB(XG), RXB(XG), REN(XS), K,0,1) EMITB(0x5C) \
        MRM(REG(XG), MOD(XG), REG(XG))                                      \
        EMX(REP(PS), 0,       RMB(XG), RMB(XG), REM(XS), K,0,1) EMITB(0x5C) \
        MRM(REG(XG), MOD(XG), REG(XG))

#define sbrmsMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EVX(3,       RXB(MS),    0x00, K, 0, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
        EMX(REG(PS), 0,       RXB(XG), RXB(XG),    0x1E, K,0,1) EMITB(0x5C) \
        MRM(REG(XG), MOD(XG), REG(XG))                                      \
    ADR EVX(3,       RXB(MS),    0x00, K, 0, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)                                 \
        EMX(REP(PS), 0,       RMB(XG), RMB(XG),    0x1E, K,0,1) EMITB(0x5C) \
        MRM(REG(XG), MOD(XG), REG(XG))

#define sbrmsPrr(XG, PS, XS)                                                \
        sbrms4rr(W(XG), W(PS), W(XG), W(XS))

#define sbrmsPld(XG, PS, MS, DS)                                            \
        sbrms4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define sbrms4rr(XD, PS, XS, XT)                                            \
        EMX(REG(PS), MOD(PS), RXB(XD), RXB(XS), REN(XT), K,0,1) EMITB(0x5C) \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EMX(REP(PS), MOD(PS), RMB(XD), RMB(XS), REM(XT), K,0,1) EMITB(0x5C) \
        MRM(REG(XD), MOD(XS), REG(XS))

#define sbrms4ld(XD, PS, XS, MT, DT)                                        \
    ADR EVX(3,       RXB(MT),    0x00, K, 0, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
        EMX(REG(PS), MOD(PS), RXB(XD), RXB(XS),    0x1E, K,0,1) EMITB(0x5C) \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
    ADR EVX(3,       RXB(MT),    0x00, K, 0, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)                                 \
        EMX(REP(PS), MOD(PS), RMB(XD), RMB(XS),    0x1E, K,0,1) EMITB(0x5C) \
        MRM(REG(XD), MOD(XS), REG(XS))

#define sbrms_rr(XG, XS)                                                    \
        sbrms3rr(W(XG), W(XG), W(XS))

#define sbrms_ld(XG, MS, DS)                                                \
        sbrms3ld(W(XG), W(XG), W(MS), W(DS))

#define sbrms3rr(XD, XS, XT)                                                \
        EFX(RXB(XD), RXB(XS), REN(XT), K, 0, 1) EMITB(0x5C)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EFX(RMB(XD), RMB(XS), REM(XT), K, 0, 1) EMITB(0x5C)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define sbrms3ld(XD, XS, MT, DT)                                            \
    ADR EVX(3,       RXB(MT),    0x00, K, 0, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
        EFX(RXB(XD), RXB(XS),    0x1E, K, 0, 1) EMITB(0x5C)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
    ADR EVX(3,       RXB(MT),    0x00, K, 0, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)                                 \
        EFX(RMB(XD), RMB(XS),    0x1E, K, 0, 1) EMITB(0x5C)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

/* mul (G = G * S), (D = S * T) if (#D != #T) */

#define mulmsMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMX(REG(PS), 0,       RXB(XG), RXB(XS), REN(XG), K,0,1) EMITB(0x59) \
        MRM(REG(XG), MOD(XS), REG(XS))                                      \
        EMX(REP(PS), 0,       RMB(XG), RMB(XS), REM(XG), K,0,1) EMITB(0x59) \
        MRM(REG(XG), MOD(XS), REG(XS))

#define mulmsMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EMX(REG(PS), 0,       RXB(XG), RXB(MS), REN(XG), K,0,1) EMITB(0x59) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EMX(REP(PS), 0,       RMB(XG), RXB(MS), REM(XG), K,0,1) EMITB(0x59) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define mulmsPrr(XG, PS, XS)                                                \
        mulms4rr(W(XG), W(PS), W(XG), W(XS))

#define mulmsPld(XG, PS, MS, DS)                                            \
        mulms4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define mulms4rr(XD, PS, XS, XT)                                            \
        EMX(REG(PS), MOD(PS), RXB(XD), RXB(XT), REN(XS), K,0,1) EMITB(0x59) \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EMX(REP(PS), MOD(PS), RMB(XD), RMB(XT), REM(XS), K,0,1) EMITB(0x59) \
        MRM(REG(XD), MOD(XT), REG(XT))

#define mulms4ld(XD, PS, XS, MT, DT)                                        \
    ADR EMX(REG(PS), MOD(PS), RXB(XD), RXB(MT), REN(XS), K,0,1) EMITB(0x59) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EMX(REP(PS), MOD(PS), RMB(XD), RXB(MT), REM(XS), K,0,1) EMITB(0x59) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* div (G = G / S), (D = S / T) if (#D != #T) */

#define divmsMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMX(REG(PS), 0,       RXB(XG), RXB(XS), REN(XG), K,0,1) EMITB(0x5E) \
        MRM(REG(XG), MOD(XS), REG(XS))                                      \
        EMX(REP(PS), 0,       RMB(XG), RMB(XS), REM(XG), K,0,1) EMITB(0x5E) \
        MRM(REG(XG), MOD(XS), REG(XS))

#define divmsMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EMX(REG(PS), 0,       RXB(XG), RXB(MS), REN(XG), K,0,1) EMITB(0x5E) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EMX(REP(PS), 0,       RMB(XG), RXB(MS), REM(XG), K,0,1) EMITB(0x5E) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define divmsPrr(XG, PS, XS)                                                \
        divms4rr(W(XG), W(PS), W(XG), W(XS))

#define divmsPld(XG, PS, MS, DS)                                            \
        divms4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define divms4rr(XD, PS, XS, XT)                                            \
        EMX(REG(PS), MOD(PS), RXB(XD), RXB(XT), REN(XS), K,0,1) EMITB(0x5E) \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EMX(REP(PS), MOD(PS), RMB(XD), RMB(XT), REM(XS), K,0,1) EMITB(0x5E) \
        MRM(REG(XD), MOD(XT), REG(XT))

#define divms4ld(XD, PS, XS, MT, DT)                                        \
    ADR EMX(REG(PS), MOD(PS), RXB(XD), RXB(MT), REN(XS), K,0,1) EMITB(0x5E) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EMX(REP(PS), MOD(PS), RMB(XD), RXB(MT), REM(XS), K,0,1) EMITB(0x5E) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* dvr (G = S / G), (D = T / S) if (#D != #T) */

#define dvrmsMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMX(REG(PS), 0,       RXB(XG), RXB(XG), REN(XS), K,0,1) EMITB(0x5E) \
        MRM(REG(XG), MOD(XG), REG(XG))                                      \
        EMX(REP(PS), 0,       RMB(XG), RMB(XG), REM(XS), K,0,1) EMITB(0x5E) \
        MRM(REG(XG), MOD(XG), REG(XG))

#define dvrmsMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EVX(3,       RXB(MS),    0x00, K, 0, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
        EMX(REG(PS), 0,       RXB(XG), RXB(XG),    0x1E, K,0,1) EMITB(0x5E) \
        MRM(REG(XG), MOD(XG), REG(XG))                                      \
    ADR EVX(3,       RXB(MS),    0x00, K, 0, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)                                 \
        EMX(REP(PS), 0,       RMB(XG), RMB(XG),    0x1E, K,0,1) EMITB(0x5E) \
        MRM(REG(XG), MOD(XG), REG(XG))

#define dvrmsPrr(XG, PS, XS)                                                \
        dvrms4rr(W(XG), W(PS), W(XG), W(XS))

#define dvrmsPld(XG, PS, MS, DS)                                            \
        dvrms4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define dvrms4rr(XD, PS, XS, XT)                                            \
        EMX(REG(PS), MOD(PS), RXB(XD), RXB(XS), REN(XT), K,0,1) EMITB(0x5E) \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EMX(REP(PS), MOD(PS), RMB(XD), RMB(XS), REM(XT), K,0,1) EMITB(0x5E) \
        MRM(REG(XD), MOD(XS), REG(XS))

#define dvrms4ld(XD, PS, XS, MT, DT)                                        \
    ADR EVX(3,       RXB(MT),    0x00, K, 0, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
        EMX(REG(PS), MOD(PS), RXB(XD), RXB(XS),    0x1E, K,0,1) EMITB(0x5E) \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
    ADR EVX(3,       RXB(MT),    0x00, K, 0, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)                                 \
        EMX(REP(PS), MOD(PS), RMB(XD), RMB(XS),    0x1E, K,0,1) EMITB(0x5E) \
        MRM(REG(XD), MOD(XS), REG(XS))

#define dvrms_rr(XG, XS)                                                    \
        dvrms3rr(W(XG), W(XG), W(XS))

#define dvrms_ld(XG, MS, DS)                                                \
        dvrms3ld(W(XG), W(XG), W(MS), W(DS))

#define dvrms3rr(XD, XS, XT)                                                \
        EFX(RXB(XD), RXB(XS), REN(XT), K, 0, 1) EMITB(0x5E)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EFX(RMB(XD), RMB(XS), REM(XT), K, 0, 1) EMITB(0x5E)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define dvrms3ld(XD, XS, MT, DT)                                            \
    ADR EVX(3,       RXB(MT),    0x00, K, 0, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
        EFX(RXB(XD), RXB(XS),    0x1E, K, 0, 1) EMITB(0x5E)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
    ADR EVX(3,       RXB(MT),    0x00, K, 0, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)                                 \
        EFX(RMB(XD), RMB(XS),    0x1E, K, 0, 1) EMITB(0x5E)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

/* sqr (D = sqrt S)
 * accuracy/behavior may vary across supported targets, use accordingly */

#define sqrmsMrr(XD, PS, XS)     /* merging-masking only */                 \
        EMX(REG(PS), 0,       RXB(XD), RXB(XS),    0x00, K,0,1) EMITB(0x51) \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EMX(REP(PS), 0,       RMB(XD), RMB(XS),    0x00, K,0,1) EMITB(0x51) \
        MRM(REG(XD), MOD(XS), REG(XS))

#define sqrmsMld(XD, PS, MS, DS) /* merging-masking only */                 \
    ADR EMX(REG(PS), 0,       RXB(XD), RXB(MS),    0x00, K,0,1) EMITB(0x51) \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EMX(REP(PS), 0,       RMB(XD), RXB(MS),    0x00, K,0,1) EMITB(0x51) \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define sqrmsPrr(XD, PS, XS)                                                \
        EMX(REG(PS), MOD(PS), RXB(XD), RXB(XS),    0x00, K,0,1) EMITB(0x51) \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EMX(REP(PS), MOD(PS), RMB(XD), RMB(XS),    0x00, K,0,1) EMITB(0x51) \
        MRM(REG(XD), MOD(XS), REG(XS))

#define sqrmsPld(XD, PS, MS, DS)                                            \
    ADR EMX(REG(PS), MOD(PS), RXB(XD), RXB(MS),    0x00, K,0,1) EMITB(0x51) \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EMX(REP(PS), MOD(PS), RMB(XD), RXB(MS),    0x00, K,0,1) EMITB(0x51) \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

/* fma (G = G + S * T) if (#G != #S && #G != #T) */

#if RT_SIMD_COMPAT_FMA <= 1

#define fmamsMrr(XG, PS, XS, XT)     /* merging-masking only */             \
        EMX(REG(PS), 0,       RXB(XG), RXB(XT), REN(XS), K,1,2) EMITB(0xB8) \
        MRM(REG(XG), MOD(XT), REG(XT))                                      \
        EMX(REP(PS), 0,       RMB(XG), RMB(XT), REM(XS), K,1,2) EMITB(0xB8) \
        MRM(REG(XG), MOD(XT), REG(XT))

#define fmamsMld(XG, PS, XS, MT, DT) /* merging-masking only */             \
    ADR EMX(REG(PS), 0,       RXB(XG), RXB(MT), REN(XS), K,1,2) EMITB(0xB8) \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EMX(REP(PS), 0,       RMB(XG), RXB(MT), REM(XS), K,1,2) EMITB(0xB8) \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

#define fmamsPrr(XG, PS, XS, XT)                                            \
        EMX(REG(PS), MOD(PS), RXB(XG), RXB(XT), REN(XS), K,1,2) EMITB(0xB8) \
        MRM(REG(XG), MOD(XT), REG(XT))                                      \
        EMX(REP(PS), MOD(PS), RMB(XG), RMB(XT), REM(XS), K,1,2) EMITB(0xB8) \
        MRM(REG(XG), MOD(XT), REG(XT))

#define fmamsPld(XG, PS, XS, MT, DT)                                        \
    ADR EMX(REG(PS), MOD(PS), RXB(XG), RXB(MT), REN(XS), K,1,2) EMITB(0xB8) \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EMX(REP(PS), MOD(PS), RMB(XG), RXB(MT), REM(XS), K,1,2) EMITB(0xB8) \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

#endif /* RT_SIMD_COMPAT_FMA */

#if RT_SIMD_COMPAT_FMA == 2

#define fmamsMrr(XG, PS, XS, XT)     /* merging-masking only */             \
        movmx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulmsMrr(W(XS), W(PS), W(XT))                                       \
        addmsMrr(W(XG), W(PS), W(XS))                                       \
        movmx_ld(W(XS), Mebp, inf_SCR01(0))

#define fmamsMld(XG, PS, XS, MT, DT) /* merging-masking only */             \
        movmx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulmsMld(W(XS), W(PS), W(MT), W(DT))                                \
        addmsMrr(W(XG), W(PS), W(XS))                                       \
        movmx_ld(W(XS), Mebp, inf_SCR01(0))

#define fmamsPrr(XG, PS, XS, XT)                                            \
        movmx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulmsPrr(W(XS), W(PS), W(XT))                                       \
        addmsPrr(W(XG), W(PS), W(XS))                                       \
        movmx_ld(W(XS), Mebp, inf_SCR01(0))

#define fmamsPld(XG, PS, XS, MT, DT)                                        \
        movmx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulmsPld(W(XS), W(PS), W(MT), W(DT))                                \
        addmsPrr(W(XG), W(PS), W(XS))                                       \
        movmx_ld(W(XS), Mebp, inf_SCR01(0))

#endif /* RT_SIMD_COMPAT_FMA */

/* fms (G = G - S * T) if (#G != #S && #G != #T) */

#if RT_SIMD_COMPAT_FMS <= 1

#define fmsmsMrr(XG, PS, XS, XT)     /* merging-masking only */             \
        EMX(REG(PS), 0,       RXB(XG), RXB(XT), REN(XS), K,1,2) EMITB(0xBC) \
        MRM(REG(XG), MOD(XT), REG(XT))                                      \
        EMX(REP(PS), 0,       RMB(XG), RMB(XT), REM(XS), K,1,2) EMITB(0xBC) \
        MRM(REG(XG), MOD(XT), REG(XT))

#define fmsmsMld(XG, PS, XS, MT, DT) /* merging-masking only */             \
    ADR EMX(REG(PS), 0,       RXB(XG), RXB(MT), REN(XS), K,1,2) EMITB(0xBC) \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EMX(REP(PS), 0,       RMB(XG), RXB(MT), REM(XS), K,1,2) EMITB(0xBC) \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

#define fmsmsPrr(XG, PS, XS, XT)                                            \
        EMX(REG(PS), MOD(PS), RXB(XG), RXB(XT), REN(XS), K,1,2) EMITB(0xBC) \
        MRM(REG(XG), MOD(XT), REG(XT))                                      \
        EMX(REP(PS), MOD(PS), RMB(XG), RMB(XT), REM(XS), K,1,2) EMITB(0xBC) \
        MRM(REG(XG), MOD(XT), REG(XT))

#define fmsmsPld(XG, PS, XS, MT, DT)                                        \
    ADR EMX(REG(PS), MOD(PS), RXB(XG), RXB(MT), REN(XS), K,1,2) EMITB(0xBC) \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EMX(REP(PS), MOD(PS), RMB(XG), RXB(MT), REM(XS), K,1,2) EMITB(0xBC) \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

#endif /* RT_SIMD_COMPAT_FMS */

#if RT_SIMD_COMPAT_FMS == 2

#define fmsmsMrr(XG, PS, XS, XT)     /* merging-masking only */             \
        movmx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulmsMrr(W(XS), W(PS), W(XT))                                       \
        submsMrr(W(XG), W(PS), W(XS))                                       \
        movmx_ld(W(XS), Mebp, inf_SCR01(0))

#define fmsmsMld(XG, PS, XS, MT, DT) /* merging-masking only */             \
        movmx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulmsMld(W(XS), W(PS), W(MT), W(DT))                                \
        submsMrr(W(XG), W(PS), W(XS))                                       \
        movmx_ld(W(XS), Mebp, inf_SCR01(0))

#define fmsmsPrr(XG, PS, XS, XT)                                            \
        movmx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulmsPrr(W(XS), W(PS), W(XT))                                       \
        submsPrr(W(XG), W(PS), W(XS))                                       \
        movmx_ld(W(XS), Mebp, inf_SCR01(0))

#define fmsmsPld(XG, PS, XS, MT, DT)                                        \
        movmx_st(W(XS), Mebp, inf_SCR01(0))                                 \
        mulmsPld(W(XS), W(PS), W(MT), W(DT))                                \
        submsPrr(W(XG), W(PS), W(XS))                                       \
        movmx_ld(W(XS), Mebp, inf_SCR01(0))

#endif /* RT_SIMD_COMPAT_FMS */

/* ceq (D = S == T ? 1 : 0) */

#define ceqmsPrr(PD, XS, XT)                                                \
        EVX(0,       RXB(XT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))                                  \
        EVX(0,       RMB(XT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))

#define ceqmsPld(PD, XS, MT, DT)                                            \
    ADR EVX(0,       RXB(MT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x00))                           \
    ADR EVX(0,       RXB(MT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x00))

#define ceqms4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPX(REG(PS), 1,       0,       RXB(XT), REN(XS), K,0,3) EMITB(0xC2) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))                                  \
        EPX(REP(PS), 1,       0,       RMB(XT), REM(XS), K,0,3) EMITB(0xC2) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))

#define ceqms4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPX(REG(PS), 1,       0,       RXB(MT), REN(XS), K,0,3) EMITB(0xC2) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x00))                           \
    ADR EPX(REP(PS), 1,       0,       RXB(MT), REM(XS), K,0,3) EMITB(0xC2) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x00))

/* cne (D = S != T ? 1 : 0) */

#define cnemsPrr(PD, XS, XT)                                                \
        EVX(0,       RXB(XT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))                                  \
        EVX(0,       RMB(XT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))

#define cnemsPld(PD, XS, MT, DT)                                            \
    ADR EVX(0,       RXB(MT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x04))                           \
    ADR EVX(0,       RXB(MT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x04))

#define cnems4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPX(REG(PS), 1,       0,       RXB(XT), REN(XS), K,0,3) EMITB(0xC2) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))                                  \
        EPX(REP(PS), 1,       0,       RMB(XT), REM(XS), K,0,3) EMITB(0xC2) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))

#define cnems4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPX(REG(PS), 1,       0,       RXB(MT), REN(XS), K,0,3) EMITB(0xC2) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x04))                           \
    ADR EPX(REP(PS), 1,       0,       RXB(MT), REM(XS), K,0,3) EMITB(0xC2) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x04))

/* clt (D = S < T ? 1 : 0) */

#define cltmsPrr(PD, XS, XT)                                                \
        EVX(0,       RXB(XT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        EVX(0,       RMB(XT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))

#define cltmsPld(PD, XS, MT, DT)                                            \
    ADR EVX(0,       RXB(MT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x01))                           \
    ADR EVX(0,       RXB(MT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x01))

#define cltms4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPX(REG(PS), 1,       0,       RXB(XT), REN(XS), K,0,3) EMITB(0xC2) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        EPX(REP(PS), 1,       0,       RMB(XT), REM(XS), K,0,3) EMITB(0xC2) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))

#define cltms4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPX(REG(PS), 1,       0,       RXB(MT), REN(XS), K,0,3) EMITB(0xC2) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x01))                           \
    ADR EPX(REP(PS), 1,       0,       RXB(MT), REM(XS), K,0,3) EMITB(0xC2) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x01))

/* cle (D = S <= T ? 1 : 0) */

#define clemsPrr(PD, XS, XT)                                                \
        EVX(0,       RXB(XT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        EVX(0,       RMB(XT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))

#define clemsPld(PD, XS, MT, DT)                                            \
    ADR EVX(0,       RXB(MT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x02))                           \
    ADR EVX(0,       RXB(MT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x02))

#define clems4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPX(REG(PS), 1,       0,       RXB(XT), REN(XS), K,0,3) EMITB(0xC2) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        EPX(REP(PS), 1,       0,       RMB(XT), REM(XS), K,0,3) EMITB(0xC2) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))

#define clems4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPX(REG(PS), 1,       0,       RXB(MT), REN(XS), K,0,3) EMITB(0xC2) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x02))                           \
    ADR EPX(REP(PS), 1,       0,       RXB(MT), REM(XS), K,0,3) EMITB(0xC2) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x02))

/* cgt (D = S > T ? 1 : 0) */

#define cgtmsPrr(PD, XS, XT)                                                \
        EVX(0,       RXB(XT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))                                  \
        EVX(0,       RMB(XT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))

#define cgtmsPld(PD, XS, MT, DT)                                            \
    ADR EVX(0,       RXB(MT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x06))                           \
    ADR EVX(0,       RXB(MT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x06))

#define cgtms4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPX(REG(PS), 1,       0,       RXB(XT), REN(XS), K,0,3) EMITB(0xC2) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))                                  \
        EPX(REP(PS), 1,       0,       RMB(XT), REM(XS), K,0,3) EMITB(0xC2) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))

#define cgtms4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPX(REG(PS), 1,       0,       RXB(MT), REN(XS), K,0,3) EMITB(0xC2) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x06))                           \
    ADR EPX(REP(PS), 1,       0,       RXB(MT), REM(XS), K,0,3) EMITB(0xC2) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x06))

/* cge (D = S >= T ? 1 : 0) */

#define cgemsPrr(PD, XS, XT)                                                \
        EVX(0,       RXB(XT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))                                  \
        EVX(0,       RMB(XT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))

#define cgemsPld(PD, XS, MT, DT)                                            \
    ADR EVX(0,       RXB(MT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x05))                           \
    ADR EVX(0,       RXB(MT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x05))

#define cgems4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPX(REG(PS), 1,       0,       RXB(XT), REN(XS), K,0,3) EMITB(0xC2) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))                                  \
        EPX(REP(PS), 1,       0,       RMB(XT), REM(XS), K,0,3) EMITB(0xC2) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))

#define cgems4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPX(REG(PS), 1,       0,       RXB(MT), REN(XS), K,0,3) EMITB(0xC2) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x05))                           \
    ADR EPX(REP(PS), 1,       0,       RXB(MT), REM(XS), K,0,3) EMITB(0xC2) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x05))

/* mxx (D = mask-from-predicate S), (D = predicate-from-mask S) */

#define mmxmx_rr(XD, PS)                                                    \
        EVW(RXB(XD),       0,    0x00, K, 2, 2) EMITB(0x28)                 \
        MRM(REG(XD),    0x03, REG(PS))                                      \
        EVW(RMB(XD),       0,    0x00, K, 2, 2) EMITB(0x28)                 \
        MRM(REG(XD),    0x03, REP(PS))

#define mxmmx_rr(PD, XS)                                                    \
        EVW(0,       RXB(XS),    0x00, K, 2, 2) EMITB(0x29)                 \
        MRM(REG(PD), MOD(XS), REG(XS))                                      \
        EVW(0,       RMB(XS),    0x00, K, 2, 2) EMITB(0x29)                 \
        MRM(REP(PD), MOD(XS), REG(XS))

/* mxj (jump to lb) if (S satisfies mask condition) - NONE, FULL */

#define mxjmx_rx(PS, mask, lb)   /* destroys Reax, if S == mask jump lb */  \
        mkxhx_rx(Reax, W(PS))                                               \
        REX(1,             0) EMITB(0x8B)                                   \
        MRM(0x07,       0x03, 0x00)                                         \
        mkxhx_rx(Reax, Y(PS))                                               \
        REX(0,             1)                                               \
        EMITB(0x03 | (0x08 << ((S0(mask, 16, K) & 0x1) << 1)))              \
        MRM(0x00,       0x03, 0x07)                                         \
        cmpwx_ri(Reax, IW(S0(mask, 16, K)))                                 \
        jeqxx_lb(lb)

#define mkxhx_rx(RD, PS)     /* not portable, do not use outside */         \
        VEX(RXB(RD),       0,    0x00, 0, 3, 1) EMITB(0x93)                 \
        MRM(REG(RD),    0x03, REG(PS))

/* mov (D = S), predicated */

#define mxvmx_rr(XD, PS, XS)     /* merging-masking only */                 \
        EPW(REG(PS), 0,       RXB(XD), RXB(XS), 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EPW(REP(PS), 0,       RMB(XD), RMB(XS), 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XD), MOD(XS), REG(XS))

#define mxvmx_ld(XD, PS, MS, DS) /* zeroing-masking only */                 \
    ADR EPW(REG(PS), 1,       RXB(XD), RXB(MS), 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XD), MOD(MS), REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPW(REP(PS), 1,       RMB(XD), RXB(MS), 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XD), MOD(MS), REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define mxvmx_st(XS, PS, MD, DD) /* merging-masking only */                 \
    ADR EPW(REG(PS), 0,       RXB(XS), RXB(MD), 0x00, K,3,1) EMITB(0x7F)    \
        MRM(REG(XS), MOD(MD), REG(MD))                                      \
        AUX(SIB(MD), EMITW(VAL(DD)), EMPTY)                                 \
    ADR EPW(REP(PS), 0,       RMB(XS), RXB(MD), 0x00, K,3,1) EMITB(0x7F)    \
        MRM(REG(XS), MOD(MD), REG(MD))                                      \
        AUX(SIB(MD), EMITW(VZL(DD)), EMPTY)

#define selmx_rr(XD, PS, XS, XT) /* (D = P == 0 ? S : T) */                 \
        movmx_rr(W(XD), W(XS))                                              \
        mxvmx_rr(W(XD), W(PS), W(XT))

#define selmx_ld(XD, PS, XS, MT, DT)                                        \
        movmx_rr(W(XD), W(XS))                                              \
    ADR EPW(REG(PS), 0,       RXB(XD), RXB(MT), 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XD), MOD(MT), REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EPW(REP(PS), 0,       RMB(XD), RXB(MT), 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XD), MOD(MT), REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* and (G = G & S), (D = S & T) if (#D != #T) */

#define andmxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EVX(3,       RXB(XS), REN(XG), K, 1, 1) EMITB(0xDB)                 \
        MRM(0x06,    MOD(XS), REG(XS))                                      \
        EPW(REG(PS), 0,       RXB(XG),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XG),    0x03, 0x06)                                         \
        EVX(3,       RMB(XS), REM(XG), K, 1, 1) EMITB(0xDB)                 \
        MRM(0x06,    MOD(XS), REG(XS))                                      \
        EPW(REP(PS), 0,       RMB(XG),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XG),    0x03, 0x06)

#define andmxMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EVX(3,       RXB(MS), REN(XG), K, 1, 1) EMITB(0xDB)                 \
        MRM(0x06,       0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
        EPW(REG(PS), 0,       RXB(XG),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XG),    0x03, 0x06)                                         \
    ADR EVX(3,       RXB(MS), REM(XG), K, 1, 1) EMITB(0xDB)                 \
        MRM(0x06,       0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)                                 \
        EPW(REP(PS), 0,       RMB(XG),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XG),    0x03, 0x06)

#define andmxPrr(XG, PS, XS)                                                \
        andmx4rr(W(XG), W(PS), W(XG), W(XS))

#define andmxPld(XG, PS, MS, DS)                                            \
        andmx4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define andmx4rr(XD, PS, XS, XT)                                            \
        EVX(3,       RXB(XT), REN(XS), K, 1, 1) EMITB(0xDB)                 \
        MRM(0x06,    MOD(XT), REG(XT))                                      \
        EPW(REG(PS), MOD(PS), RXB(XD),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XD),    0x03, 0x06)                                         \
        EVX(3,       RMB(XT), REM(XS), K, 1, 1) EMITB(0xDB)                 \
        MRM(0x06,    MOD(XT), REG(XT))                                      \
        EPW(REP(PS), MOD(PS), RMB(XD),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XD),    0x03, 0x06)

#define andmx4ld(XD, PS, XS, MT, DT)                                        \
    ADR EVX(3,       RXB(MT), REN(XS), K, 1, 1) EMITB(0xDB)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
        EPW(REG(PS), MOD(PS), RXB(XD),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XD),    0x03, 0x06)                                         \
    ADR EVX(3,       RXB(MT), REM(XS), K, 1, 1) EMITB(0xDB)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)                                 \
        EPW(REP(PS), MOD(PS), RMB(XD),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XD),    0x03, 0x06)

/* orr (G = G | S), (D = S | T) if (#D != #T) */

#define orrmxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EVX(3,       RXB(XS), REN(XG), K, 1, 1) EMITB(0xEB)                 \
        MRM(0x06,    MOD(XS), REG(XS))                                      \
        EPW(REG(PS), 0,       RXB(XG),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XG),    0x03, 0x06)                                         \
        EVX(3,       RMB(XS), REM(XG), K, 1, 1) EMITB(0xEB)                 \
        MRM(0x06,    MOD(XS), REG(XS))                                      \
        EPW(REP(PS), 0,       RMB(XG),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XG),    0x03, 0x06)

#define orrmxMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EVX(3,       RXB(MS), REN(XG), K, 1, 1) EMITB(0xEB)                 \
        MRM(0x06,       0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
        EPW(REG(PS), 0,       RXB(XG),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XG),    0x03, 0x06)                                         \
    ADR EVX(3,       RXB(MS), REM(XG), K, 1, 1) EMITB(0xEB)                 \
        MRM(0x06,       0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)                                 \
        EPW(REP(PS), 0,       RMB(XG),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XG),    0x03, 0x06)

#define orrmxPrr(XG, PS, XS)                                                \
        orrmx4rr(W(XG), W(PS), W(XG), W(XS))

#define orrmxPld(XG, PS, MS, DS)                                            \
        orrmx4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define orrmx4rr(XD, PS, XS, XT)                                            \
        EVX(3,       RXB(XT), REN(XS), K, 1, 1) EMITB(0xEB)                 \
        MRM(0x06,    MOD(XT), REG(XT))                                      \
        EPW(REG(PS), MOD(PS), RXB(XD),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XD),    0x03, 0x06)                                         \
        EVX(3,       RMB(XT), REM(XS), K, 1, 1) EMITB(0xEB)                 \
        MRM(0x06,    MOD(XT), REG(XT))                                      \
        EPW(REP(PS), MOD(PS), RMB(XD),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XD),    0x03, 0x06)

#define orrmx4ld(XD, PS, XS, MT, DT)                                        \
    ADR EVX(3,       RXB(MS), REN(XG), K, 1, 1) EMITB(0xEB)                 \
        MRM(0x06,       0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
        EPW(REG(PS), 0,       RXB(XG),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XG),    0x03, 0x06)                                         \
    ADR EVX(3,       RXB(MS), REM(XG), K, 1, 1) EMITB(0xEB)                 \
        MRM(0x06,       0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)                                 \
        EPW(REP(PS), 0,       RMB(XG),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XG),    0x03, 0x06)

/* xor (G = G ^ S), (D = S ^ T) if (#D != #T) */

#define xormxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EVX(3,       RXB(XS), REN(XG), K, 1, 1) EMITB(0xEF)                 \
        MRM(0x06,    MOD(XS), REG(XS))                                      \
        EPW(REG(PS), 0,       RXB(XG),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XG),    0x03, 0x06)                                         \
        EVX(3,       RMB(XS), REM(XG), K, 1, 1) EMITB(0xEF)                 \
        MRM(0x06,    MOD(XS), REG(XS))                                      \
        EPW(REP(PS), 0,       RMB(XG),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XG),    0x03, 0x06)

#define xormxMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EVX(3,       RXB(MS), REN(XG), K, 1, 1) EMITB(0xEF)                 \
        MRM(0x06,       0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
        EPW(REG(PS), 0,       RXB(XG),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XG),    0x03, 0x06)                                         \
    ADR EVX(3,       RXB(MS), REM(XG), K, 1, 1) EMITB(0xEF)                 \
        MRM(0x06,       0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)                                 \
        EPW(REP(PS), 0,       RMB(XG),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XG),    0x03, 0x06)

#define xormxPrr(XG, PS, XS)                                                \
        xormx4rr(W(XG), W(PS), W(XG), W(XS))

#define xormxPld(XG, PS, MS, DS)                                            \
        xormx4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define xormx4rr(XD, PS, XS, XT)                                            \
        EVX(3,       RXB(XT), REN(XS), K, 1, 1) EMITB(0xEF)                 \
        MRM(0x06,    MOD(XT), REG(XT))                                      \
        EPW(REG(PS), MOD(PS), RXB(XD),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XD),    0x03, 0x06)                                         \
        EVX(3,       RMB(XT), REM(XS), K, 1, 1) EMITB(0xEF)                 \
        MRM(0x06,    MOD(XT), REG(XT))                                      \
        EPW(REP(PS), MOD(PS), RMB(XD),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XD),    0x03, 0x06)

#define xormx4ld(XD, PS, XS, MT, DT)                                        \
    ADR EVX(3,       RXB(MT), REN(XS), K, 1, 1) EMITB(0xEF)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
        EPW(REG(PS), MOD(PS), RXB(XD),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XD),    0x03, 0x06)                                         \
    ADR EVX(3,       RXB(MT), REM(XS), K, 1, 1) EMITB(0xEF)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)                                 \
        EPW(REP(PS), MOD(PS), RMB(XD),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XD),    0x03, 0x06)

/* not (G = ~G), (D = ~S) */

#define notmxMrx(XG, PS)         /* merging-masking only */                 \
        notmxMrr(W(XG), W(PS), W(XG))

#define notmxMrr(XD, PS, XS)     /* merging-masking only */                 \
        EVX(3,             3, REN(XS), K, 1, 1) EMITB(0xDF)                 \
        MRM(0x06,       0x03, 0x07)                                         \
        EPW(REG(PS), 0,       RXB(XD),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XD),    0x03, 0x06)                                         \
        EVX(3,             3, REM(XS), K, 1, 1) EMITB(0xDF)                 \
        MRM(0x06,       0x03, 0x07)                                         \
        EPW(REP(PS), 0,       RMB(XD),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XD),    0x03, 0x06)

#define notmxPrx(XG, PS)                                                    \
        notmxPrr(W(XG), W(PS), W(XG))

#define notmxPrr(XD, PS, XS)                                                \
        EVX(3,             3, REN(XS), K, 1, 1) EMITB(0xDF)                 \
        MRM(0x06,       0x03, 0x07)                                         \
        EPW(REG(PS), MOD(PS), RXB(XD),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XD),    0x03, 0x06)                                         \
        EVX(3,             3, REM(XS), K, 1, 1) EMITB(0xDF)                 \
        MRM(0x06,       0x03, 0x07)                                         \
        EPW(REP(PS), MOD(PS), RMB(XD),       3, 0x00, K,3,1) EMITB(0x6F)    \
        MRM(REG(XD),    0x03, 0x06)

/* add (G = G + S), (D = S + T) if (#D != #T) */

#define addmxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EPX(REG(PS), 0,       RXB(XG), RXB(XS), REN(XG), K,1,1) EMITB(0xFD) \
        MRM(REG(XG), MOD(XS), REG(XS))                                      \
        EPX(REP(PS), 0,       RMB(XG), RMB(XS), REM(XG), K,1,1) EMITB(0xFD) \
        MRM(REG(XG), MOD(XS), REG(XS))

#define addmxMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EPX(REG(PS), 0,       RXB(XG), RXB(MS), REN(XG), K,1,1) EMITB(0xFD) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPX(REP(PS), 0,       RMB(XG), RXB(MS), REM(XG), K,1,1) EMITB(0xFD) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define addmxPrr(XG, PS, XS)                                                \
        addmx4rr(W(XG), W(PS), W(XG), W(XS))

#define addmxPld(XG, PS, MS, DS)                                            \
        addmx4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define addmx4rr(XD, PS, XS, XT)                                            \
        EPX(REG(PS), MOD(PS), RXB(XD), RXB(XT), REN(XS), K,1,1) EMITB(0xFD) \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EPX(REP(PS), MOD(PS), RMB(XD), RMB(XT), REM(XS), K,1,1) EMITB(0xFD) \
        MRM(REG(XD), MOD(XT), REG(XT))

#define addmx4ld(XD, PS, XS, MT, DT)                                        \
    ADR EPX(REG(PS), MOD(PS), RXB(XD), RXB(MT), REN(XS), K,1,1) EMITB(0xFD) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EPX(REP(PS), MOD(PS), RMB(XD), RXB(MT), REM(XS), K,1,1) EMITB(0xFD) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* sub (G = G - S), (D = S - T) if (#D != #T) */

#define submxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EPX(REG(PS), 0,       RXB(XG), RXB(XS), REN(XG), K,1,1) EMITB(0xF9) \
        MRM(REG(XG), MOD(XS), REG(XS))                                      \
        EPX(REP(PS), 0,       RMB(XG), RMB(XS), REM(XG), K,1,1) EMITB(0xF9) \
        MRM(REG(XG), MOD(XS), REG(XS))

#define submxMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EPX(REG(PS), 0,       RXB(XG), RXB(MS), REN(XG), K,1,1) EMITB(0xF9) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPX(REP(PS), 0,       RMB(XG), RXB(MS), REM(XG), K,1,1) EMITB(0xF9) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define submxPrr(XG, PS, XS)                                                \
        submx4rr(W(XG), W(PS), W(XG), W(XS))

#define submxPld(XG, PS, MS, DS)                                            \
        submx4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define submx4rr(XD, PS, XS, XT)                                            \
        EPX(REG(PS), MOD(PS), RXB(XD), RXB(XT), REN(XS), K,1,1) EMITB(0xF9) \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EPX(REP(PS), MOD(PS), RMB(XD), RMB(XT), REM(XS), K,1,1) EMITB(0xF9) \
        MRM(REG(XD), MOD(XT), REG(XT))

#define submx4ld(XD, PS, XS, MT, DT)                                        \
    ADR EPX(REG(PS), MOD(PS), RXB(XD), RXB(MT), REN(XS), K,1,1) EMITB(0xF9) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EPX(REP(PS), MOD(PS), RMB(XD), RXB(MT), REM(XS), K,1,1) EMITB(0xF9) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* sbr (G = S - G), (D = T - S) if (#D != #T) */

#define sbrmxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EPX(REG(PS), 0,       RXB(XG), RXB(XG), REN(XS), K,1,1) EMITB(0xF9) \
        MRM(REG(XG), MOD(XG), REG(XG))                                      \
        EPX(REP(PS), 0,       RMB(XG), RMB(XG), REM(XS), K,1,1) EMITB(0xF9) \
        MRM(REG(XG), MOD(XG), REG(XG))

#define sbrmxMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EVX(3,       RXB(MS),    0x00, K, 0, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
        EPX(REG(PS), 0,       RXB(XG), RXB(XG),    0x1E, K,1,1) EMITB(0xF9) \
        MRM(REG(XG), MOD(XG), REG(XG))                                      \
    ADR EVX(3,       RXB(MS),    0x00, K, 0, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)                                 \
        EPX(REP(PS), 0,       RMB(XG), RMB(XG),    0x1E, K,1,1) EMITB(0xF9) \
        MRM(REG(XG), MOD(XG), REG(XG))

#define sbrmxPrr(XG, PS, XS)                                                \
        sbrmx4rr(W(XG), W(PS), W(XG), W(XS))

#define sbrmxPld(XG, PS, MS, DS)                                            \
        sbrmx4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define sbrmx4rr(XD, PS, XS, XT)                                            \
        EPX(REG(PS), MOD(PS), RXB(XD), RXB(XS), REN(XT), K,1,1) EMITB(0xF9) \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EPX(REP(PS), MOD(PS), RMB(XD), RMB(XS), REM(XT), K,1,1) EMITB(0xF9) \
        MRM(REG(XD), MOD(XS), REG(XS))

#define sbrmx4ld(XD, PS, XS, MT, DT)                                        \
    ADR EVX(3,       RXB(MT),    0x00, K, 0, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
        EPX(REG(PS), MOD(PS), RXB(XD), RXB(XS),    0x1E, K,1,1) EMITB(0xF9) \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
    ADR EVX(3,       RXB(MT),    0x00, K, 0, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)                                 \
        EPX(REP(PS), MOD(PS), RMB(XD), RMB(XS),    0x1E, K,1,1) EMITB(0xF9) \
        MRM(REG(XD), MOD(XS), REG(XS))

#define sbrmx_rr(XG, XS)                                                    \
        sbrmx3rr(W(XG), W(XG), W(XS))

#define sbrmx_ld(XG, MS, DS)                                                \
        sbrmx3ld(W(XG), W(XG), W(MS), W(DS))

#define sbrmx3rr(XD, XS, XT)                                                \
        EVX(RXB(XD), RXB(XS), REN(XT), K, 1, 1) EMITB(0xF9)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EVX(RMB(XD), RMB(XS), REM(XT), K, 1, 1) EMITB(0xF9)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define sbrmx3ld(XD, XS, MT, DT)                                            \
    ADR EVX(3,       RXB(MT),    0x00, K, 0, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
        EVX(RXB(XD), RXB(XS),    0x1E, K, 1, 1) EMITB(0xF9)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
    ADR EVX(3,       RXB(MT),    0x00, K, 0, 1) EMITB(0x28)                 \
        MRM(0x06,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)                                 \
        EVX(RMB(XD), RMB(XS),    0x1E, K, 1, 1) EMITB(0xF9)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

/* mul (G = G * S), (D = S * T) if (#D != #T) */

#define mulmxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EPX(REG(PS), 0,       RXB(XG), RXB(XS), REN(XG), K,1,1) EMITB(0xD5) \
        MRM(REG(XG), MOD(XS), REG(XS))                                      \
        EPX(REP(PS), 0,       RMB(XG), RMB(XS), REM(XG), K,1,1) EMITB(0xD5) \
        MRM(REG(XG), MOD(XS), REG(XS))

#define mulmxMld(XG, PS, MS, DS) /* merging-masking only */                 \
    ADR EPX(REG(PS), 0,       RXB(XG), RXB(MS), REN(XG), K,1,1) EMITB(0xD5) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EPX(REP(PS), 0,       RMB(XG), RXB(MS), REM(XG), K,1,1) EMITB(0xD5) \
        MRM(REG(XG),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

#define mulmxPrr(XG, PS, XS)                                                \
        mulmx4rr(W(XG), W(PS), W(XG), W(XS))

#define mulmxPld(XG, PS, MS, DS)                                            \
        mulmx4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define mulmx4rr(XD, PS, XS, XT)                                            \
        EPX(REG(PS), MOD(PS), RXB(XD), RXB(XT), REN(XS), K,1,1) EMITB(0xD5) \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EPX(REP(PS), MOD(PS), RMB(XD), RMB(XT), REM(XS), K,1,1) EMITB(0xD5) \
        MRM(REG(XD), MOD(XT), REG(XT))

#define mulmx4ld(XD, PS, XS, MT, DT)                                        \
    ADR EPX(REG(PS), MOD(PS), RXB(XD), RXB(MT), REN(XS), K,1,1) EMITB(0xD5) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EPX(REP(PS), MOD(PS), RMB(XD), RXB(MT), REM(XS), K,1,1) EMITB(0xD5) \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* ceq (D = S == T ? 1 : 0) */

#define ceqmxPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))

#define ceqmxPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x00))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x00))

#define ceqmx4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,3) EMITB(0x3E) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,3) EMITB(0x3E) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))

#define ceqmx4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,3) EMITB(0x3E) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x00))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,3) EMITB(0x3E) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x00))

/* cne (D = S != T ? 1 : 0) */

#define cnemxPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))

#define cnemxPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x04))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x04))

#define cnemx4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,3) EMITB(0x3E) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,3) EMITB(0x3E) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))

#define cnemx4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,3) EMITB(0x3E) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x04))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,3) EMITB(0x3E) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x04))

/* clt (D = S < T ? 1 : 0), unsigned */

#define cltmxPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))

#define cltmxPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x01))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x01))

#define cltmx4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,3) EMITB(0x3E) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,3) EMITB(0x3E) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))

#define cltmx4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,3) EMITB(0x3E) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x01))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,3) EMITB(0x3E) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x01))

/* clt (D = S < T ? 1 : 0), signed */

#define cltmnPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x3F)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x3F)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))

#define cltmnPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x3F)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x01))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x3F)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x01))

#define cltmn4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,3) EMITB(0x3F) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,3) EMITB(0x3F) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))

#define cltmn4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,3) EMITB(0x3F) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x01))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,3) EMITB(0x3F) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x01))

/* cle (D = S <= T ? 1 : 0), unsigned */

#define clemxPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))

#define clemxPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x02))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x02))

#define clemx4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,3) EMITB(0x3E) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,3) EMITB(0x3E) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))

#define clemx4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,3) EMITB(0x3E) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x02))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,3) EMITB(0x3E) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x02))

/* cle (D = S <= T ? 1 : 0), signed */

#define clemnPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x3F)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x3F)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))

#define clemnPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x3F)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x02))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x3F)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x02))

#define clemn4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,3) EMITB(0x3F) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,3) EMITB(0x3F) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))

#define clemn4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,3) EMITB(0x3F) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x02))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,3) EMITB(0x3F) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x02))

/* cgt (D = S > T ? 1 : 0), unsigned */

#define cgtmxPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))

#define cgtmxPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x06))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x06))

#define cgtmx4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,3) EMITB(0x3E) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,3) EMITB(0x3E) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))

#define cgtmx4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,3) EMITB(0x3E) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x06))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,3) EMITB(0x3E) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x06))

/* cgt (D = S > T ? 1 : 0), signed */

#define cgtmnPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x3F)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x3F)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))

#define cgtmnPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x3F)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x06))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x3F)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x06))

#define cgtmn4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,3) EMITB(0x3F) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,3) EMITB(0x3F) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))

#define cgtmn4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,3) EMITB(0x3F) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x06))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,3) EMITB(0x3F) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x06))

/* cge (D = S >= T ? 1 : 0), unsigned */

#define cgemxPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))

#define cgemxPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x05))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x3E)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x05))

#define cgemx4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,3) EMITB(0x3E) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,3) EMITB(0x3E) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))

#define cgemx4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,3) EMITB(0x3E) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x05))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,3) EMITB(0x3E) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x05))

/* cge (D = S >= T ? 1 : 0), signed */

#define cgemnPrr(PD, XS, XT)                                                \
        EVW(0,       RXB(XT), REN(XS), K, 1, 3) EMITB(0x3F)                 \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))                                  \
        EVW(0,       RMB(XT), REM(XS), K, 1, 3) EMITB(0x3F)                 \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))

#define cgemnPld(PD, XS, MT, DT)                                            \
    ADR EVW(0,       RXB(MT), REN(XS), K, 1, 3) EMITB(0x3F)                 \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x05))                           \
    ADR EVW(0,       RXB(MT), REM(XS), K, 1, 3) EMITB(0x3F)                 \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x05))

#define cgemn4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EPW(REG(PS), 1,       0,       RXB(XT), REN(XS), K,1,3) EMITB(0x3F) \
        MRM(REG(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))                                  \
        EPW(REP(PS), 1,       0,       RMB(XT), REM(XS), K,1,3) EMITB(0x3F) \
        MRM(REP(PD), MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))

#define cgemn4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
    ADR EPW(REG(PS), 1,       0,       RXB(MT), REN(XS), K,1,3) EMITB(0x3F) \
        MRM(REG(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x05))                           \
    ADR EPW(REP(PS), 1,       0,       RXB(MT), REM(XS), K,1,3) EMITB(0x3F) \
        MRM(REP(PD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x05))

/******************************************************************************/
/**********************************   SIMD   **********************************/
/******************************************************************************/

/* elm (D = S), store first SIMD element with natural alignment
 * allows to decouple scalar subset from SIMD where appropriate */

#define elmmx_st(XS, MD, DD) /* 1st elem as in mem with SIMD load/store */  \
        elmns_st(W(XS), W(MD), W(DD))

/*************   packed half-precision floating-point arithmetic   ************/

/* neg (G = -G), (D = -S) */

#define negms_rx(XG)                                                        \
        negms_rr(W(XG), W(XG))

#define negms_rr(XD, XS)                                                    \
        movox_st(W(XS), Mebp, inf_SCR01(0))                                 \
        movox_ld(W(XD), Mebp, inf_GPC06_32)                                 \
        shrox_ri(W(XD), IB(16))                                             \
        xorox_ld(W(XD), Mebp, inf_SCR01(0))                                 \
        xorox_ld(W(XD), Mebp, inf_GPC06_32)

/* add (G = G + S), (D = S + T) if (#D != #T) */

#define addms_rr(XG, XS)                                                    \
        addms3rr(W(XG), W(XG), W(XS))

#define addms_ld(XG, MS, DS)                                                \
        addms3ld(W(XG), W(XG), W(MS), W(DS))

#define addms3rr(XD, XS, XT)                                                \
        EFX(RXB(XD), RXB(XT), REN(XS), K, 0, 1) EMITB(0x58)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EFX(RMB(XD), RMB(XT), REM(XS), K, 0, 1) EMITB(0x58)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define addms3ld(XD, XS, MT, DT)                                            \
    ADR EFX(RXB(XD), RXB(MT), REN(XS), K, 0, 1) EMITB(0x58)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EFX(RMB(XD), RXB(MT), REM(XS), K, 0, 1) EMITB(0x58)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* sub (G = G - S), (D = S - T) if (#D != #T) */

#define subms_rr(XG, XS)                                                    \
        subms3rr(W(XG), W(XG), W(XS))

#define subms_ld(XG, MS, DS)                                                \
        subms3ld(W(XG), W(XG), W(MS), W(DS))

#define subms3rr(XD, XS, XT)                                                \
        EFX(RXB(XD), RXB(XT), REN(XS), K, 0, 1) EMITB(0x5C)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EFX(RMB(XD), RMB(XT), REM(XS), K, 0, 1) EMITB(0x5C)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define subms3ld(XD, XS, MT, DT)                                            \
    ADR EFX(RXB(XD), RXB(MT), REN(XS), K, 0, 1) EMITB(0x5C)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EFX(RMB(XD), RXB(MT), REM(XS), K, 0, 1) EMITB(0x5C)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* mul (G = G * S), (D = S * T) if (#D != #T) */

#define mulms_rr(XG, XS)                                                    \
        mulms3rr(W(XG), W(XG), W(XS))

#define mulms_ld(XG, MS, DS)                                                \
        mulms3ld(W(XG), W(XG), W(MS), W(DS))

#define mulms3rr(XD, XS, XT)                                                \
        EFX(RXB(XD), RXB(XT), REN(XS), K, 0, 1) EMITB(0x59)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EFX(RMB(XD), RMB(XT), REM(XS), K, 0, 1) EMITB(0x59)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define mulms3ld(XD, XS, MT, DT)                                            \
    ADR EFX(RXB(XD), RXB(MT), REN(XS), K, 0, 1) EMITB(0x59)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EFX(RMB(XD), RXB(MT), REM(XS), K, 0, 1) EMITB(0x59)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* div (G = G / S), (D = S / T) if (#D != #T) */

#define divms_rr(XG, XS)                                                    \
        divms3rr(W(XG), W(XG), W(XS))

#define divms_ld(XG, MS, DS)                                                \
        divms3ld(W(XG), W(XG), W(MS), W(DS))

#define divms3rr(XD, XS, XT)                                                \
        EFX(RXB(XD), RXB(XT), REN(XS), K, 0, 1) EMITB(0x5E)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EFX(RMB(XD), RMB(XT), REM(XS), K, 0, 1) EMITB(0x5E)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define divms3ld(XD, XS, MT, DT)                                            \
    ADR EFX(RXB(XD), RXB(MT), REN(XS), K, 0, 1) EMITB(0x5E)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EFX(RMB(XD), RXB(MT), REM(XS), K, 0, 1) EMITB(0x5E)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* sqr (D = sqrt S)
 * accuracy/behavior may vary across supported targets, use accordingly */

#define sqrms_rr(XD, XS)                                                    \
        EFX(RXB(XD), RXB(XS),    0x00, K, 0, 1) EMITB(0x51)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EFX(RMB(XD), RMB(XS),    0x00, K, 0, 1) EMITB(0x51)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define sqrms_ld(XD, MS, DS)                                                \
    ADR EFX(RXB(XD), RXB(MS),    0x00, K, 0, 1) EMITB(0x51)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EFX(RMB(XD), RXB(MS),    0x00, K, 0, 1) EMITB(0x51)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

/* rcp (D = 1.0 / S)
 * accuracy/behavior may vary across supported targets, use accordingly */

#define rcems_rr(XD, XS)                                                    \
        EFX(RXB(XD), RXB(XS),    0x00, K, 1, 2) EMITB(0x4C)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EFX(RMB(XD), RMB(XS),    0x00, K, 1, 2) EMITB(0x4C)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define rcsms_rr(XG, XS) /* destroys XS */                                  \
        mulms_rr(W(XS), W(XG))                                              \
        mulms_rr(W(XS), W(XG))                                              \
        addms_rr(W(XG), W(XG))                                              \
        subms_rr(W(XG), W(XS))

/* rsq (D = 1.0 / sqrt S)
 * accuracy/behavior may vary across supported targets, use accordingly */

#define rsems_rr(XD, XS)                                                    \
        EFX(RXB(XD), RXB(XS),    0x00, K, 1, 2) EMITB(0x4E)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EFX(RMB(XD), RMB(XS),    0x00, K, 1, 2) EMITB(0x4E)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

/* fma (G = G + S * T) if (#G != #S && #G != #T) */

#define fmams_rr(XG, XS, XT)                                                \
        EFX(RXB(XG), RXB(XT), REN(XS), K, 1, 2) EMITB(0xB8)                 \
        MRM(REG(XG), MOD(XT), REG(XT))                                      \
        EFX(RMB(XG), RMB(XT), REM(XS), K, 1, 2) EMITB(0xB8)                 \
        MRM(REG(XG), MOD(XT), REG(XT))

#define fmams_ld(XG, XS, MT, DT)                                            \
    ADR EFX(RXB(XG), RXB(MT), REN(XS), K, 1, 2) EMITB(0xB8)                 \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EFX(RMB(XG), RXB(MT), REM(XS), K, 1, 2) EMITB(0xB8)                 \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* fms (G = G - S * T) if (#G != #S && #G != #T) */

#define fmsms_rr(XG, XS, XT)                                                \
        EFX(RXB(XG), RXB(XT), REN(XS), K, 1, 2) EMITB(0xBC)                 \
        MRM(REG(XG), MOD(XT), REG(XT))                                      \
        EFX(RMB(XG), RMB(XT), REM(XS), K, 1, 2) EMITB(0xBC)                 \
        MRM(REG(XG), MOD(XT), REG(XT))

#define fmsms_ld(XG, XS, MT, DT)                                            \
    ADR EFX(RXB(XG), RXB(MT), REN(XS), K, 1, 2) EMITB(0xBC)                 \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EFX(RMB(XG), RXB(MT), REM(XS), K, 1, 2) EMITB(0xBC)                 \
        MRM(REG(XG),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/**************   packed half-precision floating-point compare   **************/

/* min (G = G < S ? G : S), (D = S < T ? S : T) if (#D != #T) */

#define minms_rr(XG, XS)                                                    \
        minms3rr(W(XG), W(XG), W(XS))

#define minms_ld(XG, MS, DS)                                                \
        minms3ld(W(XG), W(XG), W(MS), W(DS))

#define minms3rr(XD, XS, XT)                                                \
        EFX(RXB(XD), RXB(XT), REN(XS), K, 0, 1) EMITB(0x5D)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EFX(RMB(XD), RMB(XT), REM(XS), K, 0, 1) EMITB(0x5D)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define minms3ld(XD, XS, MT, DT)                                            \
    ADR EFX(RXB(XD), RXB(MT), REN(XS), K, 0, 1) EMITB(0x5D)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EFX(RMB(XD), RXB(MT), REM(XS), K, 0, 1) EMITB(0x5D)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* max (G = G > S ? G : S), (D = S > T ? S : T) if (#D != #T) */

#define maxms_rr(XG, XS)                                                    \
        maxms3rr(W(XG), W(XG), W(XS))

#define maxms_ld(XG, MS, DS)                                                \
        maxms3ld(W(XG), W(XG), W(MS), W(DS))

#define maxms3rr(XD, XS, XT)                                                \
        EFX(RXB(XD), RXB(XT), REN(XS), K, 0, 1) EMITB(0x5F)                 \
        MRM(REG(XD), MOD(XT), REG(XT))                                      \
        EFX(RMB(XD), RMB(XT), REM(XS), K, 0, 1) EMITB(0x5F)                 \
        MRM(REG(XD), MOD(XT), REG(XT))

#define maxms3ld(XD, XS, MT, DT)                                            \
    ADR EFX(RXB(XD), RXB(MT), REN(XS), K, 0, 1) EMITB(0x5F)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMPTY)                                 \
    ADR EFX(RMB(XD), RXB(MT), REM(XS), K, 0, 1) EMITB(0x5F)                 \
        MRM(REG(XD),    0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMPTY)

/* ceq (G = G == S ? -1 : 0), (D = S == T ? -1 : 0) if (#D != #T) */

#define ceqms_rr(XG, XS)                                                    \
        ceqms3rr(W(XG), W(XG), W(XS))

#define ceqms_ld(XG, MS, DS)                                                \
        ceqms3ld(W(XG), W(XG), W(MS), W(DS))

#define ceqms3rr(XD, XS, XT)                                                \
        EVX(0,       RXB(XT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))                                  \
        mz1mx_ld(W(XD), Mebp, inf_GPC07)                                    \
        EVX(0,       RMB(XT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))                                  \
        mz1mx_ld(X(XD), Mebp, inf_GPC07)

#define ceqms3ld(XD, XS, MT, DT)                                            \
    ADR EVX(0,       RXB(MT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x00))                           \
        mz1mx_ld(W(XD), Mebp, inf_GPC07)                                    \
    ADR EVX(0,       RXB(MT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x00))                           \
        mz1mx_ld(X(XD), Mebp, inf_GPC07)

/* cne (G = G != S ? -1 : 0), (D = S != T ? -1 : 0) if (#D != #T) */

#define cnems_rr(XG, XS)                                                    \
        cnems3rr(W(XG), W(XG), W(XS))

#define cnems_ld(XG, MS, DS)                                                \
        cnems3ld(W(XG), W(XG), W(MS), W(DS))

#define cnems3rr(XD, XS, XT)                                                \
        EVX(0,       RXB(XT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))                                  \
        mz1mx_ld(W(XD), Mebp, inf_GPC07)                                    \
        EVX(0,       RMB(XT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))                                  \
        mz1mx_ld(X(XD), Mebp, inf_GPC07)

#define cnems3ld(XD, XS, MT, DT)                                            \
    ADR EVX(0,       RXB(MT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x04))                           \
        mz1mx_ld(W(XD), Mebp, inf_GPC07)                                    \
    ADR EVX(0,       RXB(MT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x04))                           \
        mz1mx_ld(X(XD), Mebp, inf_GPC07)

/* clt (G = G < S ? -1 : 0), (D = S < T ? -1 : 0) if (#D != #T) */

#define cltms_rr(XG, XS)                                                    \
        cltms3rr(W(XG), W(XG), W(XS))

#define cltms_ld(XG, MS, DS)                                                \
        cltms3ld(W(XG), W(XG), W(MS), W(DS))

#define cltms3rr(XD, XS, XT)                                                \
        EVX(0,       RXB(XT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        mz1mx_ld(W(XD), Mebp, inf_GPC07)                                    \
        EVX(0,       RMB(XT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        mz1mx_ld(X(XD), Mebp, inf_GPC07)

#define cltms3ld(XD, XS, MT, DT)                                            \
    ADR EVX(0,       RXB(MT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x01))                           \
        mz1mx_ld(W(XD), Mebp, inf_GPC07)                                    \
    ADR EVX(0,       RXB(MT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x01))                           \
        mz1mx_ld(X(XD), Mebp, inf_GPC07)

/* cle (G = G <= S ? -1 : 0), (D = S <= T ? -1 : 0) if (#D != #T) */

#define clems_rr(XG, XS)                                                    \
        clems3rr(W(XG), W(XG), W(XS))

#define clems_ld(XG, MS, DS)                                                \
        clems3ld(W(XG), W(XG), W(MS), W(DS))

#define clems3rr(XD, XS, XT)                                                \
        EVX(0,       RXB(XT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        mz1mx_ld(W(XD), Mebp, inf_GPC07)                                    \
        EVX(0,       RMB(XT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        mz1mx_ld(X(XD), Mebp, inf_GPC07)

#define clems3ld(XD, XS, MT, DT)                                            \
    ADR EVX(0,       RXB(MT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x02))                           \
        mz1mx_ld(W(XD), Mebp, inf_GPC07)                                    \
    ADR EVX(0,       RXB(MT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x02))                           \
        mz1mx_ld(X(XD), Mebp, inf_GPC07)

/* cgt (G = G > S ? -1 : 0), (D = S > T ? -1 : 0) if (#D != #T) */

#define cgtms_rr(XG, XS)                                                    \
        cgtms3rr(W(XG), W(XG), W(XS))

#define cgtms_ld(XG, MS, DS)                                                \
        cgtms3ld(W(XG), W(XG), W(MS), W(DS))

#define cgtms3rr(XD, XS, XT)                                                \
        EVX(0,       RXB(XT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))                                  \
        mz1mx_ld(W(XD), Mebp, inf_GPC07)                                    \
        EVX(0,       RMB(XT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x06))                                  \
        mz1mx_ld(X(XD), Mebp, inf_GPC07)

#define cgtms3ld(XD, XS, MT, DT)                                            \
    ADR EVX(0,       RXB(MT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x06))                           \
        mz1mx_ld(W(XD), Mebp, inf_GPC07)                                    \
    ADR EVX(0,       RXB(MT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x06))                           \
        mz1mx_ld(X(XD), Mebp, inf_GPC07)

/* cge (G = G >= S ? -1 : 0), (D = S >= T ? -1 : 0) if (#D != #T) */

#define cgems_rr(XG, XS)                                                    \
        cgems3rr(W(XG), W(XG), W(XS))

#define cgems_ld(XG, MS, DS)                                                \
        cgems3ld(W(XG), W(XG), W(MS), W(DS))

#define cgems3rr(XD, XS, XT)                                                \
        EVX(0,       RXB(XT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))                                  \
        mz1mx_ld(W(XD), Mebp, inf_GPC07)                                    \
        EVX(0,       RMB(XT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,    MOD(XT), REG(XT))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x05))                                  \
        mz1mx_ld(X(XD), Mebp, inf_GPC07)

#define cgems3ld(XD, XS, MT, DT)                                            \
    ADR EVX(0,       RXB(MT), REN(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VAL(DT)), EMITB(0x05))                           \
        mz1mx_ld(W(XD), Mebp, inf_GPC07)                                    \
    ADR EVX(0,       RXB(MT), REM(XS), K, 0, 3) EMITB(0xC2)                 \
        MRM(0x01,       0x02, REG(MT))                                      \
        AUX(SIB(MT), EMITW(VZL(DT)), EMITB(0x05))                           \
        mz1mx_ld(X(XD), Mebp, inf_GPC07)

/* mkj (jump to lb) if (S satisfies mask condition) */

    /* mkj for half-precision is defined in corresponding HB_512 header */

/**************   packed half-precision floating-point convert   **************/

/* cvz (D = fp-to-signed-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks) */

#define rnzms_rr(XD, XS)     /* round towards zero */                       \
        EVX(RXB(XD), RXB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x03))                                  \
        EVX(RMB(XD), RMB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x03))

#define rnzms_ld(XD, MS, DS) /* round towards zero */                       \
    ADR EVX(RXB(XD), RXB(MS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMITB(0x03))                           \
    ADR EVX(RMB(XD), RXB(MS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMITB(0x03))

#define cvzms_rr(XD, XS)     /* round towards zero */                       \
        EFX(RXB(XD), RXB(XS),    0x00, K, 1, 1) EMITB(0x7C)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EFX(RMB(XD), RMB(XS),    0x00, K, 1, 1) EMITB(0x7C)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cvzms_ld(XD, MS, DS) /* round towards zero */                       \
    ADR EFX(RXB(XD), RXB(MS),    0x00, K, 1, 1) EMITB(0x7C)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EFX(RMB(XD), RXB(MS),    0x00, K, 1, 1) EMITB(0x7C)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

/* cvp (D = fp-to-signed-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks) */

#define rnpms_rr(XD, XS)     /* round towards +inf */                       \
        EVX(RXB(XD), RXB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        EVX(RMB(XD), RMB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))

#define rnpms_ld(XD, MS, DS) /* round towards +inf */                       \
    ADR EVX(RXB(XD), RXB(MS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMITB(0x02))                           \
    ADR EVX(RMB(XD), RXB(MS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMITB(0x02))

#define cvpms_rr(XD, XS)     /* round towards +inf */                       \
        EGX(RXB(XD), RXB(XS),    0x00, 2, 1, 1) EMITB(0x7D)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EGX(RMB(XD), RMB(XS),    0x00, 2, 1, 1) EMITB(0x7D)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cvpms_ld(XD, MS, DS) /* round towards +inf */                       \
        movmx_ld(W(XD), W(MS), W(DS))                                       \
        cvpms_rr(W(XD), W(XD))

/* cvm (D = fp-to-signed-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks) */

#define rnmms_rr(XD, XS)     /* round towards -inf */                       \
        EVX(RXB(XD), RXB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        EVX(RMB(XD), RMB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))

#define rnmms_ld(XD, MS, DS) /* round towards -inf */                       \
    ADR EVX(RXB(XD), RXB(MS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMITB(0x01))                           \
    ADR EVX(RMB(XD), RXB(MS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMITB(0x01))

#define cvmms_rr(XD, XS)     /* round towards -inf */                       \
        EGX(RXB(XD), RXB(XS),    0x00, 1, 1, 1) EMITB(0x7D)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EGX(RMB(XD), RMB(XS),    0x00, 1, 1, 1) EMITB(0x7D)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cvmms_ld(XD, MS, DS) /* round towards -inf */                       \
        movmx_ld(W(XD), W(MS), W(DS))                                       \
        cvmms_rr(W(XD), W(XD))

/* cvn (D = fp-to-signed-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks) */

#define rnnms_rr(XD, XS)     /* round towards near */                       \
        EVX(RXB(XD), RXB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))                                  \
        EVX(RMB(XD), RMB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))

#define rnnms_ld(XD, MS, DS) /* round towards near */                       \
    ADR EVX(RXB(XD), RXB(MS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMITB(0x00))                           \
    ADR EVX(RMB(XD), RXB(MS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMITB(0x00))

#define cvnms_rr(XD, XS)     /* round towards near */                       \
        cvtms_rr(W(XD), W(XS))

#define cvnms_ld(XD, MS, DS) /* round towards near */                       \
        cvtms_ld(W(XD), W(MS), W(DS))

/* cvt (D = fp-to-signed-int S)
 * rounding mode comes from control register (set in FCTRL blocks) */

#define rndms_rr(XD, XS)                                                    \
        EVX(RXB(XD), RXB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))                                  \
        EVX(RMB(XD), RMB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))

#define rndms_ld(XD, MS, DS)                                                \
    ADR EVX(RXB(XD), RXB(MS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMITB(0x04))                           \
    ADR EVX(RMB(XD), RXB(MS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMITB(0x04))

#define cvtms_rr(XD, XS)                                                    \
        EFX(RXB(XD), RXB(XS),    0x00, K, 1, 1) EMITB(0x7D)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EFX(RMB(XD), RMB(XS),    0x00, K, 1, 1) EMITB(0x7D)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cvtms_ld(XD, MS, DS)                                                \
    ADR EFX(RXB(XD), RXB(MS),    0x00, K, 1, 1) EMITB(0x7D)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EFX(RMB(XD), RXB(MS),    0x00, K, 1, 1) EMITB(0x7D)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

/* cvr (D = fp-to-signed-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks) */

#define rnrms_rr(XD, XS, mode)                                              \
        EVX(RXB(XD), RXB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(RT_SIMD_MODE_##mode&3))                 \
        EVX(RMB(XD), RMB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(RT_SIMD_MODE_##mode&3))

#define cvrms_rr(XD, XS, mode)                                              \
        EGX(RXB(XD), RXB(XS), 0x00, RT_SIMD_MODE_##mode&3, 1, 1) EMITB(0x7D)\
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EGX(RMB(XD), RMB(XS), 0x00, RT_SIMD_MODE_##mode&3, 1, 1) EMITB(0x7D)\
        MRM(REG(XD), MOD(XS), REG(XS))

/* cvn (D = signed-int-to-fp S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks) */

#define cvnmn_rr(XD, XS)     /* round towards near */                       \
        cvtmn_rr(W(XD), W(XS))

#define cvnmn_ld(XD, MS, DS) /* round towards near */                       \
        cvtmn_ld(W(XD), W(MS), W(DS))

/* cvt (D = signed-int-to-fp S)
 * rounding mode comes from control register (set in FCTRL blocks) */

#define cvtmn_rr(XD, XS)                                                    \
        EFX(RXB(XD), RXB(XS),    0x00, K, 2, 1) EMITB(0x7D)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EFX(RMB(XD), RMB(XS),    0x00, K, 2, 1) EMITB(0x7D)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cvtmn_ld(XD, MS, DS)                                                \
    ADR EFX(RXB(XD), RXB(MS),    0x00, K, 2, 1) EMITB(0x7D)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EFX(RMB(XD), RXB(MS),    0x00, K, 2, 1) EMITB(0x7D)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

/* cvn (D = unsigned-int-to-fp S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks) */

#define cvnmx_rr(XD, XS)     /* round towards near */                       \
        cvtmx_rr(W(XD), W(XS))

#define cvnmx_ld(XD, MS, DS) /* round towards near */                       \
        cvtmx_ld(W(XD), W(MS), W(DS))

/* cvt (D = unsigned-int-to-fp S)
 * rounding mode comes from control register (set in FCTRL blocks) */

#define cvtmx_rr(XD, XS)                                                    \
        EFX(RXB(XD), RXB(XS),    0x00, K, 3, 1) EMITB(0x7D)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EFX(RMB(XD), RMB(XS),    0x00, K, 3, 1) EMITB(0x7D)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cvtmx_ld(XD, MS, DS)                                                \
    ADR EFX(RXB(XD), RXB(MS),    0x00, K, 3, 1) EMITB(0x7D)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EFX(RMB(XD), RXB(MS),    0x00, K, 3, 1) EMITB(0x7D)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

/* cuz (D = fp-to-unsigned-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks) */

#define ruzms_rr(XD, XS)     /* round towards zero */                       \
        EVX(RXB(XD), RXB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x03))                                  \
        EVX(RMB(XD), RMB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x03))

#define ruzms_ld(XD, MS, DS) /* round towards zero */                       \
    ADR EVX(RXB(XD), RXB(MS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMITB(0x03))                           \
    ADR EVX(RMB(XD), RXB(MS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMITB(0x03))

#define cuzms_rr(XD, XS)     /* round towards zero */                       \
        EFX(RXB(XD), RXB(XS),    0x00, K, 0, 1) EMITB(0x7C)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EFX(RMB(XD), RMB(XS),    0x00, K, 0, 1) EMITB(0x7C)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cuzms_ld(XD, MS, DS) /* round towards zero */                       \
    ADR EFX(RXB(XD), RXB(MS),    0x00, K, 0, 1) EMITB(0x7C)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EFX(RMB(XD), RXB(MS),    0x00, K, 0, 1) EMITB(0x7C)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

/* cup (D = fp-to-unsigned-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks) */

#define rupms_rr(XD, XS)     /* round towards +inf */                       \
        EVX(RXB(XD), RXB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))                                  \
        EVX(RMB(XD), RMB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x02))

#define rupms_ld(XD, MS, DS) /* round towards +inf */                       \
    ADR EVX(RXB(XD), RXB(MS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMITB(0x02))                           \
    ADR EVX(RMB(XD), RXB(MS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMITB(0x02))

#define cupms_rr(XD, XS)     /* round towards +inf */                       \
        EGX(RXB(XD), RXB(XS),    0x00, 2, 0, 1) EMITB(0x7D)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EGX(RMB(XD), RMB(XS),    0x00, 2, 0, 1) EMITB(0x7D)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cupms_ld(XD, MS, DS) /* round towards +inf */                       \
        movmx_ld(W(XD), W(MS), W(DS))                                       \
        cupms_rr(W(XD), W(XD))

/* cum (D = fp-to-unsigned-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks) */

#define rumms_rr(XD, XS)     /* round towards -inf */                       \
        EVX(RXB(XD), RXB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))                                  \
        EVX(RMB(XD), RMB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x01))

#define rumms_ld(XD, MS, DS) /* round towards -inf */                       \
    ADR EVX(RXB(XD), RXB(MS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMITB(0x01))                           \
    ADR EVX(RMB(XD), RXB(MS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMITB(0x01))

#define cumms_rr(XD, XS)     /* round towards -inf */                       \
        EGX(RXB(XD), RXB(XS),    0x00, 1, 0, 1) EMITB(0x7D)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EGX(RMB(XD), RMB(XS),    0x00, 1, 0, 1) EMITB(0x7D)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cumms_ld(XD, MS, DS) /* round towards -inf */                       \
        movmx_ld(W(XD), W(MS), W(DS))                                       \
        cumms_rr(W(XD), W(XD))

/* cun (D = fp-to-unsigned-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks) */

#define runms_rr(XD, XS)     /* round towards near */                       \
        EVX(RXB(XD), RXB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))                                  \
        EVX(RMB(XD), RMB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x00))

#define runms_ld(XD, MS, DS) /* round towards near */                       \
    ADR EVX(RXB(XD), RXB(MS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMITB(0x00))                           \
    ADR EVX(RMB(XD), RXB(MS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMITB(0x00))

#define cunms_rr(XD, XS)     /* round towards near */                       \
        cutms_rr(W(XD), W(XS))

#define cunms_ld(XD, MS, DS) /* round towards near */                       \
        cutms_ld(W(XD), W(MS), W(DS))

/* cut (D = fp-to-unsigned-int S)
 * rounding mode comes from control register (set in FCTRL blocks) */

#define rudms_rr(XD, XS)                                                    \
        EVX(RXB(XD), RXB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))                                  \
        EVX(RMB(XD), RMB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(0x04))

#define rudms_ld(XD, MS, DS)                                                \
    ADR EVX(RXB(XD), RXB(MS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMITB(0x04))                           \
    ADR EVX(RMB(XD), RXB(MS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMITB(0x04))

#define cutms_rr(XD, XS)                                                    \
        EFX(RXB(XD), RXB(XS),    0x00, K, 0, 1) EMITB(0x7D)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EFX(RMB(XD), RMB(XS),    0x00, K, 0, 1) EMITB(0x7D)                 \
        MRM(REG(XD), MOD(XS), REG(XS))

#define cutms_ld(XD, MS, DS)                                                \
    ADR EFX(RXB(XD), RXB(MS),    0x00, K, 0, 1) EMITB(0x7D)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VAL(DS)), EMPTY)                                 \
    ADR EFX(RMB(XD), RXB(MS),    0x00, K, 0, 1) EMITB(0x7D)                 \
        MRM(REG(XD),    0x02, REG(MS))                                      \
        AUX(SIB(MS), EMITW(VZL(DS)), EMPTY)

/* cur (D = fp-to-unsigned-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks) */

#define rurms_rr(XD, XS, mode)                                              \
        EVX(RXB(XD), RXB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(RT_SIMD_MODE_##mode&3))                 \
        EVX(RMB(XD), RMB(XS),    0x00, K, 0, 3) EMITB(0x08)                 \
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        AUX(EMPTY,   EMPTY,   EMITB(RT_SIMD_MODE_##mode&3))

#define curms_rr(XD, XS, mode)                                              \
        EGX(RXB(XD), RXB(XS), 0x00, RT_SIMD_MODE_##mode&3, 0, 1) EMITB(0x7D)\
        MRM(REG(XD), MOD(XS), REG(XS))                                      \
        EGX(RMB(XD), RMB(XS), 0x00, RT_SIMD_MODE_##mode&3, 0, 1) EMITB(0x7D)\
        MRM(REG(XD), MOD(XS), REG(XS))

/******************************************************************************/
/********************************   INTERNAL   ********************************/
/******************************************************************************/

#endif /* RT_AWEX2 */

#endif /* RT_SIMD_CODE */

#endif /* RT_RTARCH_XHF_512X2V2_H */

/******************************************************************************/
/******************************************************************************/
/******************************************************************************/
