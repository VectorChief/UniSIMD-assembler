/******************************************************************************/
/* Copyright (c) 2013-2026 VectorChief (at github, bitbucket, sourceforge)    */
/* Distributed under the MIT software license, see the accompanying           */
/* file COPYING or http://www.opensource.org/licenses/mit-license.php         */
/******************************************************************************/

#ifndef RT_RTARCH_AHF_SVEX2V1_H
#define RT_RTARCH_AHF_SVEX2V1_H

/******************************************************************************/
/*********************************   LEGEND   *********************************/
/******************************************************************************/

/*
 * rtarch_aHF_SVEx2v1.h: Implementation of AArch64 fp16 SVE instruction pairs.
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

#if (RT_SVEX2 != 0)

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
        orrmk3rr(W(PD), W(PS), W(PS))

#define trumk_rx(PD) /* set to ones */                                      \
        xormk_rr(W(PD), W(PD))                                              \
        notmk_rr(W(PD), W(PD))

#define flsmk_rx(PD) /* set to zero */                                      \
        xormk_rr(W(PD), W(PD))

/* and (G = G & S), (D = S & T) */

#define andmk_rr(PG, PS)                                                    \
        andmk3rr(W(PG), W(PG), W(PS))

#define andmk3rr(PD, PS, PT)                                                \
        EMITW(0x25004000 | MXM(REG(PD), REG(PS), REG(PT)))                  \
        EMITW(0x25004000 | MXM(REP(PD), REP(PS), REP(PT)))

/* orr (G = G | S), (D = S | T) */

#define orrmk_rr(PG, PS)                                                    \
        orrmk3rr(W(PG), W(PG), W(PS))

#define orrmk3rr(PD, PS, PT)                                                \
        EMITW(0x25804000 | MXM(REG(PD), REG(PS), REG(PT)))                  \
        EMITW(0x25804000 | MXM(REP(PD), REP(PS), REP(PT)))

/* xor (G = G ^ S), (D = S ^ T) */

#define xormk_rr(PG, PS)                                                    \
        xormk3rr(W(PG), W(PG), W(PS))

#define xormk3rr(PD, PS, PT)                                                \
        EMITW(0x25004200 | MXM(REG(PD), REG(PS), REG(PT)))                  \
        EMITW(0x25004200 | MXM(REP(PD), REP(PS), REP(PT)))

/* not (G = ~G), (D = ~S) */

#define notmk_rx(PG)                                                        \
        notmk_rr(W(PG), W(PG))

#define notmk_rr(PD, PS)                                                    \
        EMITW(0x25004200 | MXM(REG(PD), REG(PS), 0x00))                     \
        EMITW(0x25004200 | MXM(REP(PD), REP(PS), 0x00))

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
        EMITW(0x65408000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x65408000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define addmsMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65408000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65408000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define addmsPrr(XG, PS, XS)                                                \
        addms4rr(W(XG), W(PS), W(XG), W(XS))

#define addmsPld(XG, PS, MS, DS)                                            \
        addms4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define addms4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65408000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65408000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define addms4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65408000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65408000 | MTM(RYG(XD), TmmM,    REP(PS)))

/* sub (G = G - S), (D = S - T) if (#D != #T) */

#define submsMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x65418000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x65418000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define submsMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65418000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65418000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define submsPrr(XG, PS, XS)                                                \
        subms4rr(W(XG), W(PS), W(XG), W(XS))

#define submsPld(XG, PS, MS, DS)                                            \
        subms4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define subms4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65418000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65418000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define subms4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65418000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65418000 | MTM(RYG(XD), TmmM,    REP(PS)))

/* sbr (G = S - G), (D = T - S) if (#D != #T) */

#define sbrmsMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x65438000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x65438000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define sbrmsMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65438000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65438000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define sbrmsPrr(XG, PS, XS)                                                \
        sbrms4rr(W(XG), W(PS), W(XG), W(XS))

#define sbrmsPld(XG, PS, MS, DS)                                            \
        sbrms4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define sbrms4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65438000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65438000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define sbrms4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65438000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65438000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define sbrms_rr(XG, XS)                                                    \
        sbrms3rr(W(XG), W(XG), W(XS))

#define sbrms_ld(XG, MS, DS)                                                \
        sbrms3ld(W(XG), W(XG), W(MS), W(DS))

#define sbrms3rr(XD, XS, XT)                                                \
        EMITW(0x65400400 | MXM(REG(XD), REG(XT), REG(XS)))                  \
        EMITW(0x65400400 | MXM(RYG(XD), RYG(XT), RYG(XS)))

#define sbrms3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65400400 | MXM(REG(XD), TmmM, REG(XS)))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65400400 | MXM(RYG(XD), TmmM, RYG(XS)))

/* mul (G = G * S), (D = S * T) if (#D != #T) */

#define mulmsMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x65428000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x65428000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define mulmsMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65428000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65428000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define mulmsPrr(XG, PS, XS)                                                \
        mulms4rr(W(XG), W(PS), W(XG), W(XS))

#define mulmsPld(XG, PS, MS, DS)                                            \
        mulms4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define mulms4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65428000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65428000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define mulms4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65428000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65428000 | MTM(RYG(XD), TmmM,    REP(PS)))

/* div (G = G / S), (D = S / T) if (#D != #T) */

#define divmsMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x654D8000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x654D8000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define divmsMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x654D8000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x654D8000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define divmsPrr(XG, PS, XS)                                                \
        divms4rr(W(XG), W(PS), W(XG), W(XS))

#define divmsPld(XG, PS, MS, DS)                                            \
        divms4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define divms4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x654D8000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x654D8000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define divms4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x654D8000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x654D8000 | MTM(RYG(XD), TmmM,    REP(PS)))

/* dvr (G = S / G), (D = T / S) if (#D != #T) */

#define dvrmsMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x654C8000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x654C8000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define dvrmsMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x654C8000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x654C8000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define dvrmsPrr(XG, PS, XS)                                                \
        dvrms4rr(W(XG), W(PS), W(XG), W(XS))

#define dvrmsPld(XG, PS, MS, DS)                                            \
        dvrms4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define dvrms4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x654C8000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x654C8000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define dvrms4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x654C8000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04902000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x654C8000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define dvrms_rr(XG, XS)                                                    \
        EMITW(0x654C8000 | MXM(REG(XG), REG(XS), 0x00))                     \
        EMITW(0x654C8000 | MXM(RYG(XG), RYG(XS), 0x00))

#define dvrms_ld(XG, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x654C8000 | MXM(REG(XG), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x654C8000 | MXM(RYG(XG), TmmM,    0x00))

#define dvrms3rr(XD, XS, XT)                                                \
        movox_rr(W(XD), W(XS))                                              \
        dvrms_rr(W(XD), W(XT))

#define dvrms3ld(XD, XS, MT, DT)                                            \
        movox_rr(W(XD), W(XS))                                              \
        dvrms_ld(W(XD), W(MT), W(DT))

/* sqr (D = sqrt S)
 * accuracy/behavior may vary across supported targets, use accordingly */

#define sqrmsMrr(XD, PS, XS)     /* merging-masking only */                 \
        EMITW(0x654DA000 | MTM(REG(XD), REG(XS), REG(PS)))                  \
        EMITW(0x654DA000 | MTM(RYG(XD), RYG(XS), REP(PS)))

