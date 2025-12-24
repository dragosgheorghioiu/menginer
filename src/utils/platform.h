#ifndef PLATFORM_H
#define PLATFORM_H

#include <stddef.h>
#include <stdint.h>

// integer types
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef size_t usize;

typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;
typedef ptrdiff_t isize;

// floating types
typedef float f32;
typedef double f64;

// array types
typedef struct u8_array_
{
    u8 *buf;
    usize count;
} u8_array;

typedef struct u16_array_
{
    u16 *buf;
    usize count;
} u16_array;

typedef struct u32_array_
{
    u32 *buf;
    usize count;
} u32_array;

typedef struct u64_array_
{
    u64 *buf;
    usize count;
} u64_array;

typedef struct usize_array_
{
    usize *buf;
    usize count;
} usize_array;

typedef struct i8_array_
{
    i8 *buf;
    usize count;
} i8_array;

typedef struct i16_array_
{
    i16 *buf;
    usize count;
} i16_array;

typedef struct i32_array_
{
    i32 *buf;
    usize count;
} i32_array;

typedef struct i64_array_
{
    i64 *buf;
    isize count;
} i64_array;

typedef struct isize_array_
{
    isize *buf;
    usize count;
} isize_array;

typedef struct isize_array_
{
    isize *buf;
    usize count;
} isize_array;

typedef struct f32_array_
{
    f32 *buf;
    usize count;
} f32_array;

typedef struct f64_array_
{
    f64 *buf;
    usize count;
} f64_array;

// code base keywords
#define internal static
#define global_variable static
#define local_persist static

// units
#define KB(n)  (((u64)(n)) << 10)
#define MB(n)  (((u64)(n)) << 20)
#define GB(n)  (((u64)(n)) << 30)
#define TB(n)  (((u64)(n)) << 40)


// clamps
#define MIN(A,B) (((A)<(B))?(A):(B))
#define MAX(A,B) (((A)>(B))?(A):(B))
#define CLAMP_TOP(A,X) Min(A,X)
#define CLAMP_BOT(X,B) Max(X,B)
#define CLAMP(A,X,B) (((X)<(A))?(A):((X)>(B))?(B):(X))

#endif // PLATFORM_H
