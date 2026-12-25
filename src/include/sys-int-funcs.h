//
//  file: %sys-int-funcs.h
//  summary: "Integer Datatype Functions"
//  project: "Rebol 3 Interpreter and Run-time (Revolt branch)"
//  homepage: https://github.com/metaeducation/ren-c/
//
//=////////////////////////////////////////////////////////////////////////=//
//
// Copyright 2014 Atronix Engineering, Inc.
// Copyright 2014-2017 Revolt Open Source Contributors
// REBOL is a trademark of REBOL Technologies
//
// See README.md and CREDITS.md for more information.
//
// Licensed under the Lesser GPL, Version 3.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
// https://www.gnu.org/licenses/lgpl-3.0.html
//
//=////////////////////////////////////////////////////////////////////////=//
//
// Overflow-checked integer arithmetic.  Each macro computes `x op y`, stores
// the result through the pointer, and returns true if it overflowed.
//
// 1. GCC (5+) and Clang have type-generic __builtin_add_overflow() and
//    friends.  They take any integer types, and overflow is judged against
//    the type the result pointer points to.  So there's no need to pick an
//    `l` or `ll` variant to match int64_t (which is `long` on Linux but
//    `long long` on macOS and Windows), and no need to cast the result
//    pointer...a cast which would silently accept a pointer to the wrong
//    size of integer.
//
// 2. Compilers without the builtins (MSVC) use the portable shims in
//    %f-int.c.  They're declared unconditionally so the definitions always
//    have a prototype.
//

#ifndef __SYS_INT_FUNCS_H_
#define __SYS_INT_FUNCS_H_

bool shim_i32_add_overflow(int32_t x, int32_t y, int32_t *sum);  // [2]
bool shim_u32_add_overflow(uint32_t x, uint32_t y, uint32_t *sum);
bool shim_i64_add_overflow(int64_t x, int64_t y, int64_t *sum);
bool shim_u64_add_overflow(uint64_t x, uint64_t y, uint64_t *sum);
bool shim_i32_sub_overflow(int32_t x, int32_t y, int32_t *diff);
bool shim_i64_sub_overflow(int64_t x, int64_t y, int64_t *diff);
bool shim_i32_mul_overflow(int32_t x, int32_t y, int32_t *prod);
bool shim_u32_mul_overflow(uint32_t x, uint32_t y, uint32_t *prod);
bool shim_u64_mul_overflow(uint64_t x, uint64_t y, uint64_t *prod);
bool shim_i64_mul_overflow(int64_t x, int64_t y, int64_t *prod);

#if (__has_builtin(__builtin_add_overflow) \
    && __has_builtin(__builtin_sub_overflow) \
    && __has_builtin(__builtin_mul_overflow) \
) || GCC_VERSION_AT_LEAST(5, 1)  // [1]

    #define Add_I32_Overflows(sum,x,y)  __builtin_add_overflow((x), (y), (sum))
    #define Add_U32_Overflows(sum,x,y)  __builtin_add_overflow((x), (y), (sum))
    #define Add_I64_Overflows(sum,x,y)  __builtin_add_overflow((x), (y), (sum))
    #define Add_U64_Overflows(sum,x,y)  __builtin_add_overflow((x), (y), (sum))

    #define Subtract_I32_Overflows(diff,x,y) \
        __builtin_sub_overflow((x), (y), (diff))
    #define Subtract_I64_Overflows(diff,x,y) \
        __builtin_sub_overflow((x), (y), (diff))

    #define Multiply_I32_Overflows(prod,x,y) \
        __builtin_mul_overflow((x), (y), (prod))
    #define Multiply_U32_Overflows(prod,x,y) \
        __builtin_mul_overflow((x), (y), (prod))
    #define Multiply_I64_Overflows(prod,x,y) \
        __builtin_mul_overflow((x), (y), (prod))
    #define Multiply_U64_Overflows(prod,x,y) \
        __builtin_mul_overflow((x), (y), (prod))

#else  // [2]

    #define Add_I32_Overflows(sum,x,y)  shim_i32_add_overflow((x), (y), (sum))
    #define Add_U32_Overflows(sum,x,y)  shim_u32_add_overflow((x), (y), (sum))
    #define Add_I64_Overflows(sum,x,y)  shim_i64_add_overflow((x), (y), (sum))
    #define Add_U64_Overflows(sum,x,y)  shim_u64_add_overflow((x), (y), (sum))

    #define Subtract_I32_Overflows(diff,x,y) \
        shim_i32_sub_overflow((x), (y), (diff))
    #define Subtract_I64_Overflows(diff,x,y) \
        shim_i64_sub_overflow((x), (y), (diff))

    #define Multiply_I32_Overflows(prod,x,y) \
        shim_i32_mul_overflow((x), (y), (prod))
    #define Multiply_U32_Overflows(prod,x,y) \
        shim_u32_mul_overflow((x), (y), (prod))
    #define Multiply_I64_Overflows(prod,x,y) \
        shim_i64_mul_overflow((x), (y), (prod))
    #define Multiply_U64_Overflows(prod,x,y) \
        shim_u64_mul_overflow((x), (y), (prod))

#endif

#endif  // __SYS_INT_FUNCS_H_
