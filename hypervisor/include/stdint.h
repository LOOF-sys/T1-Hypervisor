typedef signed char     int8_t; // optional
typedef signed short     int16_t; // optional
typedef signed int     int32_t; // optional
typedef signed long long     int64_t; // optional
typedef void       intN_t; // optional, see description

typedef signed char     int_fast8_t;
typedef signed short     int_fast16_t;
typedef signed int     int_fast32_t;
typedef signed long long     int_fast64_t;
typedef void       int_fastN_t; // optional, see description

typedef signed char     int_least8_t;
typedef signed short     int_least16_t;
typedef signed int     int_least32_t;
typedef signed long long     int_least64_t;
typedef void       int_leastN_t; // optional, see description

typedef signed long long int     intmax_t;
typedef signed long long     intptr_t; // optional

typedef unsigned char   uint8_t; // optional
typedef unsigned short   uint16_t; // optional
typedef unsigned int   uint32_t; // optional
typedef unsigned long long   uint64_t; // optional
typedef void       uintN_t; // optional, see description

typedef unsigned char   uint_fast8_t;
typedef unsigned short   uint_fast16_t;
typedef unsigned int   uint_fast32_t;
typedef unsigned long long   uint_fast64_t;
typedef void       uint_fastN_t; // optional, see description

typedef unsigned char   uint_least8_t;
typedef unsigned short   uint_least16_t;
typedef unsigned int   uint_least32_t;
typedef unsigned long long   uint_least64_t;
typedef void       uint_leastN_t; // optional, see description

typedef unsigned long long int   uintmax_t;
typedef unsigned long long   uintptr_t; // optional

#define __undefined__ 0

#define INTN_MIN         (0xffffffffl)
#define INTN_MAX         (0x7fffffffl)
#define UINTN_MAX        (0xfffffffful)

#define INT_FASTN_MIN    __undefined__
#define INT_FASTN_MAX    __undefined__
#define UINT_FASTN_MAX   __undefined__

#define INT_LEASTN_MIN   __undefined__
#define INT_LEASTN_MAX   __undefined__
#define UINT_LEASTN_MAX  __undefined__

#define INTMAX_MIN       (~0ll)
#define INTMAX_MAX       (0x7fffffffffffffff)
#define UINTMAX_MAX      (~0ull)

#define INTPTR_MIN       (~0ull)        // optional
#define INTPTR_MAX       (0x7fffffffffffffff)        // optional
#define UINTPTR_MAX      (~0ull)        // optional

#define PTRDIFF_MIN      __undefined__
#define PTRDIFF_MAX      __undefined__
#define SIZE_MAX         (0x7fffffffffffffff)

#define SIG_ATOMIC_MIN   __undefined__
#define SIG_ATOMIC_MAX   __undefined__

#define WCHAR_MIN        ((signed char)0xff)
#define WCHAR_MAX        ((signed char)0x7f)

#define WINT_MIN         ((signed short)0xffff)
#define WINT_MAX         ((signed short)0x7fff)

#define INTN_C(value)    
#define UINTN_C(value)   
#define INTMAX_C(value)  
#define UINTMAX_C(value) 