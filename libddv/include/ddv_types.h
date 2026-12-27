#pragma once

#include <stdint.h>
#include <stddef.h>
#include <sys/types.h>

typedef uint8_t u8;    /* 0..255 */
typedef uint16_t u16;  /* 0..65535 */
typedef uint32_t u32;  /* 0..4,294,967,295 */
typedef uint64_t u64;  /* 0..~18,446,744T */

typedef int8_t i8;    /* -128..127 */
typedef int16_t i16;  /* -32768..32767 */
typedef int32_t i32;  /* -2,147,483,648..2,147,483,647 */
typedef int64_t i64;  /* ~-9,223,372T..~9,223,372T */

typedef uintptr_t uptr;  /* 0..UINTPTR_MAX (u32/u64 max) */
typedef intptr_t iptr;   /* INTPTR_MIN..INTPTR_MAX (i32/i64 min/max) */

typedef size_t usize;   /* 0..SIZE_MAX (u32/u64 max) */
typedef ssize_t isize;  /* (-SSIZE_MAX - 1)..SSIZE_MAX (i32/i64 min/max) */