#define sqrmsMld(XD, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x654DA000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x654DA000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define sqrmsPrr(XD, PS, XS)                                                \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x654DA000 | MTM(REG(XD), REG(XS), REG(PS)))                  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x654DA000 | MTM(RYG(XD), RYG(XS), REP(PS)))

#define sqrmsPld(XD, PS, MS, DS)                                            \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04502000 | MTM(REG(XD), TmmM,    REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x654DA000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04502000 | MTM(RYG(XD), TmmM,    REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x654DA000 | MTM(RYG(XD), TmmM,    REP(PS)))

/* fma (G = G + S * T) if (#G != #S && #G != #T) */

#if RT_SIMD_COMPAT_FMA <= 1

#define fmamsMrr(XG, PS, XS, XT)     /* merging-masking only */             \
        EMITW(0x65600000 | MTM(REG(XG), REG(XS), REG(PS)) | REG(XT) << 16)  \
        EMITW(0x65600000 | MTM(RYG(XG), RYG(XS), REP(PS)) | RYG(XT) << 16)

#define fmamsMld(XG, PS, XS, MT, DT) /* merging-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65600000 | MTM(REG(XG), REG(XS), REG(PS)) | TmmM << 16)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65600000 | MTM(RYG(XG), RYG(XS), REP(PS)) | TmmM << 16)

#define fmamsPrr(XG, PS, XS, XT)                                            \
        EMITW(0x04502000 | MTM(REG(XG), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65600000 | MTM(REG(XG), REG(XS), REG(PS)) | REG(XT) << 16)  \
        EMITW(0x04502000 | MTM(RYG(XG), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65600000 | MTM(RYG(XG), RYG(XS), REP(PS)) | RYG(XT) << 16)

#define fmamsPld(XG, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(REG(XG), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65600000 | MTM(REG(XG), REG(XS), REG(PS)) | TmmM << 16)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(RYG(XG), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65600000 | MTM(RYG(XG), RYG(XS), REP(PS)) | TmmM << 16)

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
        EMITW(0x65602000 | MTM(REG(XG), REG(XS), REG(PS)) | REG(XT) << 16)  \
        EMITW(0x65602000 | MTM(RYG(XG), RYG(XS), REP(PS)) | RYG(XT) << 16)

#define fmsmsMld(XG, PS, XS, MT, DT) /* merging-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65602000 | MTM(REG(XG), REG(XS), REG(PS)) | TmmM << 16)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65602000 | MTM(RYG(XG), RYG(XS), REP(PS)) | TmmM << 16)

#define fmsmsPrr(XG, PS, XS, XT)                                            \
        EMITW(0x04502000 | MTM(REG(XG), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65602000 | MTM(REG(XG), REG(XS), REG(PS)) | REG(XT) << 16)  \
        EMITW(0x04502000 | MTM(RYG(XG), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65602000 | MTM(RYG(XG), RYG(XS), REP(PS)) | RYG(XT) << 16)

#define fmsmsPld(XG, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(REG(XG), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x65602000 | MTM(REG(XG), REG(XS), REG(PS)) | TmmM << 16)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(RYG(XG), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x65602000 | MTM(RYG(XG), RYG(XS), REP(PS)) | TmmM << 16)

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
        EMITW(0x65406000 | MXM(REG(PD), REG(XS), REG(XT)))                  \
        EMITW(0x65406000 | MXM(REP(PD), RYG(XS), RYG(XT)))

#define ceqmsPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65406000 | MXM(REG(PD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65406000 | MXM(REP(PD), RYG(XS), TmmM))

#define ceqms4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x65406000 | MXM(REG(PD), REG(XS), REG(XT)) | REG(PS) << 10)  \
        EMITW(0x65406000 | MXM(REP(PD), RYG(XS), RYG(XT)) | REP(PS) << 10)

#define ceqms4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65406000 | MXM(REG(PD), REG(XS), TmmM) | REG(PS) << 10)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65406000 | MXM(REP(PD), RYG(XS), TmmM) | RYG(PS) << 10)

/* cne (D = S != T ? 1 : 0) */

#define cnemsPrr(PD, XS, XT)                                                \
        EMITW(0x65406010 | MXM(REG(PD), REG(XS), REG(XT)))                  \
        EMITW(0x65406010 | MXM(REP(PD), RYG(XS), RYG(XT)))

#define cnemsPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65406010 | MXM(REG(PD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65406010 | MXM(REP(PD), RYG(XS), TmmM))

#define cnems4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x65406010 | MXM(REG(PD), REG(XS), REG(XT)) | REG(PS) << 10)  \
        EMITW(0x65406010 | MXM(REP(PD), RYG(XS), RYG(XT)) | REP(PS) << 10)

#define cnems4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65406010 | MXM(REG(PD), REG(XS), TmmM) | REG(PS) << 10)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65406010 | MXM(REP(PD), RYG(XS), TmmM) | REP(PS) << 10)

/* clt (D = S < T ? 1 : 0) */

#define cltmsPrr(PD, XS, XT)                                                \
        EMITW(0x65404010 | MXM(REG(PD), REG(XT), REG(XS)))                  \
        EMITW(0x65404010 | MXM(REP(PD), RYG(XT), RYG(XS)))

#define cltmsPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404010 | MXM(REG(PD), TmmM,    REG(XS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404010 | MXM(REP(PD), TmmM,    RYG(XS)))

#define cltms4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x65404010 | MXM(REG(PD), REG(XT), REG(XS)) | REG(PS) << 10)  \
        EMITW(0x65404010 | MXM(REP(PD), RYG(XT), RYG(XS)) | REP(PS) << 10)

#define cltms4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404010 | MXM(REG(PD), TmmM,    REG(XS)) | REG(PS) << 10)  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404010 | MXM(REP(PD), TmmM,    RYG(XS)) | REP(PS) << 10)

/* cle (D = S <= T ? 1 : 0) */

#define clemsPrr(PD, XS, XT)                                                \
        EMITW(0x65404000 | MXM(REG(PD), REG(XT), REG(XS)))                  \
        EMITW(0x65404000 | MXM(REP(PD), RYG(XT), RYG(XS)))

#define clemsPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404000 | MXM(REG(PD), TmmM,    REG(XS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404000 | MXM(REP(PD), TmmM,    RYG(XS)))

#define clems4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x65404000 | MXM(REG(PD), REG(XT), REG(XS)) | REG(PS) << 10)  \
        EMITW(0x65404000 | MXM(REP(PD), RYG(XT), RYG(XS)) | REP(PS) << 10)

#define clems4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404000 | MXM(REG(PD), TmmM,    REG(XS)) | REG(PS) << 10)  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404000 | MXM(REP(PD), TmmM,    RYG(XS)) | REP(PS) << 10)

/* cgt (D = S > T ? 1 : 0) */

#define cgtmsPrr(PD, XS, XT)                                                \
        EMITW(0x65404010 | MXM(REG(PD), REG(XS), REG(XT)))                  \
        EMITW(0x65404010 | MXM(REP(PD), RYG(XS), RYG(XT)))

#define cgtmsPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404010 | MXM(REG(PD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404010 | MXM(REP(PD), RYG(XS), TmmM))

#define cgtms4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x65404010 | MXM(REG(PD), REG(XS), REG(XT)) | REG(PS) << 10)  \
        EMITW(0x65404010 | MXM(REP(PD), RYG(XS), RYG(XT)) | REG(PS) << 10)

#define cgtms4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404010 | MXM(REG(PD), REG(XS), TmmM) | REG(PS) << 10)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404010 | MXM(REP(PD), RYG(XS), TmmM) | REP(PS) << 10)

/* cge (D = S >= T ? 1 : 0) */

#define cgemsPrr(PD, XS, XT)                                                \
        EMITW(0x65404000 | MXM(REG(PD), REG(XS), REG(XT)))                  \
        EMITW(0x65404000 | MXM(REP(PD), RYG(XS), RYG(XT)))

#define cgemsPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404000 | MXM(REG(PD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404000 | MXM(REP(PD), RYG(XS), TmmM))

#define cgems4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x65404000 | MXM(REG(PD), REG(XS), REG(XT)) | REG(PS) << 10)  \
        EMITW(0x65404000 | MXM(REP(PD), RYG(XS), RYG(XT)) | REP(PS) << 10)

#define cgems4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404000 | MXM(REG(PD), REG(XS), TmmM) | REG(PS) << 10)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404000 | MXM(REP(PD), RYG(XS), TmmM) | REP(PS) << 10)

/* mxx (D = mask-from-predicate S), (D = predicate-from-mask S) */

#define mmxmx_rr(XD, PS)                                                    \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x0560C000 | MXM(REG(XD), TmmQ,    REG(XD)) | REG(PS) << 10)  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x0560C000 | MXM(RYG(XD), TmmQ,    RYG(XD)) | REP(PS) << 10)

#define mxmmx_rr(PD, XS)                                                    \
        EMITW(0x2440A000 | MXM(REG(PD), REG(XS), TmmQ))                     \
        EMITW(0x2440A000 | MXM(REP(PD), RYG(XS), TmmQ))

/* mxj (jump to lb) if (S satisfies mask condition) - NONE, FULL */

#define mxjmx_rx(PS, mask, lb)   /* destroys Reax, if S == mask jump lb */  \
        EMITW(0x25608000 | MXM(Teax,    REG(PS), 0x00))                     \
        EMITW(0x256C8800 | MXM(Teax,    REP(PS), 0x00))                     \
        xorwxZri(Reax, IM(RT_SIMD_MASK_##mask##16_SVE*RT_SIMD_WIDTH16))     \
        jezxx_lb(lb)

/* mov (D = S), predicated */

#define mxvmx_rr(XD, PS, XS)     /* merging-masking only */                 \
        EMITW(0x0560C000 | MXM(REG(XD), REG(XS), REG(XD)) | REG(PS) << 10)  \
        EMITW(0x0560C000 | MXM(RYG(XD), RYG(XS), RYG(XD)) | REP(PS) << 10)

#define mxvmx_ld(XD, PS, MS, DS) /* zeroing-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS)>>1, C3(DS), EMPTY2)\
        EMITW(0xA4A04000 | MXM(REG(XD), MOD(MS), TDxx) | REG(PS) << 10)     \
        EMITW(0x11000000 | MTM(TDxx,    TDxx,    (0x10 * (RT_SIMD/256))>>1))\
        EMITW(0xA4A04000 | MXM(RYG(XD), MOD(MS), TDxx) | REP(PS) << 10)

#define mxvmx_st(XS, PS, MD, DD) /* merging-masking only */                 \
        AUW(SIB(MD),  EMPTY,  EMPTY,    MOD(MD), VAL(DD)>>1, C3(DD), EMPTY2)\
        EMITW(0xE4A04000 | MXM(REG(XS), MOD(MD), TDxx) | REG(PS) << 10)     \
        EMITW(0x11000000 | MTM(TDxx,    TDxx,    (0x10 * (RT_SIMD/256))>>1))\
        EMITW(0xE4A04000 | MXM(RYG(XS), MOD(MD), TDxx) | REP(PS) << 10)

#define selmx_rr(XD, PS, XS, XT) /* (D = P == 0 ? S : T) */                 \
        EMITW(0x0560C000 | MXM(REG(XD), REG(XT), REG(XS)) | REG(PS) << 10)  \
        EMITW(0x0560C000 | MXM(RYG(XD), RYG(XT), RYG(XS)) | REP(PS) << 10)

#define selmx_ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x0560C000 | MXM(REG(XD), TmmM,    REG(XS)) | REG(PS) << 10)  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x0560C000 | MXM(RYG(XD), TmmM,    RYG(XS)) | REP(PS) << 10)

/* and (G = G & S), (D = S & T) if (#D != #T) */

#define andmxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x045A0000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x045A0000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define andmxMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x045A0000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x045A0000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define andmxPrr(XG, PS, XS)                                                \
        andmx4rr(W(XG), W(PS), W(XG), W(XS))

#define andmxPld(XG, PS, MS, DS)                                            \
        andmx4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define andmx4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x045A0000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x045A0000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define andmx4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x045A0000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x045A0000 | MTM(RYG(XD), TmmM,    REP(PS)))

/* orr (G = G | S), (D = S | T) if (#D != #T) */

#define orrmxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x04580000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x04580000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define orrmxMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04580000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04580000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define orrmxPrr(XG, PS, XS)                                                \
        orrmx4rr(W(XG), W(PS), W(XG), W(XS))

#define orrmxPld(XG, PS, MS, DS)                                            \
        orrmx4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define orrmx4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04580000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04580000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define orrmx4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04580000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04580000 | MTM(RYG(XD), TmmM,    REP(PS)))

/* xor (G = G ^ S), (D = S ^ T) if (#D != #T) */

#define xormxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x04590000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x04590000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define xormxMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04590000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04590000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define xormxPrr(XG, PS, XS)                                                \
        xormx4rr(W(XG), W(PS), W(XG), W(XS))

#define xormxPld(XG, PS, MS, DS)                                            \
        xormx4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define xormx4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04590000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04590000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define xormx4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04590000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04590000 | MTM(RYG(XD), TmmM,    REP(PS)))

/* not (D = ~S) */

#define notmxMrx(XG, PS)         /* merging-masking only */                 \
        notmxMrr(W(XG), W(PS), W(XG))

#define notmxMrr(XD, PS, XS)     /* merging-masking only */                 \
        EMITW(0x045EA000 | MTM(REG(XD), REG(XS), REG(PS)))                  \
        EMITW(0x045EA000 | MTM(RYG(XD), RYG(XS), REP(PS)))

#define notmxPrx(XG, PS)                                                    \
        notmxPrr(W(XG), W(PS), W(XG))

#define notmxPrr(XD, PS, XS)                                                \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x045EA000 | MTM(REG(XD), REG(XS), REG(PS)))                  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x045EA000 | MTM(RYG(XD), RYG(XS), REP(PS)))

/* add (G = G + S), (D = S + T) if (#D != #T) */

#define addmxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x04400000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x04400000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define addmxMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04400000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04400000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define addmxPrr(XG, PS, XS)                                                \
        addmx4rr(W(XG), W(PS), W(XG), W(XS))

#define addmxPld(XG, PS, MS, DS)                                            \
        addmx4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define addmx4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04400000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04400000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define addmx4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04400000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04400000 | MTM(RYG(XD), TmmM,    REP(PS)))

/* sub (G = G - S), (D = S - T) if (#D != #T) */

#define submxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x04410000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x04410000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define submxMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04410000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04410000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define submxPrr(XG, PS, XS)                                                \
        submx4rr(W(XG), W(PS), W(XG), W(XS))

#define submxPld(XG, PS, MS, DS)                                            \
        submx4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define submx4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04410000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04410000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define submx4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04410000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04410000 | MTM(RYG(XD), TmmM,    REP(PS)))

/* sbr (G = S - G), (D = T - S) if (#D != #T) */

#define sbrmxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x04430000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x04430000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define sbrmxMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04430000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04430000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define sbrmxPrr(XG, PS, XS)                                                \
        sbrmx4rr(W(XG), W(PS), W(XG), W(XS))

#define sbrmxPld(XG, PS, MS, DS)                                            \
        sbrmx4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define sbrmx4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04430000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04430000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define sbrmx4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04430000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04430000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define sbrmx_rr(XG, XS)                                                    \
        sbrmx3rr(W(XG), W(XG), W(XS))

#define sbrmx_ld(XG, MS, DS)                                                \
        sbrmx3ld(W(XG), W(XG), W(MS), W(DS))

#define sbrmx3rr(XD, XS, XT)                                                \
        EMITW(0x04600400 | MXM(REG(XD), REG(XT), REG(XS)))                  \
        EMITW(0x04600400 | MXM(RYG(XD), RYG(XT), RYG(XS)))

#define sbrmx3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04600400 | MXM(REG(XD), TmmM, REG(XS)))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04600400 | MXM(RYG(XD), TmmM, RYG(XS)))

/* mul (G = G * S), (D = S * T) if (#D != #T) */

#define mulmxMrr(XG, PS, XS)     /* merging-masking only */                 \
        EMITW(0x04500000 | MTM(REG(XG), REG(XS), REG(PS)))                  \
        EMITW(0x04500000 | MTM(RYG(XG), RYG(XS), REP(PS)))

#define mulmxMld(XG, PS, MS, DS) /* merging-masking only */                 \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04500000 | MTM(REG(XG), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x04500000 | MTM(RYG(XD), TmmM,    REP(PS)))

#define mulmxPrr(XG, PS, XS)                                                \
        mulmx4rr(W(XG), W(PS), W(XG), W(XS))

#define mulmxPld(XG, PS, MS, DS)                                            \
        mulmx4ld(W(XG), W(PS), W(XG), W(MS), W(DS))

#define mulmx4rr(XD, PS, XS, XT)                                            \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04500000 | MTM(REG(XD), REG(XT), REG(PS)))                  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04500000 | MTM(RYG(XD), RYG(XT), REP(PS)))

#define mulmx4ld(XD, PS, XS, MT, DT)                                        \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(REG(XD), REG(XS), REG(PS)) | MOD(PS) << 16)  \
        EMITW(0x04500000 | MTM(REG(XD), TmmM,    REG(PS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x04502000 | MTM(RYG(XD), RYG(XS), REP(PS)) | MOD(PS) << 16)  \
        EMITW(0x04500000 | MTM(RYG(XD), TmmM,    REP(PS)))

/* ceq (D = S == T ? 1 : 0) */

#define ceqmxPrr(PD, XS, XT)                                                \
        EMITW(0x2440A000 | MXM(REG(PD), REG(XS), REG(XT)))                  \
        EMITW(0x2440A000 | MXM(REP(PD), RYG(XS), RYG(XT)))

#define ceqmxPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x2440A000 | MXM(REG(PD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x2440A000 | MXM(REP(PD), RYG(XS), TmmM))

#define ceqmx4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x2440A000 | MXM(REG(PD), REG(XS), REG(XT)) | REG(PS) << 10)  \
        EMITW(0x2440A000 | MXM(REP(PD), RYG(XS), RYG(XT)) | REP(PS) << 10)

#define ceqmx4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x2440A000 | MXM(REG(PD), REG(XS), TmmM) | REG(PS) << 10)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x2440A000 | MXM(REP(PD), RYG(XS), TmmM) | RYG(PS) << 10)

/* cne (D = S != T ? 1 : 0) */

#define cnemxPrr(PD, XS, XT)                                                \
        EMITW(0x2440A010 | MXM(REG(PD), REG(XS), REG(XT)))                  \
        EMITW(0x2440A010 | MXM(REP(PD), RYG(XS), RYG(XT)))

#define cnemxPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x2440A010 | MXM(REG(PD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x2440A010 | MXM(REP(PD), RYG(XS), TmmM))

#define cnemx4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x2440A010 | MXM(REG(PD), REG(XS), REG(XT)) | REG(PS) << 10)  \
        EMITW(0x2440A010 | MXM(REP(PD), RYG(XS), RYG(XT)) | REP(PS) << 10)

#define cnemx4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x2440A010 | MXM(REG(PD), REG(XS), TmmM) | REG(PS) << 10)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x2440A010 | MXM(REP(PD), RYG(XS), TmmM) | REP(PS) << 10)

/* clt (D = S < T ? 1 : 0), unsigned */

#define cltmxPrr(PD, XS, XT)                                                \
        EMITW(0x24400010 | MXM(REG(PD), REG(XT), REG(XS)))                  \
        EMITW(0x24400010 | MXM(REP(PD), RYG(XT), RYG(XS)))

#define cltmxPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24400010 | MXM(REG(PD), TmmM,    REG(XS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24400010 | MXM(REP(PD), TmmM,    RYG(XS)))

#define cltmx4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x24400010 | MXM(REG(PD), REG(XT), REG(XS)) | REG(PS) << 10)  \
        EMITW(0x24400010 | MXM(REP(PD), RYG(XT), RYG(XS)) | REP(PS) << 10)

#define cltmx4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24400010 | MXM(REG(PD), TmmM,    REG(XS)) | REG(PS) << 10)  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24400010 | MXM(REP(PD), TmmM,    RYG(XS)) | REP(PS) << 10)

/* clt (D = S < T ? 1 : 0), signed */

#define cltmnPrr(PD, XS, XT)                                                \
        EMITW(0x24408010 | MXM(REG(PD), REG(XT), REG(XS)))                  \
        EMITW(0x24408010 | MXM(REP(PD), RYG(XT), RYG(XS)))

#define cltmnPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24408010 | MXM(REG(PD), TmmM,    REG(XS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24408010 | MXM(REP(PD), TmmM,    RYG(XS)))

#define cltmn4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x24408010 | MXM(REG(PD), REG(XT), REG(XS)) | REG(PS) << 10)  \
        EMITW(0x24408010 | MXM(REP(PD), RYG(XT), RYG(XS)) | REP(PS) << 10)

#define cltmn4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24408010 | MXM(REG(PD), TmmM,    REG(XS)) | REG(PS) << 10)  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24408010 | MXM(REP(PD), TmmM,    RYG(XS)) | REP(PS) << 10)

/* cle (D = S <= T ? 1 : 0), unsigned */

#define clemxPrr(PD, XS, XT)                                                \
        EMITW(0x24400000 | MXM(REG(PD), REG(XT), REG(XS)))                  \
        EMITW(0x24400000 | MXM(REP(PD), RYG(XT), RYG(XS)))

#define clemxPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24400000 | MXM(REG(PD), TmmM,    REG(XS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24400000 | MXM(REP(PD), TmmM,    RYG(XS)))

#define clemx4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x24400000 | MXM(REG(PD), REG(XT), REG(XS)) | REG(PS) << 10)  \
        EMITW(0x24400000 | MXM(REP(PD), RYG(XT), RYG(XS)) | REP(PS) << 10)

#define clemx4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24400000 | MXM(REG(PD), TmmM,    REG(XS)) | REG(PS) << 10)  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24400000 | MXM(REP(PD), TmmM,    RYG(XS)) | REP(PS) << 10)

/* cle (D = S <= T ? 1 : 0), signed */

#define clemnPrr(PD, XS, XT)                                                \
        EMITW(0x24408000 | MXM(REG(PD), REG(XT), REG(XS)))                  \
        EMITW(0x24408000 | MXM(REP(PD), RYG(XT), RYG(XS)))

#define clemnPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24408000 | MXM(REG(PD), TmmM,    REG(XS)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24408000 | MXM(REP(PD), TmmM,    RYG(XS)))

#define clemn4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x24408000 | MXM(REG(PD), REG(XT), REG(XS)) | REG(PS) << 10)  \
        EMITW(0x24408000 | MXM(REP(PD), RYG(XT), RYG(XS)) | REP(PS) << 10)

#define clemn4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24408000 | MXM(REG(PD), TmmM,    REG(XS)) | REG(PS) << 10)  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24408000 | MXM(REP(PD), TmmM,    RYG(XS)) | REP(PS) << 10)

/* cgt (D = S > T ? 1 : 0), unsigned */

#define cgtmxPrr(PD, XS, XT)                                                \
        EMITW(0x24400010 | MXM(REG(PD), REG(XS), REG(XT)))                  \
        EMITW(0x24400010 | MXM(REP(PD), RYG(XS), RYG(XT)))

#define cgtmxPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24400010 | MXM(REG(PD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24400010 | MXM(REP(PD), RYG(XS), TmmM))

#define cgtmx4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x24400010 | MXM(REG(PD), REG(XS), REG(XT)) | REG(PS) << 10)  \
        EMITW(0x24400010 | MXM(REP(PD), RYG(XS), RYG(XT)) | REG(PS) << 10)

#define cgtmx4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24400010 | MXM(REG(PD), REG(XS), TmmM) | REG(PS) << 10)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24400010 | MXM(REP(PD), RYG(XS), TmmM) | REP(PS) << 10)

/* cgt (D = S > T ? 1 : 0), signed */

#define cgtmnPrr(PD, XS, XT)                                                \
        EMITW(0x24408010 | MXM(REG(PD), REG(XS), REG(XT)))                  \
        EMITW(0x24408010 | MXM(REP(PD), RYG(XS), RYG(XT)))

#define cgtmnPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24408010 | MXM(REG(PD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24408010 | MXM(REP(PD), RYG(XS), TmmM))

#define cgtmn4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x24408010 | MXM(REG(PD), REG(XS), REG(XT)) | REG(PS) << 10)  \
        EMITW(0x24408010 | MXM(REP(PD), RYG(XS), RYG(XT)) | REG(PS) << 10)

#define cgtmn4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24408010 | MXM(REG(PD), REG(XS), TmmM) | REG(PS) << 10)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24408010 | MXM(REP(PD), RYG(XS), TmmM) | REP(PS) << 10)

/* cge (D = S >= T ? 1 : 0), unsigned */

#define cgemxPrr(PD, XS, XT)                                                \
        EMITW(0x24400000 | MXM(REG(PD), REG(XS), REG(XT)))                  \
        EMITW(0x24400000 | MXM(REP(PD), RYG(XS), RYG(XT)))

#define cgemxPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24400000 | MXM(REG(PD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24400000 | MXM(REP(PD), RYG(XS), TmmM))

#define cgemx4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x24400000 | MXM(REG(PD), REG(XS), REG(XT)) | REG(PS) << 10)  \
        EMITW(0x24400000 | MXM(REP(PD), RYG(XS), RYG(XT)) | REP(PS) << 10)

#define cgemx4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24400000 | MXM(REG(PD), REG(XS), TmmM) | REG(PS) << 10)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24400000 | MXM(REP(PD), RYG(XS), TmmM) | REP(PS) << 10)

/* cge (D = S >= T ? 1 : 0), signed */

#define cgemnPrr(PD, XS, XT)                                                \
        EMITW(0x24408000 | MXM(REG(PD), REG(XS), REG(XT)))                  \
        EMITW(0x24408000 | MXM(REP(PD), RYG(XS), RYG(XT)))

#define cgemnPld(PD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24408000 | MXM(REG(PD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24408000 | MXM(REP(PD), RYG(XS), TmmM))

#define cgemn4rr(PD, PS, XS, XT)     /* zeroing-masking only */             \
        EMITW(0x24408000 | MXM(REG(PD), REG(XS), REG(XT)) | REG(PS) << 10)  \
        EMITW(0x24408000 | MXM(REP(PD), RYG(XS), RYG(XT)) | REP(PS) << 10)

#define cgemn4ld(PD, PS, XS, MT, DT) /* zeroing-masking only */             \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24408000 | MXM(REG(PD), REG(XS), TmmM) | REG(PS) << 10)     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x24408000 | MXM(REP(PD), RYG(XS), TmmM) | REP(PS) << 10)

/******************************************************************************/
/**********************************   SIMD   **********************************/
/******************************************************************************/

/* elm (D = S), store first SIMD element with natural alignment
 * allows to decouple scalar subset from SIMD where appropriate */

#define elmmx_st(XS, MD, DD) /* 1st elem as in mem with SIMD load/store */  \
        movns_st(W(XS), W(MD), W(DD))

/*************   packed half-precision floating-point arithmetic   ************/

/* neg (G = -G), (D = -S) */

#define negms_rx(XG)                                                        \
        negms_rr(W(XG), W(XG))

#define negms_rr(XD, XS)                                                    \
        EMITW(0x045DA000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x045DA000 | MXM(RYG(XD), RYG(XS), 0x00))

/* add (G = G + S), (D = S + T) if (#D != #T) */

#define addms_rr(XG, XS)                                                    \
        addms3rr(W(XG), W(XG), W(XS))

#define addms_ld(XG, MS, DS)                                                \
        addms3ld(W(XG), W(XG), W(MS), W(DS))

#define addms3rr(XD, XS, XT)                                                \
        EMITW(0x65400000 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x65400000 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define addms3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65400000 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65400000 | MXM(RYG(XD), RYG(XS), TmmM))

/* sub (G = G - S), (D = S - T) if (#D != #T) */

#define subms_rr(XG, XS)                                                    \
        subms3rr(W(XG), W(XG), W(XS))

#define subms_ld(XG, MS, DS)                                                \
        subms3ld(W(XG), W(XG), W(MS), W(DS))

#define subms3rr(XD, XS, XT)                                                \
        EMITW(0x65400400 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x65400400 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define subms3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65400400 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65400400 | MXM(RYG(XD), RYG(XS), TmmM))

/* mul (G = G * S), (D = S * T) if (#D != #T) */

#define mulms_rr(XG, XS)                                                    \
        mulms3rr(W(XG), W(XG), W(XS))

#define mulms_ld(XG, MS, DS)                                                \
        mulms3ld(W(XG), W(XG), W(MS), W(DS))

#define mulms3rr(XD, XS, XT)                                                \
        EMITW(0x65400800 | MXM(REG(XD), REG(XS), REG(XT)))                  \
        EMITW(0x65400800 | MXM(RYG(XD), RYG(XS), RYG(XT)))

#define mulms3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65400800 | MXM(REG(XD), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65400800 | MXM(RYG(XD), RYG(XS), TmmM))

/* div (G = G / S), (D = S / T) if (#D != #T) */

#define divms_rr(XG, XS)                                                    \
        EMITW(0x654D8000 | MXM(REG(XG), REG(XS), 0x00))                     \
        EMITW(0x654D8000 | MXM(RYG(XG), RYG(XS), 0x00))

#define divms_ld(XG, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x654D8000 | MXM(REG(XG), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x654D8000 | MXM(RYG(XG), TmmM,    0x00))

#define divms3rr(XD, XS, XT)                                                \
        movmx_rr(W(XD), W(XS))                                              \
        divms_rr(W(XD), W(XT))

#define divms3ld(XD, XS, MT, DT)                                            \
        movmx_rr(W(XD), W(XS))                                              \
        divms_ld(W(XD), W(MT), W(DT))

/* sqr (D = sqrt S)
 * accuracy/behavior may vary across supported targets, use accordingly */

#define sqrms_rr(XD, XS)                                                    \
        EMITW(0x654DA000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x654DA000 | MXM(RYG(XD), RYG(XS), 0x00))

#define sqrms_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x654DA000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x654DA000 | MXM(RYG(XD), TmmM,    0x00))

/* rcp (D = 1.0 / S)
 * accuracy/behavior may vary across supported targets, use accordingly */

#define rcems_rr(XD, XS)                                                    \
        EMITW(0x654E3000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x654E3000 | MXM(RYG(XD), RYG(XS), 0x00))

#define rcsms_rr(XG, XS) /* destroys XS */                                  \
        EMITW(0x65401800 | MXM(REG(XS), REG(XS), REG(XG)))                  \
        EMITW(0x65400800 | MXM(REG(XG), REG(XG), REG(XS)))                  \
        EMITW(0x65401800 | MXM(RYG(XS), RYG(XS), RYG(XG)))                  \
        EMITW(0x65400800 | MXM(RYG(XG), RYG(XG), RYG(XS)))

/* rsq (D = 1.0 / sqrt S)
 * accuracy/behavior may vary across supported targets, use accordingly */

#define rsems_rr(XD, XS)                                                    \
        EMITW(0x654F3000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x654F3000 | MXM(RYG(XD), RYG(XS), 0x00))

#define rssms_rr(XG, XS) /* destroys XS */                                  \
        EMITW(0x65400800 | MXM(REG(XS), REG(XS), REG(XG)))                  \
        EMITW(0x65401C00 | MXM(REG(XS), REG(XS), REG(XG)))                  \
        EMITW(0x65400800 | MXM(REG(XG), REG(XG), REG(XS)))                  \
        EMITW(0x65400800 | MXM(RYG(XS), RYG(XS), RYG(XG)))                  \
        EMITW(0x65401C00 | MXM(RYG(XS), RYG(XS), RYG(XG)))                  \
        EMITW(0x65400800 | MXM(RYG(XG), RYG(XG), RYG(XS)))

/* fma (G = G + S * T) if (#G != #S && #G != #T) */

#define fmams_rr(XG, XS, XT)                                                \
        EMITW(0x65600000 | MXM(REG(XG), REG(XS), REG(XT)))                  \
        EMITW(0x65600000 | MXM(RYG(XG), RYG(XS), RYG(XT)))

#define fmams_ld(XG, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65600000 | MXM(REG(XG), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65600000 | MXM(RYG(XG), RYG(XS), TmmM))

/* fms (G = G - S * T) if (#G != #S && #G != #T) */

#define fmsms_rr(XG, XS, XT)                                                \
        EMITW(0x65602000 | MXM(REG(XG), REG(XS), REG(XT)))                  \
        EMITW(0x65602000 | MXM(RYG(XG), RYG(XS), RYG(XT)))

#define fmsms_ld(XG, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65602000 | MXM(REG(XG), REG(XS), TmmM))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65602000 | MXM(RYG(XG), RYG(XS), TmmM))

/**************   packed half-precision floating-point compare   **************/

/* min (G = G < S ? G : S), (D = S < T ? S : T) if (#D != #T) */

#define minms_rr(XG, XS)                                                    \
        EMITW(0x65478000 | MXM(REG(XG), REG(XS), 0x00))                     \
        EMITW(0x65478000 | MXM(RYG(XG), RYG(XS), 0x00))

#define minms_ld(XG, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65478000 | MXM(REG(XG), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65478000 | MXM(RYG(XG), TmmM,    0x00))

#define minms3rr(XD, XS, XT)                                                \
        movmx_rr(W(XD), W(XS))                                              \
        minms_rr(W(XD), W(XT))

#define minms3ld(XD, XS, MT, DT)                                            \
        movmx_rr(W(XD), W(XS))                                              \
        minms_ld(W(XD), W(MT), W(DT))

/* max (G = G > S ? G : S), (D = S > T ? S : T) if (#D != #T) */

#define maxms_rr(XG, XS)                                                    \
        EMITW(0x65468000 | MXM(REG(XG), REG(XS), 0x00))                     \
        EMITW(0x65468000 | MXM(RYG(XG), RYG(XS), 0x00))

#define maxms_ld(XG, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65468000 | MXM(REG(XG), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x65468000 | MXM(RYG(XG), TmmM,    0x00))

#define maxms3rr(XD, XS, XT)                                                \
        movmx_rr(W(XD), W(XS))                                              \
        maxms_rr(W(XD), W(XT))

#define maxms3ld(XD, XS, MT, DT)                                            \
        movmx_rr(W(XD), W(XS))                                              \
        maxms_ld(W(XD), W(MT), W(DT))

/* ceq (G = G == S ? -1 : 0), (D = S == T ? -1 : 0) if (#D != #T) */

#define ceqms_rr(XG, XS)                                                    \
        ceqms3rr(W(XG), W(XG), W(XS))

#define ceqms_ld(XG, MS, DS)                                                \
        ceqms3ld(W(XG), W(XG), W(MS), W(DS))

#define ceqms3rr(XD, XS, XT)                                                \
        EMITW(0x65406000 | MXM(0x01,    REG(XS), REG(XT)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x0560C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x65406000 | MXM(0x01,    RYG(XS), RYG(XT)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x0560C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

#define ceqms3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65406000 | MXM(0x01,    REG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x0560C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65406000 | MXM(0x01,    RYG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x0560C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

/* cne (G = G != S ? -1 : 0), (D = S != T ? -1 : 0) if (#D != #T) */

#define cnems_rr(XG, XS)                                                    \
        cnems3rr(W(XG), W(XG), W(XS))

#define cnems_ld(XG, MS, DS)                                                \
        cnems3ld(W(XG), W(XG), W(MS), W(DS))

#define cnems3rr(XD, XS, XT)                                                \
        EMITW(0x65406010 | MXM(0x01,    REG(XS), REG(XT)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x0560C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x65406010 | MXM(0x01,    RYG(XS), RYG(XT)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x0560C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

#define cnems3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65406010 | MXM(0x01,    REG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x0560C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65406010 | MXM(0x01,    RYG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x0560C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

/* clt (G = G < S ? -1 : 0), (D = S < T ? -1 : 0) if (#D != #T) */

#define cltms_rr(XG, XS)                                                    \
        cltms3rr(W(XG), W(XG), W(XS))

#define cltms_ld(XG, MS, DS)                                                \
        cltms3ld(W(XG), W(XG), W(MS), W(DS))

#define cltms3rr(XD, XS, XT)                                                \
        EMITW(0x65404010 | MXM(0x01,    REG(XT), REG(XS)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x0560C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x65404010 | MXM(0x01,    RYG(XT), RYG(XS)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x0560C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

#define cltms3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404010 | MXM(0x01,    TmmM,    REG(XS)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x0560C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404010 | MXM(0x01,    TmmM,    RYG(XS)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x0560C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

/* cle (G = G <= S ? -1 : 0), (D = S <= T ? -1 : 0) if (#D != #T) */

#define clems_rr(XG, XS)                                                    \
        clems3rr(W(XG), W(XG), W(XS))

#define clems_ld(XG, MS, DS)                                                \
        clems3ld(W(XG), W(XG), W(MS), W(DS))

#define clems3rr(XD, XS, XT)                                                \
        EMITW(0x65404000 | MXM(0x01,    REG(XT), REG(XS)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x0560C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x65404000 | MXM(0x01,    RYG(XT), RYG(XS)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x0560C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

#define clems3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404000 | MXM(0x01,    TmmM,    REG(XS)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x0560C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404000 | MXM(0x01,    TmmM,    RYG(XS)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x0560C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

/* cgt (G = G > S ? -1 : 0), (D = S > T ? -1 : 0) if (#D != #T) */

#define cgtms_rr(XG, XS)                                                    \
        cgtms3rr(W(XG), W(XG), W(XS))

#define cgtms_ld(XG, MS, DS)                                                \
        cgtms3ld(W(XG), W(XG), W(MS), W(DS))

#define cgtms3rr(XD, XS, XT)                                                \
        EMITW(0x65404010 | MXM(0x01,    REG(XS), REG(XT)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x0560C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x65404010 | MXM(0x01,    RYG(XS), RYG(XT)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x0560C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

#define cgtms3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404010 | MXM(0x01,    REG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x0560C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404010 | MXM(0x01,    RYG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x0560C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

/* cge (G = G >= S ? -1 : 0), (D = S >= T ? -1 : 0) if (#D != #T) */

#define cgems_rr(XG, XS)                                                    \
        cgems3rr(W(XG), W(XG), W(XS))

#define cgems_ld(XG, MS, DS)                                                \
        cgems3ld(W(XG), W(XG), W(MS), W(DS))

#define cgems3rr(XD, XS, XT)                                                \
        EMITW(0x65404000 | MXM(0x01,    REG(XS), REG(XT)))                  \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x0560C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x65404000 | MXM(0x01,    RYG(XS), RYG(XT)))                  \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x0560C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

#define cgems3ld(XD, XS, MT, DT)                                            \
        AUW(SIB(MT),  EMPTY,  EMPTY,    MOD(MT), VAL(DT), A1(DT), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VAL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404000 | MXM(0x01,    REG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(REG(XD), REG(XD), REG(XD)))                  \
        EMITW(0x0560C400 | MXM(REG(XD), TmmQ,    REG(XD)))                  \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MT), VZL(DT), B3(DT), K1(DT)))  \
        EMITW(0x65404000 | MXM(0x01,    RYG(XS), TmmM))                     \
        EMITW(0x04A03000 | MXM(RYG(XD), RYG(XD), RYG(XD)))                  \
        EMITW(0x0560C400 | MXM(RYG(XD), TmmQ,    RYG(XD)))

/* mkj (jump to lb) if (S satisfies mask condition) */

    /* mkj for half-precision is defined in corresponding HB_SVE header */

/**************   packed half-precision floating-point convert   **************/

/* cvz (D = fp-to-signed-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks) */

#define rnzms_rr(XD, XS)     /* round towards zero */                       \
        EMITW(0x6543A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6543A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define rnzms_ld(XD, MS, DS) /* round towards zero */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6543A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6543A000 | MXM(RYG(XD), TmmM,    0x00))

#define cvzms_rr(XD, XS)     /* round towards zero */                       \
        EMITW(0x655AA000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x655AA000 | MXM(RYG(XD), RYG(XS), 0x00))

#define cvzms_ld(XD, MS, DS) /* round towards zero */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x655AA000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x655AA000 | MXM(RYG(XD), TmmM,    0x00))

/* cvp (D = fp-to-signed-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks) */

#define rnpms_rr(XD, XS)     /* round towards +inf */                       \
        EMITW(0x6541A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6541A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define rnpms_ld(XD, MS, DS) /* round towards +inf */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6541A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6541A000 | MXM(RYG(XD), TmmM,    0x00))

#define cvpms_rr(XD, XS)     /* round towards +inf */                       \
        rnpms_rr(W(XD), W(XS))                                              \
        cvzms_rr(W(XD), W(XD))

#define cvpms_ld(XD, MS, DS) /* round towards +inf */                       \
        rnpms_ld(W(XD), W(MS), W(DS))                                       \
        cvzms_rr(W(XD), W(XD))

/* cvm (D = fp-to-signed-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks) */

#define rnmms_rr(XD, XS)     /* round towards -inf */                       \
        EMITW(0x6542A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6542A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define rnmms_ld(XD, MS, DS) /* round towards -inf */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6542A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6542A000 | MXM(RYG(XD), TmmM,    0x00))

#define cvmms_rr(XD, XS)     /* round towards -inf */                       \
        rnmms_rr(W(XD), W(XS))                                              \
        cvzms_rr(W(XD), W(XD))

#define cvmms_ld(XD, MS, DS) /* round towards -inf */                       \
        rnmms_ld(W(XD), W(MS), W(DS))                                       \
        cvzms_rr(W(XD), W(XD))

/* cvn (D = fp-to-signed-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks) */

#define rnnms_rr(XD, XS)     /* round towards near */                       \
        EMITW(0x6540A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6540A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define rnnms_ld(XD, MS, DS) /* round towards near */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6540A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6540A000 | MXM(RYG(XD), TmmM,    0x00))

#define cvnms_rr(XD, XS)     /* round towards near */                       \
        rnnms_rr(W(XD), W(XS))                                              \
        cvzms_rr(W(XD), W(XD))

#define cvnms_ld(XD, MS, DS) /* round towards near */                       \
        rnnms_ld(W(XD), W(MS), W(DS))                                       \
        cvzms_rr(W(XD), W(XD))

/* cvt (D = fp-to-signed-int S)
 * rounding mode comes from control register (set in FCTRL blocks) */

#define rndms_rr(XD, XS)                                                    \
        EMITW(0x6547A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6547A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define rndms_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6547A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6547A000 | MXM(RYG(XD), TmmM,    0x00))

#define cvtms_rr(XD, XS)                                                    \
        rndms_rr(W(XD), W(XS))                                              \
        cvzms_rr(W(XD), W(XD))

#define cvtms_ld(XD, MS, DS)                                                \
        rndms_ld(W(XD), W(MS), W(DS))                                       \
        cvzms_rr(W(XD), W(XD))

/* cvr (D = fp-to-signed-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks) */

#define rnrms_rr(XD, XS, mode)                                              \
        EMITW(0x6540A000 | MXM(REG(XD), REG(XS), 0x00) |                    \
                                        RT_SIMD_MODE_##mode << 16)          \
        EMITW(0x6540A000 | MXM(RYG(XD), RYG(XS), 0x00) |                    \
                                        RT_SIMD_MODE_##mode << 16)

#define cvrms_rr(XD, XS, mode)                                              \
        rnrms_rr(W(XD), W(XS), mode)                                        \
        cvzms_rr(W(XD), W(XD))

/* cvn (D = signed-int-to-fp S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks) */

#define cvnmn_rr(XD, XS)     /* round towards near */                       \
        cvtmn_rr(W(XD), W(XS))

#define cvnmn_ld(XD, MS, DS) /* round towards near */                       \
        cvtmn_ld(W(XD), W(MS), W(DS))

/* cvt (D = signed-int-to-fp S)
 * rounding mode comes from control register (set in FCTRL blocks) */

#define cvtmn_rr(XD, XS)                                                    \
        EMITW(0x6552A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6552A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define cvtmn_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6552A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6552A000 | MXM(RYG(XD), TmmM,    0x00))

/* cvn (D = unsigned-int-to-fp S)
 * rounding mode encoded directly (cannot be used in FCTRL blocks) */

#define cvnmx_rr(XD, XS)     /* round towards near */                       \
        cvtmx_rr(W(XD), W(XS))

#define cvnmx_ld(XD, MS, DS) /* round towards near */                       \
        cvtmx_ld(W(XD), W(MS), W(DS))

/* cvt (D = unsigned-int-to-fp S)
 * rounding mode comes from control register (set in FCTRL blocks) */

#define cvtmx_rr(XD, XS)                                                    \
        EMITW(0x6553A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6553A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define cvtmx_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6553A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6553A000 | MXM(RYG(XD), TmmM,    0x00))

/* cuz (D = fp-to-unsigned-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks) */

#define ruzms_rr(XD, XS)     /* round towards zero */                       \
        EMITW(0x6543A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6543A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define ruzms_ld(XD, MS, DS) /* round towards zero */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6543A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6543A000 | MXM(RYG(XD), TmmM,    0x00))

#define cuzms_rr(XD, XS)     /* round towards zero */                       \
        EMITW(0x655BA000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x655BA000 | MXM(RYG(XD), RYG(XS), 0x00))

#define cuzms_ld(XD, MS, DS) /* round towards zero */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x655BA000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x655BA000 | MXM(RYG(XD), TmmM,    0x00))

/* cup (D = fp-to-unsigned-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks) */

#define rupms_rr(XD, XS)     /* round towards +inf */                       \
        EMITW(0x6541A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6541A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define rupms_ld(XD, MS, DS) /* round towards +inf */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6541A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6541A000 | MXM(RYG(XD), TmmM,    0x00))

#define cupms_rr(XD, XS)     /* round towards +inf */                       \
        rupms_rr(W(XD), W(XS))                                              \
        cuzms_rr(W(XD), W(XD))

#define cupms_ld(XD, MS, DS) /* round towards +inf */                       \
        rupms_ld(W(XD), W(MS), W(DS))                                       \
        cuzms_rr(W(XD), W(XD))

/* cum (D = fp-to-unsigned-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks) */

#define rumms_rr(XD, XS)     /* round towards -inf */                       \
        EMITW(0x6542A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6542A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define rumms_ld(XD, MS, DS) /* round towards -inf */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6542A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6542A000 | MXM(RYG(XD), TmmM,    0x00))

#define cumms_rr(XD, XS)     /* round towards -inf */                       \
        rumms_rr(W(XD), W(XS))                                              \
        cuzms_rr(W(XD), W(XD))

#define cumms_ld(XD, MS, DS) /* round towards -inf */                       \
        rumms_ld(W(XD), W(MS), W(DS))                                       \
        cuzms_rr(W(XD), W(XD))

/* cun (D = fp-to-unsigned-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks) */

#define runms_rr(XD, XS)     /* round towards near */                       \
        EMITW(0x6540A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6540A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define runms_ld(XD, MS, DS) /* round towards near */                       \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6540A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6540A000 | MXM(RYG(XD), TmmM,    0x00))

#define cunms_rr(XD, XS)     /* round towards near */                       \
        runms_rr(W(XD), W(XS))                                              \
        cuzms_rr(W(XD), W(XD))

#define cunms_ld(XD, MS, DS) /* round towards near */                       \
        runms_ld(W(XD), W(MS), W(DS))                                       \
        cuzms_rr(W(XD), W(XD))

/* cut (D = fp-to-unsigned-int S)
 * rounding mode comes from control register (set in FCTRL blocks) */

#define rudms_rr(XD, XS)                                                    \
        EMITW(0x6547A000 | MXM(REG(XD), REG(XS), 0x00))                     \
        EMITW(0x6547A000 | MXM(RYG(XD), RYG(XS), 0x00))

#define rudms_ld(XD, MS, DS)                                                \
        AUW(SIB(MS),  EMPTY,  EMPTY,    MOD(MS), VAL(DS), A1(DS), EMPTY2)   \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VAL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6547A000 | MXM(REG(XD), TmmM,    0x00))                     \
        EMITW(0x85804000 | MPM(TmmM,    MOD(MS), VZL(DS), B3(DS), K1(DS)))  \
        EMITW(0x6547A000 | MXM(RYG(XD), TmmM,    0x00))

#define cutms_rr(XD, XS)                                                    \
        rudms_rr(W(XD), W(XS))                                              \
        cuzms_rr(W(XD), W(XD))

#define cutms_ld(XD, MS, DS)                                                \
        rudms_ld(W(XD), W(MS), W(DS))                                       \
        cuzms_rr(W(XD), W(XD))

/* cur (D = fp-to-unsigned-int S)
 * rounding mode is encoded directly (can be used in FCTRL blocks) */

#define rurms_rr(XD, XS, mode)                                              \
        EMITW(0x6540A000 | MXM(REG(XD), REG(XS), 0x00) |                    \
                                        RT_SIMD_MODE_##mode << 16)          \
        EMITW(0x6540A000 | MXM(RYG(XD), RYG(XS), 0x00) |                    \
                                        RT_SIMD_MODE_##mode << 16)

#define curms_rr(XD, XS, mode)                                              \
        rurms_rr(W(XD), W(XS), mode)                                        \
        cuzms_rr(W(XD), W(XD))

/******************************************************************************/
/********************************   INTERNAL   ********************************/
/******************************************************************************/

#endif /* RT_SVEX2 */

#endif /* RT_SIMD_CODE */

#endif /* RT_RTARCH_AHF_SVEX2V1_H */

/******************************************************************************/
/******************************************************************************/
/******************************************************************************/
