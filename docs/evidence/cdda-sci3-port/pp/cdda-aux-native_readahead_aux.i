# 0 "src/loader/native_readahead_aux.c"
# 1 "/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad/sci3-cdda/wt//"
# 0 "<built-in>"
#define __STDC__ 1
# 0 "<built-in>"
#define __STDC_VERSION__ 201112L
# 0 "<built-in>"
#define __STDC_UTF_16__ 1
# 0 "<built-in>"
#define __STDC_UTF_32__ 1
# 0 "<built-in>"
#define __STDC_HOSTED__ 0
# 0 "<built-in>"
#define __STDC_EMBED_NOT_FOUND__ 0
# 0 "<built-in>"
#define __STDC_EMBED_FOUND__ 1
# 0 "<built-in>"
#define __STDC_EMBED_EMPTY__ 2
# 0 "<built-in>"
#define __GNUC__ 15
# 0 "<built-in>"
#define __GNUC_MINOR__ 2
# 0 "<built-in>"
#define __GNUC_PATCHLEVEL__ 0
# 0 "<built-in>"
#define __VERSION__ "15.2.0"
# 0 "<built-in>"
#define __ATOMIC_RELAXED 0
# 0 "<built-in>"
#define __ATOMIC_SEQ_CST 5
# 0 "<built-in>"
#define __ATOMIC_ACQUIRE 2
# 0 "<built-in>"
#define __ATOMIC_RELEASE 3
# 0 "<built-in>"
#define __ATOMIC_ACQ_REL 4
# 0 "<built-in>"
#define __ATOMIC_CONSUME 1
# 0 "<built-in>"
#define __OPTIMIZE_SIZE__ 1
# 0 "<built-in>"
#define __OPTIMIZE__ 1
# 0 "<built-in>"
#define __FINITE_MATH_ONLY__ 0
# 0 "<built-in>"
#define __SIZEOF_INT__ 4
# 0 "<built-in>"
#define __SIZEOF_LONG__ 4
# 0 "<built-in>"
#define __SIZEOF_LONG_LONG__ 8
# 0 "<built-in>"
#define __SIZEOF_SHORT__ 2
# 0 "<built-in>"
#define __SIZEOF_FLOAT__ 4
# 0 "<built-in>"
#define __SIZEOF_DOUBLE__ 8
# 0 "<built-in>"
#define __SIZEOF_LONG_DOUBLE__ 8
# 0 "<built-in>"
#define __SIZEOF_SIZE_T__ 4
# 0 "<built-in>"
#define __CHAR_BIT__ 8
# 0 "<built-in>"
#define __BIGGEST_ALIGNMENT__ 4
# 0 "<built-in>"
#define __ORDER_LITTLE_ENDIAN__ 1234
# 0 "<built-in>"
#define __ORDER_BIG_ENDIAN__ 4321
# 0 "<built-in>"
#define __ORDER_PDP_ENDIAN__ 3412
# 0 "<built-in>"
#define __BYTE_ORDER__ __ORDER_LITTLE_ENDIAN__
# 0 "<built-in>"
#define __FLOAT_WORD_ORDER__ __ORDER_LITTLE_ENDIAN__
# 0 "<built-in>"
#define __SIZEOF_POINTER__ 4
# 0 "<built-in>"
#define __GNUC_EXECUTION_CHARSET_NAME "UTF-8"
# 0 "<built-in>"
#define __GNUC_WIDE_EXECUTION_CHARSET_NAME "UTF-32LE"
# 0 "<built-in>"
#define __SIZE_TYPE__ unsigned int
# 0 "<built-in>"
#define __PTRDIFF_TYPE__ int
# 0 "<built-in>"
#define __WCHAR_TYPE__ long int
# 0 "<built-in>"
#define __WINT_TYPE__ unsigned int
# 0 "<built-in>"
#define __INTMAX_TYPE__ long long int
# 0 "<built-in>"
#define __UINTMAX_TYPE__ long long unsigned int
# 0 "<built-in>"
#define __CHAR16_TYPE__ short unsigned int
# 0 "<built-in>"
#define __CHAR32_TYPE__ long unsigned int
# 0 "<built-in>"
#define __SIG_ATOMIC_TYPE__ int
# 0 "<built-in>"
#define __INT8_TYPE__ signed char
# 0 "<built-in>"
#define __INT16_TYPE__ short int
# 0 "<built-in>"
#define __INT32_TYPE__ long int
# 0 "<built-in>"
#define __INT64_TYPE__ long long int
# 0 "<built-in>"
#define __UINT8_TYPE__ unsigned char
# 0 "<built-in>"
#define __UINT16_TYPE__ short unsigned int
# 0 "<built-in>"
#define __UINT32_TYPE__ long unsigned int
# 0 "<built-in>"
#define __UINT64_TYPE__ long long unsigned int
# 0 "<built-in>"
#define __INT_LEAST8_TYPE__ signed char
# 0 "<built-in>"
#define __INT_LEAST16_TYPE__ short int
# 0 "<built-in>"
#define __INT_LEAST32_TYPE__ long int
# 0 "<built-in>"
#define __INT_LEAST64_TYPE__ long long int
# 0 "<built-in>"
#define __UINT_LEAST8_TYPE__ unsigned char
# 0 "<built-in>"
#define __UINT_LEAST16_TYPE__ short unsigned int
# 0 "<built-in>"
#define __UINT_LEAST32_TYPE__ long unsigned int
# 0 "<built-in>"
#define __UINT_LEAST64_TYPE__ long long unsigned int
# 0 "<built-in>"
#define __INT_FAST8_TYPE__ int
# 0 "<built-in>"
#define __INT_FAST16_TYPE__ int
# 0 "<built-in>"
#define __INT_FAST32_TYPE__ int
# 0 "<built-in>"
#define __INT_FAST64_TYPE__ long long int
# 0 "<built-in>"
#define __UINT_FAST8_TYPE__ unsigned int
# 0 "<built-in>"
#define __UINT_FAST16_TYPE__ unsigned int
# 0 "<built-in>"
#define __UINT_FAST32_TYPE__ unsigned int
# 0 "<built-in>"
#define __UINT_FAST64_TYPE__ long long unsigned int
# 0 "<built-in>"
#define __INTPTR_TYPE__ int
# 0 "<built-in>"
#define __UINTPTR_TYPE__ unsigned int
# 0 "<built-in>"
#define __GXX_ABI_VERSION 1020
# 0 "<built-in>"
#define __SCHAR_MAX__ 0x7f
# 0 "<built-in>"
#define __SHRT_MAX__ 0x7fff
# 0 "<built-in>"
#define __INT_MAX__ 0x7fffffff
# 0 "<built-in>"
#define __LONG_MAX__ 0x7fffffffL
# 0 "<built-in>"
#define __LONG_LONG_MAX__ 0x7fffffffffffffffLL
# 0 "<built-in>"
#define __WCHAR_MAX__ 0x7fffffffL
# 0 "<built-in>"
#define __WCHAR_MIN__ (-__WCHAR_MAX__ - 1)
# 0 "<built-in>"
#define __WINT_MAX__ 0xffffffffU
# 0 "<built-in>"
#define __WINT_MIN__ 0U
# 0 "<built-in>"
#define __PTRDIFF_MAX__ 0x7fffffff
# 0 "<built-in>"
#define __SIZE_MAX__ 0xffffffffU
# 0 "<built-in>"
#define __SCHAR_WIDTH__ 8
# 0 "<built-in>"
#define __SHRT_WIDTH__ 16
# 0 "<built-in>"
#define __INT_WIDTH__ 32
# 0 "<built-in>"
#define __LONG_WIDTH__ 32
# 0 "<built-in>"
#define __LONG_LONG_WIDTH__ 64
# 0 "<built-in>"
#define __WCHAR_WIDTH__ 32
# 0 "<built-in>"
#define __WINT_WIDTH__ 32
# 0 "<built-in>"
#define __PTRDIFF_WIDTH__ 32
# 0 "<built-in>"
#define __SIZE_WIDTH__ 32
# 0 "<built-in>"
#define __INTMAX_MAX__ 0x7fffffffffffffffLL
# 0 "<built-in>"
#define __INTMAX_C(c) c ## LL
# 0 "<built-in>"
#define __UINTMAX_MAX__ 0xffffffffffffffffULL
# 0 "<built-in>"
#define __UINTMAX_C(c) c ## ULL
# 0 "<built-in>"
#define __INTMAX_WIDTH__ 64
# 0 "<built-in>"
#define __SIG_ATOMIC_MAX__ 0x7fffffff
# 0 "<built-in>"
#define __SIG_ATOMIC_MIN__ (-__SIG_ATOMIC_MAX__ - 1)
# 0 "<built-in>"
#define __SIG_ATOMIC_WIDTH__ 32
# 0 "<built-in>"
#define __INT8_MAX__ 0x7f
# 0 "<built-in>"
#define __INT16_MAX__ 0x7fff
# 0 "<built-in>"
#define __INT32_MAX__ 0x7fffffffL
# 0 "<built-in>"
#define __INT64_MAX__ 0x7fffffffffffffffLL
# 0 "<built-in>"
#define __UINT8_MAX__ 0xff
# 0 "<built-in>"
#define __UINT16_MAX__ 0xffff
# 0 "<built-in>"
#define __UINT32_MAX__ 0xffffffffUL
# 0 "<built-in>"
#define __UINT64_MAX__ 0xffffffffffffffffULL
# 0 "<built-in>"
#define __INT_LEAST8_MAX__ 0x7f
# 0 "<built-in>"
#define __INT8_C(c) c
# 0 "<built-in>"
#define __INT_LEAST8_WIDTH__ 8
# 0 "<built-in>"
#define __INT_LEAST16_MAX__ 0x7fff
# 0 "<built-in>"
#define __INT16_C(c) c
# 0 "<built-in>"
#define __INT_LEAST16_WIDTH__ 16
# 0 "<built-in>"
#define __INT_LEAST32_MAX__ 0x7fffffffL
# 0 "<built-in>"
#define __INT32_C(c) c ## L
# 0 "<built-in>"
#define __INT_LEAST32_WIDTH__ 32
# 0 "<built-in>"
#define __INT_LEAST64_MAX__ 0x7fffffffffffffffLL
# 0 "<built-in>"
#define __INT64_C(c) c ## LL
# 0 "<built-in>"
#define __INT_LEAST64_WIDTH__ 64
# 0 "<built-in>"
#define __UINT_LEAST8_MAX__ 0xff
# 0 "<built-in>"
#define __UINT8_C(c) c
# 0 "<built-in>"
#define __UINT_LEAST16_MAX__ 0xffff
# 0 "<built-in>"
#define __UINT16_C(c) c
# 0 "<built-in>"
#define __UINT_LEAST32_MAX__ 0xffffffffUL
# 0 "<built-in>"
#define __UINT32_C(c) c ## UL
# 0 "<built-in>"
#define __UINT_LEAST64_MAX__ 0xffffffffffffffffULL
# 0 "<built-in>"
#define __UINT64_C(c) c ## ULL
# 0 "<built-in>"
#define __INT_FAST8_MAX__ 0x7fffffff
# 0 "<built-in>"
#define __INT_FAST8_WIDTH__ 32
# 0 "<built-in>"
#define __INT_FAST16_MAX__ 0x7fffffff
# 0 "<built-in>"
#define __INT_FAST16_WIDTH__ 32
# 0 "<built-in>"
#define __INT_FAST32_MAX__ 0x7fffffff
# 0 "<built-in>"
#define __INT_FAST32_WIDTH__ 32
# 0 "<built-in>"
#define __INT_FAST64_MAX__ 0x7fffffffffffffffLL
# 0 "<built-in>"
#define __INT_FAST64_WIDTH__ 64
# 0 "<built-in>"
#define __UINT_FAST8_MAX__ 0xffffffffU
# 0 "<built-in>"
#define __UINT_FAST16_MAX__ 0xffffffffU
# 0 "<built-in>"
#define __UINT_FAST32_MAX__ 0xffffffffU
# 0 "<built-in>"
#define __UINT_FAST64_MAX__ 0xffffffffffffffffULL
# 0 "<built-in>"
#define __INTPTR_MAX__ 0x7fffffff
# 0 "<built-in>"
#define __INTPTR_WIDTH__ 32
# 0 "<built-in>"
#define __UINTPTR_MAX__ 0xffffffffU
# 0 "<built-in>"
#define __GCC_IEC_559 2
# 0 "<built-in>"
#define __GCC_IEC_559_COMPLEX 2
# 0 "<built-in>"
#define __FLT_EVAL_METHOD__ 0
# 0 "<built-in>"
#define __FLT_EVAL_METHOD_TS_18661_3__ 0
# 0 "<built-in>"
#define __DEC_EVAL_METHOD__ 2
# 0 "<built-in>"
#define __FLT_RADIX__ 2
# 0 "<built-in>"
#define __FLT_MANT_DIG__ 24
# 0 "<built-in>"
#define __FLT_DIG__ 6
# 0 "<built-in>"
#define __FLT_MIN_EXP__ (-125)
# 0 "<built-in>"
#define __FLT_MIN_10_EXP__ (-37)
# 0 "<built-in>"
#define __FLT_MAX_EXP__ 128
# 0 "<built-in>"
#define __FLT_MAX_10_EXP__ 38
# 0 "<built-in>"
#define __FLT_DECIMAL_DIG__ 9
# 0 "<built-in>"
#define __FLT_MAX__ 3.4028234663852886e+38F
# 0 "<built-in>"
#define __FLT_NORM_MAX__ 3.4028234663852886e+38F
# 0 "<built-in>"
#define __FLT_MIN__ 1.1754943508222875e-38F
# 0 "<built-in>"
#define __FLT_EPSILON__ 1.1920928955078125e-7F
# 0 "<built-in>"
#define __FLT_DENORM_MIN__ 1.4012984643248171e-45F
# 0 "<built-in>"
#define __FLT_HAS_DENORM__ 1
# 0 "<built-in>"
#define __FLT_HAS_INFINITY__ 1
# 0 "<built-in>"
#define __FLT_HAS_QUIET_NAN__ 1
# 0 "<built-in>"
#define __FP_FAST_FMAF 1
# 0 "<built-in>"
#define __FLT_IS_IEC_60559__ 1
# 0 "<built-in>"
#define __DBL_MANT_DIG__ 53
# 0 "<built-in>"
#define __DBL_DIG__ 15
# 0 "<built-in>"
#define __DBL_MIN_EXP__ (-1021)
# 0 "<built-in>"
#define __DBL_MIN_10_EXP__ (-307)
# 0 "<built-in>"
#define __DBL_MAX_EXP__ 1024
# 0 "<built-in>"
#define __DBL_MAX_10_EXP__ 308
# 0 "<built-in>"
#define __DBL_DECIMAL_DIG__ 17
# 0 "<built-in>"
#define __DBL_MAX__ ((double)1.7976931348623157e+308L)
# 0 "<built-in>"
#define __DBL_NORM_MAX__ ((double)1.7976931348623157e+308L)
# 0 "<built-in>"
#define __DBL_MIN__ ((double)2.2250738585072014e-308L)
# 0 "<built-in>"
#define __DBL_EPSILON__ ((double)2.2204460492503131e-16L)
# 0 "<built-in>"
#define __DBL_DENORM_MIN__ ((double)4.9406564584124654e-324L)
# 0 "<built-in>"
#define __DBL_HAS_DENORM__ 1
# 0 "<built-in>"
#define __DBL_HAS_INFINITY__ 1
# 0 "<built-in>"
#define __DBL_HAS_QUIET_NAN__ 1
# 0 "<built-in>"
#define __DBL_IS_IEC_60559__ 1
# 0 "<built-in>"
#define __LDBL_MANT_DIG__ 53
# 0 "<built-in>"
#define __LDBL_DIG__ 15
# 0 "<built-in>"
#define __LDBL_MIN_EXP__ (-1021)
# 0 "<built-in>"
#define __LDBL_MIN_10_EXP__ (-307)
# 0 "<built-in>"
#define __LDBL_MAX_EXP__ 1024
# 0 "<built-in>"
#define __LDBL_MAX_10_EXP__ 308
# 0 "<built-in>"
#define __DECIMAL_DIG__ 17
# 0 "<built-in>"
#define __LDBL_DECIMAL_DIG__ 17
# 0 "<built-in>"
#define __LDBL_MAX__ 1.7976931348623157e+308L
# 0 "<built-in>"
#define __LDBL_NORM_MAX__ 1.7976931348623157e+308L
# 0 "<built-in>"
#define __LDBL_MIN__ 2.2250738585072014e-308L
# 0 "<built-in>"
#define __LDBL_EPSILON__ 2.2204460492503131e-16L
# 0 "<built-in>"
#define __LDBL_DENORM_MIN__ 4.9406564584124654e-324L
# 0 "<built-in>"
#define __LDBL_HAS_DENORM__ 1
# 0 "<built-in>"
#define __LDBL_HAS_INFINITY__ 1
# 0 "<built-in>"
#define __LDBL_HAS_QUIET_NAN__ 1
# 0 "<built-in>"
#define __LDBL_IS_IEC_60559__ 1
# 0 "<built-in>"
#define __FLT32_MANT_DIG__ 24
# 0 "<built-in>"
#define __FLT32_DIG__ 6
# 0 "<built-in>"
#define __FLT32_MIN_EXP__ (-125)
# 0 "<built-in>"
#define __FLT32_MIN_10_EXP__ (-37)
# 0 "<built-in>"
#define __FLT32_MAX_EXP__ 128
# 0 "<built-in>"
#define __FLT32_MAX_10_EXP__ 38
# 0 "<built-in>"
#define __FLT32_DECIMAL_DIG__ 9
# 0 "<built-in>"
#define __FLT32_MAX__ 3.4028234663852886e+38F32
# 0 "<built-in>"
#define __FLT32_NORM_MAX__ 3.4028234663852886e+38F32
# 0 "<built-in>"
#define __FLT32_MIN__ 1.1754943508222875e-38F32
# 0 "<built-in>"
#define __FLT32_EPSILON__ 1.1920928955078125e-7F32
# 0 "<built-in>"
#define __FLT32_DENORM_MIN__ 1.4012984643248171e-45F32
# 0 "<built-in>"
#define __FLT32_HAS_DENORM__ 1
# 0 "<built-in>"
#define __FLT32_HAS_INFINITY__ 1
# 0 "<built-in>"
#define __FLT32_HAS_QUIET_NAN__ 1
# 0 "<built-in>"
#define __FP_FAST_FMAF32 1
# 0 "<built-in>"
#define __FLT32_IS_IEC_60559__ 1
# 0 "<built-in>"
#define __FLT64_MANT_DIG__ 53
# 0 "<built-in>"
#define __FLT64_DIG__ 15
# 0 "<built-in>"
#define __FLT64_MIN_EXP__ (-1021)
# 0 "<built-in>"
#define __FLT64_MIN_10_EXP__ (-307)
# 0 "<built-in>"
#define __FLT64_MAX_EXP__ 1024
# 0 "<built-in>"
#define __FLT64_MAX_10_EXP__ 308
# 0 "<built-in>"
#define __FLT64_DECIMAL_DIG__ 17
# 0 "<built-in>"
#define __FLT64_MAX__ 1.7976931348623157e+308F64
# 0 "<built-in>"
#define __FLT64_NORM_MAX__ 1.7976931348623157e+308F64
# 0 "<built-in>"
#define __FLT64_MIN__ 2.2250738585072014e-308F64
# 0 "<built-in>"
#define __FLT64_EPSILON__ 2.2204460492503131e-16F64
# 0 "<built-in>"
#define __FLT64_DENORM_MIN__ 4.9406564584124654e-324F64
# 0 "<built-in>"
#define __FLT64_HAS_DENORM__ 1
# 0 "<built-in>"
#define __FLT64_HAS_INFINITY__ 1
# 0 "<built-in>"
#define __FLT64_HAS_QUIET_NAN__ 1
# 0 "<built-in>"
#define __FLT64_IS_IEC_60559__ 1
# 0 "<built-in>"
#define __FLT32X_MANT_DIG__ 53
# 0 "<built-in>"
#define __FLT32X_DIG__ 15
# 0 "<built-in>"
#define __FLT32X_MIN_EXP__ (-1021)
# 0 "<built-in>"
#define __FLT32X_MIN_10_EXP__ (-307)
# 0 "<built-in>"
#define __FLT32X_MAX_EXP__ 1024
# 0 "<built-in>"
#define __FLT32X_MAX_10_EXP__ 308
# 0 "<built-in>"
#define __FLT32X_DECIMAL_DIG__ 17
# 0 "<built-in>"
#define __FLT32X_MAX__ 1.7976931348623157e+308F32x
# 0 "<built-in>"
#define __FLT32X_NORM_MAX__ 1.7976931348623157e+308F32x
# 0 "<built-in>"
#define __FLT32X_MIN__ 2.2250738585072014e-308F32x
# 0 "<built-in>"
#define __FLT32X_EPSILON__ 2.2204460492503131e-16F32x
# 0 "<built-in>"
#define __FLT32X_DENORM_MIN__ 4.9406564584124654e-324F32x
# 0 "<built-in>"
#define __FLT32X_HAS_DENORM__ 1
# 0 "<built-in>"
#define __FLT32X_HAS_INFINITY__ 1
# 0 "<built-in>"
#define __FLT32X_HAS_QUIET_NAN__ 1
# 0 "<built-in>"
#define __FLT32X_IS_IEC_60559__ 1
# 0 "<built-in>"
#define __REGISTER_PREFIX__ 
# 0 "<built-in>"
#define __USER_LABEL_PREFIX__ _
# 0 "<built-in>"
#define __GNUC_STDC_INLINE__ 1
# 0 "<built-in>"
#define __STRICT_ANSI__ 1
# 0 "<built-in>"
#define __GCC_ATOMIC_BOOL_LOCK_FREE 1
# 0 "<built-in>"
#define __GCC_ATOMIC_CHAR_LOCK_FREE 1
# 0 "<built-in>"
#define __GCC_ATOMIC_CHAR16_T_LOCK_FREE 1
# 0 "<built-in>"
#define __GCC_ATOMIC_CHAR32_T_LOCK_FREE 1
# 0 "<built-in>"
#define __GCC_ATOMIC_WCHAR_T_LOCK_FREE 1
# 0 "<built-in>"
#define __GCC_ATOMIC_SHORT_LOCK_FREE 1
# 0 "<built-in>"
#define __GCC_ATOMIC_INT_LOCK_FREE 1
# 0 "<built-in>"
#define __GCC_ATOMIC_LONG_LOCK_FREE 1
# 0 "<built-in>"
#define __GCC_ATOMIC_LLONG_LOCK_FREE 1
# 0 "<built-in>"
#define __GCC_ATOMIC_TEST_AND_SET_TRUEVAL 128
# 0 "<built-in>"
#define __GCC_ATOMIC_POINTER_LOCK_FREE 1
# 0 "<built-in>"
#define __HAVE_SPECULATION_SAFE_VALUE 1
# 0 "<built-in>"
#define __GCC_HAVE_DWARF2_CFI_ASM 1
# 0 "<built-in>"
#define __PRAGMA_REDEFINE_EXTNAME 1
# 0 "<built-in>"
#define __SIZEOF_WCHAR_T__ 4
# 0 "<built-in>"
#define __SIZEOF_WINT_T__ 4
# 0 "<built-in>"
#define __SIZEOF_PTRDIFF_T__ 4
# 0 "<built-in>"
#define __sh__ 1
# 0 "<built-in>"
#define __SH4_SINGLE__ 1
# 0 "<built-in>"
#define __SH_FPU_ANY__ 1
# 0 "<built-in>"
#define __SH_FPU_DOUBLE__ 1
# 0 "<built-in>"
#define __LITTLE_ENDIAN__ 1
# 0 "<built-in>"
#define __SH_ATOMIC_MODEL_NONE__ 1
# 0 "<built-in>"
#define __KOS_GCC_PATCHLEVEL__ 2025062800
# 0 "<built-in>"
#define __ELF__ 1
# 0 "<command-line>"
#define KUI_RETAIL_FAST_IO 1
# 0 "<command-line>"
#define KUI_BUILD_ID "78b9fec622e6"
# 0 "<command-line>"
#define KUI_VMU_NATIVE_READONLY_PROBE 1
# 0 "<command-line>"
#define KUI_VMU_NATIVE_PERSISTENT_PROBE 1
# 0 "<command-line>"
#define KUI_VMU_NATIVE_CACHED_CODE 1
# 0 "<command-line>"
#define KUI_VMU_NATIVE_BACKGROUND 1
# 0 "<command-line>"
#define KUI_NATIVE_READER_DIAGNOSTIC 1
# 0 "<command-line>"
#define KUI_NATIVE_COOP_PUMP 1
# 0 "<command-line>"
#define KUI_NATIVE_REQUEST_TIMING 1
# 0 "<command-line>"
#define KUI_NATIVE_IRQ_REARM 1
# 0 "<command-line>"
#define KUI_NATIVE_LOADER_TIMELINE 1
# 0 "<command-line>"
#define KUI_NATIVE_SDK_SCI_ROUTE 1
# 0 "<command-line>"
#define KUI_NATIVE_READAHEAD 1
# 0 "<command-line>"
#define KUI_NATIVE_SDK_SCI_STRUCTURAL 1
# 0 "<command-line>"
#define KUI_NATIVE_DUAL_READERS 1
# 0 "<command-line>"
#define KUI_RETAIL_NATIVE_HYBRID 1
# 0 "<command-line>"
#define KUI_NATIVE_SPLIT_CONTROLLER_ISOLATION 1
# 0 "<command-line>"
#define KUI_NATIVE_SPLIT_CONTROLLER_GENERAL 1
# 0 "<command-line>"
#define KUI_NATIVE_GENERAL_LEAN_LAYOUT 1
# 0 "<command-line>"
#define KUI_NATIVE_SPLIT_CONTROLLER_PREFETCH 1
# 0 "<command-line>"
#define KUI_NATIVE_SPLIT_CONTROLLER_STREAM_GUARD 1
# 0 "<command-line>"
#define KUI_NATIVE_BACKGROUND_COMPACT 1
# 0 "<command-line>"
#define KUI_NATIVE_BACKGROUND_MAP160 1
# 0 "<command-line>"
#define KUI_NATIVE_TOY_MOVIE_CAPTURE 1
# 0 "<command-line>"
#define KUI_TOY_TEST_BUILD 1
# 0 "<command-line>"
#define KUI_NATIVE_TOY_PLAYBACK_CAPTURE 1
# 0 "<command-line>"
#define KUI_TOY_SUITE_MODE 66
# 0 "<command-line>"
#define KUI_TOY_WIRE_STREAM 1
# 0 "<command-line>"
#define KUI_TOY_WIRE_CACHED 1
# 0 "<command-line>"
#define KUI_TOY_WIRE_WORDS 1
# 0 "<command-line>"
#define KUI_TOY_WIRE_PACE 1
# 0 "<command-line>"
#define KUI_TOY_WIRE_IDLE 1
# 0 "<command-line>"
#define KUI_TOY_WIRE_LEAN 1
# 0 "<command-line>"
#define KUI_TOY_WIRE_STEADY 1
# 0 "<command-line>"
#define KUI_TOY_WIRE_LATER 0
# 0 "<command-line>"
#define KUI_TOY_WIRE_FLUID 1
# 0 "<command-line>"
#define KUI_TOY_WIRE_GAP 0
# 0 "<command-line>"
#define KUI_TOY_WIRE_SEQ 1
# 0 "<command-line>"
#define KUI_TOY_WIRE_ANY 1
# 0 "<command-line>"
#define KUI_TOY_WIRE_TITLES 1
# 0 "<command-line>"
#define KUI_TOY_WIRE_QUERY 1
# 0 "<command-line>"
#define KUI_TOY_WIRE_TIMER 1
# 0 "<command-line>"
#define KUI_TOY_WIRE_STAND 1
# 0 "<command-line>"
#define KUI_TOY_CDDA_ROOM 1
# 0 "<command-line>"
#define KUI_TOY_CDDA_HOOK 1
# 0 "<command-line>"
#define KUI_TOY_CDDA_DRIVE 1
# 0 "<command-line>"
#define KUI_TOY_CDDA_KEEP 1
# 0 "<command-line>"
#define KUI_TOY_CDDA_PICKUP 1
# 0 "<command-line>"
#define KUI_TOY_CDDA_SLIM 1
# 0 "<command-line>"
#define KUI_TOY_CDDA_SHARE 1
# 0 "<command-line>"
#define KUI_TOY_CDDA_PAGE 1
# 0 "<command-line>"
#define KUI_TOY_WIRE_WHOSE 1
# 0 "<command-line>"
#define KUI_TOY_WIRE_SHUT 1
# 0 "<command-line>"
#define KUI_TOY_ROUTE_REBIND 1
# 0 "<command-line>"
#define KUI_NATIVE_EXIT_RULE_FORMS 1
# 0 "<command-line>"
#define KUI_TOY_EXIT_STACK 1
# 0 "<command-line>"
#define KUI_TOY_CDDA_CARD 1
# 0 "<command-line>"
#define KUI_TOY_CDDA_YIELD 1
# 0 "<command-line>"
#define KUI_TOY_CDDA_OUTPUT 1
# 0 "<command-line>"
#define KUI_TOY_CDDA_VOLUME 1
# 0 "<command-line>"
#define KUI_TOY_CDDA_ADPCM 1
# 0 "<command-line>"
#define KUI_TOY_CDDA_SPARE 1
# 0 "<command-line>"
#define KUI_TOY_CDDA_AUDIO64 1
# 0 "<command-line>"
#define KUI_TOY_CDDA_RETURN 1
# 0 "<command-line>"
#define KUI_TOY_CDDA_LEND 1
# 0 "<command-line>"
#define KUI_TOY_CDDA_RESERVE 1
# 0 "<command-line>"
#define KUI_TOY_CDDA_WAIT 1
# 0 "<command-line>"
#define KUI_TOY_CDDA_WAIT_ALL 1
# 0 "<command-line>"
#define KUI_NATIVE_HEAP_RESTART 1
# 0 "<command-line>"
#define KUI_NATIVE_HEAP_RESTART_ROUTINE 1
# 0 "<command-line>"
#define KUI_NATIVE_HEAP_RESTART_START 1
# 0 "<command-line>"
#define KUI_NATIVE_EARLY_P2_FORM2 1
# 0 "<command-line>"
#define KUI_NATIVE_EARLY_P2_FORM3 1
# 0 "<command-line>"
#define KUI_NATIVE_EXIT_J 1
# 0 "<command-line>"
#define KUI_NATIVE_HEAP_V201 1
# 0 "<command-line>"
#define KUI_NATIVE_EARLY_SDK 1
# 0 "<command-line>"
#define KUI_NATIVE_PD107 1
# 0 "<command-line>"
#define KUI_NATIVE_PD107_RAM_END 1
# 0 "<command-line>"
#define KUI_NATIVE_ZERO_TAIL 1
# 0 "<command-line>"
#define KUI_NATIVE_LATE_ROUTE 1
# 0 "<command-line>"
#define KUI_NATIVE_DISC_CHECK_PASS 1
# 0 "<command-line>"
#define KUI_NATIVE_CACHED_ZERO_TAIL 1
# 0 "<command-line>"
#define KUI_NATIVE_CACHED_ROUTE_BIND 1
# 0 "<command-line>"
#define KUI_NATIVE_DRIVER_RESTART 1
# 0 "<command-line>"
#define KUI_RETAIL_ASYNC 1
# 0 "<command-line>"
#define KUI_RETAIL_GD_ASYNC 1
# 0 "<command-line>"
#define KUI_RETAIL_TRANSPORT 1
# 0 "<command-line>"
#define KUI_SCI_SD_NO_BLOCK 1
# 0 "<command-line>"
#define KUI_RETAIL_MANIFEST_SLOTS 160
# 0 "<command-line>"
#define KUI_GENERAL_SCI_RESUME_FIX 1
# 1 "src/loader/native_readahead_aux.c"

# 1 "include/kui/toy_test_build.h" 1


#define KUI_TOY_TEST_BUILD_H 
# 3 "src/loader/native_readahead_aux.c" 2



# 1 "src/loader/native_readahead_aux_internal.h" 1


#define KUI_NATIVE_READAHEAD_AUX_INTERNAL_H 
# 1 "include/kui/native_readahead.h" 1


#define KUI_NATIVE_READAHEAD_H 


# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 39 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
#define _STDDEF_H 
#define _STDDEF_H_ 

#define _ANSI_STDDEF_H 
# 147 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
#define _PTRDIFF_T 
#define _T_PTRDIFF_ 
#define _T_PTRDIFF 
#define __PTRDIFF_T 
#define _PTRDIFF_T_ 
#define _BSD_PTRDIFF_T_ 
#define ___int_ptrdiff_t_h 
#define _GCC_PTRDIFF_T 
#define _PTRDIFF_T_DECLARED 
#define __DEFINED_ptrdiff_t 




# 160 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
typedef int ptrdiff_t;
# 173 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
#undef __need_ptrdiff_t
# 200 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
#define __size_t__ 
#define __SIZE_T__ 
#define _SIZE_T 
#define _SYS_SIZE_T_H 
#define _T_SIZE_ 
#define _T_SIZE 
#define __SIZE_T 
#define _SIZE_T_ 
#define _BSD_SIZE_T_ 
#define _SIZE_T_DEFINED_ 
#define _SIZE_T_DEFINED 
#define _BSD_SIZE_T_DEFINED_ 
#define _SIZE_T_DECLARED 
#define __DEFINED_size_t 
#define ___int_size_t_h 
#define _GCC_SIZE_T 
#define _SIZET_ 






#define __size_t 





typedef unsigned int size_t;
# 252 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
#undef __need_size_t
# 282 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
#define __wchar_t__ 
#define __WCHAR_T__ 
#define _WCHAR_T 
#define _T_WCHAR_ 
#define _T_WCHAR 
#define __WCHAR_T 
#define _WCHAR_T_ 
#define _BSD_WCHAR_T_ 
#define _WCHAR_T_DEFINED_ 
#define _WCHAR_T_DEFINED 
#define _WCHAR_T_H 
#define ___int_wchar_t_h 
#define __INT_WCHAR_T_H 
#define _GCC_WCHAR_T 
#define _WCHAR_T_DECLARED 
#define __DEFINED_wchar_t 
# 310 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
#undef _BSD_WCHAR_T_
# 344 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
typedef long int wchar_t;
# 364 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
#undef __need_wchar_t
# 414 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
#undef NULL




#define NULL ((void *)0)





#undef __need_NULL




#undef offsetof
#define offsetof(TYPE,MEMBER) __builtin_offsetof (TYPE, MEMBER)




#define _GCC_MAX_ALIGN_T 



typedef struct {
  long long __max_align_ll __attribute__((__aligned__(__alignof__(long long))));
  long double __max_align_ld __attribute__((__aligned__(__alignof__(long double))));
# 451 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
} max_align_t;
# 7 "include/kui/native_readahead.h" 2

# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stdint.h" 1 3 4
# 14 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stdint.h" 3 4
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stdint-gcc.h" 1 3 4
# 29 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stdint-gcc.h" 3 4
#define _GCC_STDINT_H 




typedef signed char int8_t;


typedef short int int16_t;


typedef long int int32_t;


typedef long long int int64_t;


typedef unsigned char uint8_t;


typedef short unsigned int uint16_t;


typedef long unsigned int uint32_t;


typedef long long unsigned int uint64_t;




typedef signed char int_least8_t;
typedef short int int_least16_t;
typedef long int int_least32_t;
typedef long long int int_least64_t;
typedef unsigned char uint_least8_t;
typedef short unsigned int uint_least16_t;
typedef long unsigned int uint_least32_t;
typedef long long unsigned int uint_least64_t;



typedef int int_fast8_t;
typedef int int_fast16_t;
typedef int int_fast32_t;
typedef long long int int_fast64_t;
typedef unsigned int uint_fast8_t;
typedef unsigned int uint_fast16_t;
typedef unsigned int uint_fast32_t;
typedef long long unsigned int uint_fast64_t;




typedef int intptr_t;


typedef unsigned int uintptr_t;




typedef long long int intmax_t;
typedef long long unsigned int uintmax_t;







#undef INT8_MAX
#define INT8_MAX __INT8_MAX__
#undef INT8_MIN
#define INT8_MIN (-INT8_MAX - 1)


#undef UINT8_MAX
#define UINT8_MAX __UINT8_MAX__


#undef INT16_MAX
#define INT16_MAX __INT16_MAX__
#undef INT16_MIN
#define INT16_MIN (-INT16_MAX - 1)


#undef UINT16_MAX
#define UINT16_MAX __UINT16_MAX__


#undef INT32_MAX
#define INT32_MAX __INT32_MAX__
#undef INT32_MIN
#define INT32_MIN (-INT32_MAX - 1)


#undef UINT32_MAX
#define UINT32_MAX __UINT32_MAX__


#undef INT64_MAX
#define INT64_MAX __INT64_MAX__
#undef INT64_MIN
#define INT64_MIN (-INT64_MAX - 1)


#undef UINT64_MAX
#define UINT64_MAX __UINT64_MAX__


#undef INT_LEAST8_MAX
#define INT_LEAST8_MAX __INT_LEAST8_MAX__
#undef INT_LEAST8_MIN
#define INT_LEAST8_MIN (-INT_LEAST8_MAX - 1)
#undef UINT_LEAST8_MAX
#define UINT_LEAST8_MAX __UINT_LEAST8_MAX__
#undef INT_LEAST16_MAX
#define INT_LEAST16_MAX __INT_LEAST16_MAX__
#undef INT_LEAST16_MIN
#define INT_LEAST16_MIN (-INT_LEAST16_MAX - 1)
#undef UINT_LEAST16_MAX
#define UINT_LEAST16_MAX __UINT_LEAST16_MAX__
#undef INT_LEAST32_MAX
#define INT_LEAST32_MAX __INT_LEAST32_MAX__
#undef INT_LEAST32_MIN
#define INT_LEAST32_MIN (-INT_LEAST32_MAX - 1)
#undef UINT_LEAST32_MAX
#define UINT_LEAST32_MAX __UINT_LEAST32_MAX__
#undef INT_LEAST64_MAX
#define INT_LEAST64_MAX __INT_LEAST64_MAX__
#undef INT_LEAST64_MIN
#define INT_LEAST64_MIN (-INT_LEAST64_MAX - 1)
#undef UINT_LEAST64_MAX
#define UINT_LEAST64_MAX __UINT_LEAST64_MAX__

#undef INT_FAST8_MAX
#define INT_FAST8_MAX __INT_FAST8_MAX__
#undef INT_FAST8_MIN
#define INT_FAST8_MIN (-INT_FAST8_MAX - 1)
#undef UINT_FAST8_MAX
#define UINT_FAST8_MAX __UINT_FAST8_MAX__
#undef INT_FAST16_MAX
#define INT_FAST16_MAX __INT_FAST16_MAX__
#undef INT_FAST16_MIN
#define INT_FAST16_MIN (-INT_FAST16_MAX - 1)
#undef UINT_FAST16_MAX
#define UINT_FAST16_MAX __UINT_FAST16_MAX__
#undef INT_FAST32_MAX
#define INT_FAST32_MAX __INT_FAST32_MAX__
#undef INT_FAST32_MIN
#define INT_FAST32_MIN (-INT_FAST32_MAX - 1)
#undef UINT_FAST32_MAX
#define UINT_FAST32_MAX __UINT_FAST32_MAX__
#undef INT_FAST64_MAX
#define INT_FAST64_MAX __INT_FAST64_MAX__
#undef INT_FAST64_MIN
#define INT_FAST64_MIN (-INT_FAST64_MAX - 1)
#undef UINT_FAST64_MAX
#define UINT_FAST64_MAX __UINT_FAST64_MAX__


#undef INTPTR_MAX
#define INTPTR_MAX __INTPTR_MAX__
#undef INTPTR_MIN
#define INTPTR_MIN (-INTPTR_MAX - 1)


#undef UINTPTR_MAX
#define UINTPTR_MAX __UINTPTR_MAX__


#undef INTMAX_MAX
#define INTMAX_MAX __INTMAX_MAX__
#undef INTMAX_MIN
#define INTMAX_MIN (-INTMAX_MAX - 1)
#undef UINTMAX_MAX
#define UINTMAX_MAX __UINTMAX_MAX__



#undef PTRDIFF_MAX
#define PTRDIFF_MAX __PTRDIFF_MAX__
#undef PTRDIFF_MIN
#define PTRDIFF_MIN (-PTRDIFF_MAX - 1)

#undef SIG_ATOMIC_MAX
#define SIG_ATOMIC_MAX __SIG_ATOMIC_MAX__
#undef SIG_ATOMIC_MIN
#define SIG_ATOMIC_MIN __SIG_ATOMIC_MIN__

#undef SIZE_MAX
#define SIZE_MAX __SIZE_MAX__

#undef WCHAR_MAX
#define WCHAR_MAX __WCHAR_MAX__
#undef WCHAR_MIN
#define WCHAR_MIN __WCHAR_MIN__

#undef WINT_MAX
#define WINT_MAX __WINT_MAX__
#undef WINT_MIN
#define WINT_MIN __WINT_MIN__







#undef INT8_C
#define INT8_C(c) __INT8_C(c)
#undef INT16_C
#define INT16_C(c) __INT16_C(c)
#undef INT32_C
#define INT32_C(c) __INT32_C(c)
#undef INT64_C
#define INT64_C(c) __INT64_C(c)
#undef UINT8_C
#define UINT8_C(c) __UINT8_C(c)
#undef UINT16_C
#define UINT16_C(c) __UINT16_C(c)
#undef UINT32_C
#define UINT32_C(c) __UINT32_C(c)
#undef UINT64_C
#define UINT64_C(c) __UINT64_C(c)
#undef INTMAX_C
#define INTMAX_C(c) __INTMAX_C(c)
#undef UINTMAX_C
#define UINTMAX_C(c) __UINTMAX_C(c)
# 15 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stdint.h" 2 3 4

#define _GCC_WRAP_STDINT_H 
# 9 "include/kui/native_readahead.h" 2
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stdbool.h" 1 3 4
# 29 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stdbool.h" 3 4
#define _STDBOOL_H 






#define bool _Bool
#define true 1
#define false 0
# 49 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stdbool.h" 3 4
#define __bool_true_false_are_defined 1
# 10 "include/kui/native_readahead.h" 2
# 1 "include/kui/retail_cursor.h" 1


#define KUI_RETAIL_CURSOR_H 
# 1 "include/kui/retail_image.h" 1


#define KUI_RETAIL_IMAGE_H 
# 1 "include/kui/game_image.h" 1


#define KUI_GAME_IMAGE_H 

# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 6 "include/kui/game_image.h" 2


# 1 "include/kui/zso.h" 1


#define KUI_ZSO_H 
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 5 "include/kui/zso.h" 2


#define KUI_ZSO_HEADER_BYTES 24u
#define KUI_ZSO_BLOCK_BYTES 2048u
#define KUI_ZSO_MAX_SHIFT 9u
#define KUI_ZSO_MAX_SPAN 4096u
#define KUI_ZSO_MAX_BYTES UINT32_C(0x80000000)






# 17 "include/kui/zso.h"
enum kui_zso_codec { KUI_ZSO_LZ4 = 0, KUI_ZSO_LZO1X = 1 };

#define KUI_ZSO_CODECS 3





enum kui_zso_result {
    KUI_ZSO_OK, KUI_ZSO_INVALID, KUI_ZSO_UNSUPPORTED,
    KUI_ZSO_IO, KUI_ZSO_CANCELLED, KUI_ZSO_RANGE
};




struct kui_zso_info {
    uint32_t file_bytes, total_bytes, block_count, index_bytes;
    uint8_t shift, codec;
};





typedef enum kui_zso_result (*kui_zso_read_fn)(void *context, uint32_t offset,
                                            void *out, size_t size);


enum kui_zso_result kui_zso_header_parse(const uint8_t header[24u],
                                       uint64_t file_bytes, struct kui_zso_info *info);




enum kui_zso_result kui_zso_header_parse_codec(const uint8_t header[24u],
    uint64_t file_bytes, enum kui_zso_codec codec, struct kui_zso_info *info);


enum kui_zso_result kui_zso_validate_index(const struct kui_zso_info *info,
                                          kui_zso_read_fn read, void *context);





enum kui_zso_result kui_zso_read_block(const struct kui_zso_info *info,
                                     uint32_t block, kui_zso_read_fn read,
                                     void *context, uint8_t out[2048u]);
const char *kui_zso_result_name(enum kui_zso_result result);
# 9 "include/kui/game_image.h" 2

#define KUI_GAME_TRACK_MAX 99u
#define KUI_GAME_NAME_CAP 128u
#define KUI_GAME_GDI_LIMIT 32768u
#define KUI_GAME_RAW_BYTES 2352u
#define KUI_GAME_DATA_BYTES 2048u
#define KUI_GAME_MODE2_BYTES 2336u
#define KUI_GAME_SUBCHANNEL_BYTES 2448u





#define KUI_GAME_READ_WINDOW_SECTORS 16u

#define KUI_GAME_LBA_LIMIT (719999u - 150u + 1u)

enum kui_game_result {
    KUI_GAME_OK, KUI_GAME_INVALID, KUI_GAME_SYNTAX, KUI_GAME_UNSUPPORTED,
    KUI_GAME_NOT_FOUND, KUI_GAME_IO, KUI_GAME_CANCELLED, KUI_GAME_FILE_SIZE,
    KUI_GAME_OVERLAP, KUI_GAME_RANGE, KUI_GAME_GAP, KUI_GAME_AUDIO,
    KUI_GAME_MODE
};







struct kui_game_file_ops {
    void *ctx;
    enum kui_game_result (*stat)(void *ctx, const char *name, uint64_t *bytes);
    enum kui_game_result (*read)(void *ctx, const char *name, uint64_t offset,
                                 void *out, size_t size);
};

struct kui_game_image_track {
    uint32_t start_lba, end_lba;
    unsigned number, control;
    unsigned sector_bytes;
    unsigned sector_mode;
    unsigned data_offset;
    uint64_t file_bytes;
    uint64_t file_offset;
    char name[128u];
};

enum kui_game_image_format {
    KUI_GAME_IMAGE_GDI, KUI_GAME_IMAGE_ISO, KUI_GAME_IMAGE_CUE,
    KUI_GAME_IMAGE_CDI, KUI_GAME_IMAGE_RAW, KUI_GAME_IMAGE_ZSO
};

struct kui_game_image {
    struct kui_game_file_ops files;
    unsigned count;
    enum kui_game_image_format format;
    uint32_t data_lba;
    
# 67 "include/kui/game_image.h" 3 4
   _Bool 
# 67 "include/kui/game_image.h"
        scrambled;
    
# 68 "include/kui/game_image.h" 3 4
   _Bool 
# 68 "include/kui/game_image.h"
        cd_image;



    
# 72 "include/kui/game_image.h" 3 4
   _Bool 
# 72 "include/kui/game_image.h"
        compressed;
    struct kui_zso_info zso;
    struct kui_game_image_track tracks[99u];
};


enum kui_game_audio_class {
    KUI_GAME_AUDIO_NONE, KUI_GAME_AUDIO_GD_LOW_DENSITY_ONLY,
    KUI_GAME_AUDIO_GD_HIGH_DENSITY, KUI_GAME_AUDIO_CD,
    KUI_GAME_AUDIO_UNKNOWN
};

struct kui_game_audio_info {
    enum kui_game_audio_class classification;
    unsigned audio_tracks;
    unsigned candidate_tracks;
    unsigned warning_tracks;
};

enum kui_game_sector_format { KUI_GAME_SECTOR_RAW, KUI_GAME_SECTOR_MODE1 };





enum kui_game_result kui_game_image_open(const void *gdi, size_t size,
    const struct kui_game_file_ops *files, struct kui_game_image *out);




enum kui_game_result kui_game_gdi_layout(const void *gdi,size_t size,struct kui_game_image *out);







enum kui_game_result kui_game_image_open_named(const char *name,
    const struct kui_game_file_ops *files, struct kui_game_image *out);


enum kui_game_result kui_game_image_open_named_codec(const char *name,
    const struct kui_game_file_ops *files, enum kui_zso_codec codec,
    struct kui_game_image *out);



# 120 "include/kui/game_image.h" 3 4
_Bool 
# 120 "include/kui/game_image.h"
    kui_game_image_name_supported(const char *name);
const char *kui_game_image_format_name(enum kui_game_image_format format);
# 131 "include/kui/game_image.h"
enum kui_game_result kui_game_image_audio_info(const struct kui_game_image *image,
    struct kui_game_audio_info *out);




enum kui_game_result kui_game_image_check(const struct kui_game_image *image,
    uint32_t lba, uint32_t count, enum kui_game_sector_format format);
# 151 "include/kui/game_image.h"
enum kui_game_result kui_game_image_read(const struct kui_game_image *image,
    uint32_t lba, uint32_t count, enum kui_game_sector_format format,
    void *out, size_t size);

const char *kui_game_result_name(enum kui_game_result result);
# 5 "include/kui/retail_image.h" 2
# 1 "include/kui/gd_service.h" 1


#define KUI_GD_SERVICE_H 



#define KUI_GD_VECTOR_ADDRESS 0x8c0000bcu
#define KUI_GD_TRACK_MAX 99u
#define KUI_GD_TOC_BYTES 408u
#define KUI_GD_MAX_READ_SECTORS 64u
#define KUI_GD_FAD_OFFSET 150u

enum kui_gd_function {
    KUI_GD_REQUEST = 0, KUI_GD_CHECK = 1, KUI_GD_EXEC = 2,
    KUI_GD_INIT = 3, KUI_GD_DRIVE = 4, KUI_GD_DMA_CALLBACK = 5,
    KUI_GD_DMA_TRANSFER = 6, KUI_GD_DMA_CHECK = 7, KUI_GD_ABORT = 8,
    KUI_GD_RESET = 9, KUI_GD_DATATYPE = 10, KUI_GD_PIO_CALLBACK = 11,
    KUI_GD_PIO_TRANSFER = 12, KUI_GD_PIO_CHECK = 13
};
enum kui_gd_command {
    KUI_GD_PIOREAD = 16, KUI_GD_DMAREAD = 17, KUI_GD_GETTOC2 = 19,
    KUI_GD_COMMAND_INIT = 24, KUI_GD_NOP = 29, KUI_GD_STOP = 33
};
enum kui_gd_status {
    KUI_GD_FAILED = -1, KUI_GD_NOT_FOUND = 0,
    KUI_GD_PROCESSING = 1, KUI_GD_COMPLETED = 2
};


enum kui_gd_error {
    KUI_GD_ERROR_NONE, KUI_GD_ERROR_IO, KUI_GD_ERROR_CANCELLED,
    KUI_GD_ERROR_MEMORY, KUI_GD_ERROR_UNAVAILABLE
};
struct kui_gd_track {
    uint32_t number, control, start_lba, end_lba;
};
struct kui_gd_ops {
    void *context;



    uint8_t *(*map)(void *, uint32_t address, uint32_t bytes, int writing);


    int (*check)(void *, uint32_t lba, uint32_t count, uint32_t sector_bytes);
    int (*read)(void *, uint32_t lba, uint32_t count, uint32_t sector_bytes,
                void *output);
};
struct kui_gd_service {
    struct kui_gd_ops ops;
    struct kui_gd_track tracks[99u];
    uint32_t track_count, guest_begin, guest_end;
    uint32_t sector_part, track_type, sector_bytes;
    uint32_t token, command, lba, count, destination, area, request_bytes;
    uint32_t completed_bytes, error, pending, executing, initialized;
    int32_t status;
};




int kui_gd_service_init(struct kui_gd_service *, const struct kui_gd_track *,
    uint32_t count, const struct kui_gd_ops *, uint32_t guest_begin,
    uint32_t guest_end);
# 82 "include/kui/gd_service.h"
int32_t kui_gd_service_dispatch(struct kui_gd_service *, uint32_t r4,
    uint32_t r5, uint32_t r6, uint32_t r7);
# 6 "include/kui/retail_image.h" 2
# 1 "include/kui/storage.h" 1


#define KUI_STORAGE_H 



enum kui_storage_transport {
    KUI_STORAGE_SCIF = 0,
    KUI_STORAGE_SCI = 1,
    KUI_STORAGE_IDE = 2,
    KUI_STORAGE_AUTO = 3
};
# 7 "include/kui/retail_image.h" 2
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 8 "include/kui/retail_image.h" 2


#define KUI_RETAIL_IMAGE_VERSION 3u
#define KUI_RETAIL_IMAGE_WIRE_BYTES 4096u





#define KUI_RETAIL_IMAGE_TRACKS 99u
#define KUI_RETAIL_IMAGE_SLOTS 160u




#define KUI_RETAIL_EXTENDED_MAP 0
# 37 "include/kui/retail_image.h"
#define KUI_RETAIL_WIRE_SLOTS KUI_RETAIL_IMAGE_SLOTS






enum kui_retail_reader { KUI_RETAIL_READER_STANDARD, KUI_RETAIL_READER_ASYNC,
    KUI_RETAIL_READER_ASYNC_EAGER };
# 54 "include/kui/retail_image.h"
# 1 "include/kui/native_map_capacity.h" 1


#define KUI_NATIVE_MAP_CAPACITY_H 




#define KUI_NATIVE_MAP_CAP_OFFSET 0x160
#define KUI_NATIVE_MAP_CAP_BYTES 16
#define KUI_NATIVE_MAP_CAP_MAGIC "KUINMP01"
#define KUI_NATIVE_MAP_CAP_VERSION 1
#define KUI_NATIVE_MAP_CAP_SLOTS 160



#define KUI_NATIVE_LONG_MAP_VERSION 2
#define KUI_NATIVE_LONG_MAP_SLOTS 224
#define KUI_NATIVE_MAP_STANDALONE_SLOTS 128
#define KUI_NATIVE_MAP_LEGACY_SLOTS 64


# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 23 "include/kui/native_map_capacity.h" 2

# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/string.h" 1 3







#define _STRING_H_ 

# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/_ansi.h" 1 3







#define _ANSIDECL_H_ 

# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/newlib.h" 1 3






#define __NEWLIB_H__ 1


# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/_newlib_version.h" 1 3



#define _NEWLIB_VERSION_H__ 1

#define _NEWLIB_VERSION "4.6.0"
#define __NEWLIB__ 4
#define __NEWLIB_MINOR__ 6
#define __NEWLIB_PATCHLEVEL__ 0
# 11 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/newlib.h" 2 3
# 27 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/newlib.h" 3
#define _ATEXIT_DYNAMIC_ALLOC 1
# 36 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/newlib.h" 3
#define _FSEEK_OPTIMIZATION 1


#define _FVWRITE_IN_STREAMIO 1


#define _HAVE_CC_INHIBIT_LOOP_TO_LIBCALL 1







#define _HAVE_INITFINI_ARRAY 1


#define _HAVE_LONG_DOUBLE 1
# 362 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/newlib.h" 3
#define _LDBL_EQ_DBL 1
# 371 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/newlib.h" 3
#define _MB_LEN_MAX 1
# 382 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/newlib.h" 3
#define _REENT_CHECK_VERIFY 1





#define _UNBUF_STREAM_OPT 1



#define _WANT_IO_C99_FORMATS 1







#define _WANT_IO_LONG_LONG 1
# 420 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/newlib.h" 3
#define _WANT_USE_GDTOA 1





#define _WIDE_ORIENT 1
# 11 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/_ansi.h" 2 3
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/config.h" 1 3

#define __SYS_CONFIG_H__ 

# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/ieeefp.h" 1 3
# 193 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/ieeefp.h" 3
#define __IEEE_LITTLE_ENDIAN 
# 529 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/ieeefp.h" 3
#define __OBSOLETE_MATH_DEFAULT 1


#define __OBSOLETE_MATH __OBSOLETE_MATH_DEFAULT
# 5 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/config.h" 2 3
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/features.h" 1 3
# 22 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/features.h" 3
#define _SYS_FEATURES_H 
# 33 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/features.h" 3
#define __GNUC_PREREQ(maj,min) ((__GNUC__ << 16) + __GNUC_MINOR__ >= ((maj) << 16) + (min))






#define __GNUC_PREREQ__(ma,mi) __GNUC_PREREQ(ma, mi)
# 273 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/features.h" 3
#define __ATFILE_VISIBLE 0





#define __BSD_VISIBLE 0





#define __GNU_VISIBLE 0
# 295 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/features.h" 3
#define __ISO_C_VISIBLE 2011
# 309 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/features.h" 3
#define __LARGEFILE_VISIBLE 0





#define __MISC_VISIBLE 0
# 334 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/features.h" 3
#define __POSIX_VISIBLE 0





#define __SVID_VISIBLE 0
# 354 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/features.h" 3
#define __XSI_VISIBLE 0
# 373 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/features.h" 3
#define __SSP_FORTIFY_LEVEL 0
# 6 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/config.h" 2 3
# 229 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/config.h" 3
#define _POINTER_INT long





#undef __RAND_MAX



#define __RAND_MAX 0x7fffffff
# 253 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/config.h" 3
#define __EXPORT 



#define __IMPORT 






#define _READ_WRITE_RETURN_TYPE int





#define _READ_WRITE_BUFSIZE_TYPE int
# 295 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/config.h" 3
#define _USE_GDTOA 
# 12 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/_ansi.h" 2 3
# 31 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/_ansi.h" 3
#define _BEGIN_STD_C 
#define _END_STD_C 
#define _NOTHROW 



#define _LONG_DOUBLE long double





#define _ATTRIBUTE(attrs) __attribute__ (attrs)
# 69 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/_ansi.h" 3
#define _ELIDABLE_INLINE static __inline__



#define _NOINLINE __attribute__ ((__noinline__))
#define _NOINLINE_STATIC _NOINLINE static
# 11 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/string.h" 2 3
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 1 3
# 11 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
#define _SYS_REENT_H_ 

# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/_ansi.h" 1 3
# 14 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 2 3
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 15 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 2 3
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 1 3
# 43 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 3
#define _SYS_CDEFS_H_ 

# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_default_types.h" 1 3





#define _MACHINE__DEFAULT_TYPES_H 
# 15 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_default_types.h" 3
#define __EXP(x) __ ##x ##__
# 26 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_default_types.h" 3
#define __have_longlong64 1






#define __have_long32 1








# 41 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_default_types.h" 3
typedef signed char __int8_t;

typedef unsigned char __uint8_t;



#define ___int8_t_defined 1







typedef short int __int16_t;

typedef short unsigned int __uint16_t;



#define ___int16_t_defined 1
# 77 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_default_types.h" 3
typedef long int __int32_t;

typedef long unsigned int __uint32_t;



#define ___int32_t_defined 1
# 103 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_default_types.h" 3
typedef long long int __int64_t;

typedef long long unsigned int __uint64_t;



#define ___int64_t_defined 1
# 134 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_default_types.h" 3
typedef signed char __int_least8_t;

typedef unsigned char __uint_least8_t;



#define ___int_least8_t_defined 1
# 160 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_default_types.h" 3
typedef short int __int_least16_t;

typedef short unsigned int __uint_least16_t;



#define ___int_least16_t_defined 1
# 182 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_default_types.h" 3
typedef long int __int_least32_t;

typedef long unsigned int __uint_least32_t;



#define ___int_least32_t_defined 1
# 200 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_default_types.h" 3
typedef long long int __int_least64_t;

typedef long long unsigned int __uint_least64_t;



#define ___int_least64_t_defined 1







typedef long long int __intmax_t;







typedef long long unsigned int __uintmax_t;







typedef int __intptr_t;

typedef unsigned int __uintptr_t;
# 244 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_default_types.h" 3
#undef __EXP
# 46 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 2 3

# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 48 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 2 3

#define __PMT(args) args
#define __DOTS , ...
#define __THROW 


#define __ASMNAME(cname) __XSTRING (__USER_LABEL_PREFIX__) cname


#define __ptr_t void *
#define __long_double_t long double

#define __attribute_malloc__ 
#define __attribute_pure__ 
#define __attribute_format_strfmon__(a,b) 
#define __flexarr [0]


#define __bounded 
#define __unbounded 
#define __ptrvalue 
# 94 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 3
#define __BEGIN_DECLS 
#define __END_DECLS 
# 107 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 3
#define __GNUCLIKE_ASM 3
#define __GNUCLIKE_MATH_BUILTIN_CONSTANTS 



#define __GNUCLIKE___TYPEOF 1
#define __GNUCLIKE___SECTION 1

#define __GNUCLIKE_CTOR_SECTION_HANDLING 1

#define __GNUCLIKE_BUILTIN_CONSTANT_P 1


#define __GNUCLIKE_BUILTIN_VARARGS 1
#define __GNUCLIKE_BUILTIN_STDARG 1
#define __GNUCLIKE_BUILTIN_VAALIST 1


#define __GNUC_VA_LIST_COMPATIBILITY 1




#define __compiler_membar() __asm __volatile(" " : : : "memory")

#define __GNUCLIKE_BUILTIN_NEXT_ARG 1
#define __GNUCLIKE_MATH_BUILTIN_RELOPS 

#define __GNUCLIKE_BUILTIN_MEMCPY 1


#define __CC_SUPPORTS_INLINE 1
#define __CC_SUPPORTS___INLINE 1
#define __CC_SUPPORTS___INLINE__ 1

#define __CC_SUPPORTS___FUNC__ 1
#define __CC_SUPPORTS_WARNING 1

#define __CC_SUPPORTS_VARADIC_XXX 1

#define __CC_SUPPORTS_DYNAMIC_ARRAY_INIT 1
# 164 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 3
#define __P(protos) protos
#define __CONCAT1(x,y) x ## y
#define __CONCAT(x,y) __CONCAT1(x,y)
#define __STRING(x) #x
#define __XSTRING(x) __STRING(x)

#define __const const
#define __signed signed
#define __volatile volatile
# 217 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 3
#define __weak_symbol __attribute__((__weak__))
# 230 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 3
#define __dead2 __attribute__((__noreturn__))
#define __pure2 __attribute__((__const__))
#define __unused __attribute__((__unused__))
#define __used __attribute__((__used__))
#define __packed __attribute__((__packed__))
#define __aligned(x) __attribute__((__aligned__(x)))
#define __section(x) __attribute__((__section__(x)))


#define __alloc_size(x) __attribute__((__alloc_size__(x)))
#define __alloc_size2(n,x) __attribute__((__alloc_size__(n, x)))





#define __alloc_align(x) __attribute__((__alloc_align__(x)))
# 338 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 3
#define __generic(expr,t,yes,no) _Generic(expr, t: yes, default: no)
# 356 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 3
#define __min_size(x) static (x)





#define __malloc_like __attribute__((__malloc__))
#define __pure __attribute__((__pure__))






#define __always_inline __inline__ __attribute__((__always_inline__))





#define __noinline __attribute__ ((__noinline__))





#define __nonnull(x) __attribute__((__nonnull__ x))
#define __nonnull_all __attribute__((__nonnull__))






#define __fastcall __attribute__((__fastcall__))
#define __result_use_check __attribute__((__warn_unused_result__))






#define __returns_twice __attribute__((__returns_twice__))





#define __unreachable() __builtin_unreachable()
# 421 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 3
#define __restrict restrict
# 434 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 3
#define __restrict_arr restrict
# 468 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 3
#define __predict_true(exp) __builtin_expect((exp), 1)
#define __predict_false(exp) __builtin_expect((exp), 0)






#define __null_sentinel __attribute__((__sentinel__))
#define __exported __attribute__((__visibility__("default")))


#define __hidden __attribute__((__visibility__("hidden")))
# 490 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 3
#define __offsetof(type,field) offsetof(type, field)
#define __rangeof(type,start,end) (__offsetof(type, end) - __offsetof(type, start))
# 501 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 3
#define __containerof(x,s,m) ({ const volatile __typeof(((s *)0)->m) *__x = (x); __DEQUALIFY(s *, (const volatile char *)__x - __offsetof(s, m));})
# 523 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 3
#define __printflike(fmtarg,firstvararg) __attribute__((__format__ (__printf__, fmtarg, firstvararg)))

#define __scanflike(fmtarg,firstvararg) __attribute__((__format__ (__scanf__, fmtarg, firstvararg)))

#define __format_arg(fmtarg) __attribute__((__format_arg__ (fmtarg)))
#define __strfmonlike(fmtarg,firstvararg) __attribute__((__format__ (__strfmon__, fmtarg, firstvararg)))

#define __strftimelike(fmtarg,firstvararg) __attribute__((__format__ (__strftime__, fmtarg, firstvararg)))
# 540 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 3
#define __printf0like(fmtarg,firstvararg) 



#define __strong_reference(sym,aliassym) extern __typeof (sym) aliassym __attribute__ ((__alias__ (#sym)))



#define __weak_reference(sym,alias) __asm__(".weak " #alias); __asm__(".equ " #alias ", " #sym)


#define __warn_references(sym,msg) __asm__(".section .gnu.warning." #sym); __asm__(".asciz \"" msg "\""); __asm__(".previous")



#define __sym_compat(sym,impl,verid) __asm__(".symver " #impl ", " #sym "@" #verid)

#define __sym_default(sym,impl,verid) __asm__(".symver " #impl ", " #sym "@@" #verid)
# 592 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 3
#define __FBSDID(s) struct __hack



#define __RCSID(s) struct __hack



#define __RCSID_SOURCE(s) struct __hack



#define __SCCSID(s) struct __hack



#define __COPYRIGHT(s) struct __hack



#define __DECONST(type,var) ((type)(__uintptr_t)(const void *)(var))



#define __DEVOLATILE(type,var) ((type)(__uintptr_t)(volatile void *)(var))



#define __DEQUALIFY(type,var) ((type)(__uintptr_t)(const volatile void *)(var))






#define _Nonnull 
#define _Nullable 
#define _Null_unspecified 
#define __NULLABILITY_PRAGMA_PUSH 
#define __NULLABILITY_PRAGMA_POP 
# 652 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 3
#define __arg_type_tag(arg_kind,arg_idx,type_tag_idx) 
#define __datatype_type_tag(kind,type) 
# 671 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 3
#define __lock_annotate(x) 





#define __lockable __lock_annotate(lockable)


#define __locks_exclusive(...) __lock_annotate(exclusive_lock_function(__VA_ARGS__))

#define __locks_shared(...) __lock_annotate(shared_lock_function(__VA_ARGS__))



#define __trylocks_exclusive(...) __lock_annotate(exclusive_trylock_function(__VA_ARGS__))

#define __trylocks_shared(...) __lock_annotate(shared_trylock_function(__VA_ARGS__))



#define __unlocks(...) __lock_annotate(unlock_function(__VA_ARGS__))


#define __asserts_exclusive(...) __lock_annotate(assert_exclusive_lock(__VA_ARGS__))

#define __asserts_shared(...) __lock_annotate(assert_shared_lock(__VA_ARGS__))



#define __requires_exclusive(...) __lock_annotate(exclusive_locks_required(__VA_ARGS__))

#define __requires_shared(...) __lock_annotate(shared_locks_required(__VA_ARGS__))

#define __requires_unlocked(...) __lock_annotate(locks_excluded(__VA_ARGS__))



#define __no_lock_analysis __lock_annotate(no_thread_safety_analysis)
# 726 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/cdefs.h" 3
#define __nosanitizeaddress 
#define __nosanitizememory 
#define __nosanitizethread 



#define __guarded_by(x) __lock_annotate(guarded_by(x))
#define __pt_guarded_by(x) __lock_annotate(pt_guarded_by(x))




#define __builtin_is_aligned(x,align) (((__uintptr_t)(x) & ((align) - 1)) == 0)



#define __builtin_align_up(x,align) ((__typeof__(x))(((__uintptr_t)(x)+((align)-1))&(~((align)-1))))



#define __builtin_align_down(x,align) ((__typeof__(x))((x)&(~((align)-1))))



#define __align_up(x,y) __builtin_align_up(x, y)
#define __align_down(x,y) __builtin_align_down(x, y)
#define __is_aligned(x,y) __builtin_is_aligned(x, y)
# 16 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 2 3
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/_types.h" 1 3
# 20 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/_types.h" 3
#define _SYS__TYPES_H 

#define __need_size_t 
#define __need_wint_t 
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 173 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
#undef __need_ptrdiff_t
# 252 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
#undef __need_size_t
# 364 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
#undef __need_wchar_t




#define _WINT_T 




typedef unsigned int wint_t;

#undef __need_wint_t
# 414 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
#undef NULL




#define NULL ((void *)0)





#undef __need_NULL




#undef offsetof
#define offsetof(TYPE,MEMBER) __builtin_offsetof (TYPE, MEMBER)
# 25 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/_types.h" 2 3


# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/machine/_types.h" 1 3





#define _MACHINE__TYPES_H 
# 28 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/_types.h" 2 3


typedef long __blkcnt_t;



typedef long __blksize_t;



typedef __uint64_t __fsblkcnt_t;



typedef __uint32_t __fsfilcnt_t;



typedef long _off_t;





typedef int __pid_t;



typedef short __dev_t;



typedef unsigned short __uid_t;


typedef unsigned short __gid_t;



typedef __uint32_t __id_t;





typedef unsigned long __ino_t;
# 90 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/_types.h" 3
typedef __uint32_t __mode_t;





__extension__ typedef long long _off64_t;





typedef _off_t __off_t;


typedef _off64_t __loff_t;


typedef long __key_t;







typedef long _fpos_t;
# 127 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/_types.h" 3
#undef __size_t



typedef unsigned int __size_t;
# 146 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/_types.h" 3
#define unsigned signed
typedef signed int _ssize_t;
#undef unsigned
# 158 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/_types.h" 3
typedef _ssize_t __ssize_t;



typedef struct
{
  int __count;
  union
  {
    wint_t __wch;
    unsigned char __wchb[4];
  } __value;
} _mbstate_t;




typedef void *_iconv_t;



#define _CLOCK_T_ unsigned long


typedef unsigned long __clock_t;




#define _TIME_T_ __int_least64_t

typedef __int_least64_t __time_t;


#define _CLOCKID_T_ unsigned long


typedef unsigned long __clockid_t;


typedef long __daddr_t;


#define _TIMER_T_ unsigned long
typedef unsigned long __timer_t;


typedef __uint8_t __sa_family_t;



typedef __uint32_t __socklen_t;


typedef int __nl_item;
typedef unsigned short __nlink_t;
typedef long __suseconds_t;
typedef unsigned long __useconds_t;







typedef __builtin_va_list __va_list;
# 17 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 2 3

#define _NULL 0



#define __Long long
typedef unsigned long __ULong;
# 35 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/lock.h" 1 3
# 20 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/lock.h" 3
#define __SYS_LOCK_H__ 






typedef struct {
    void* owner;
    int nest;
    volatile int lock;
} __newlib_recursive_lock_t;

#define __NEWLIB_RECURSIVE_LOCK_INIT { (void *)0, 0, 0 }

typedef volatile int __newlib_lock_t;
#define __NEWLIB_LOCK_INIT 0

typedef unsigned long int _COND_T;
typedef __newlib_lock_t _LOCK_T;
typedef __newlib_recursive_lock_t _LOCK_RECURSIVE_T;

#define __LOCK_INIT(class,lock) class _LOCK_T lock = __NEWLIB_LOCK_INIT;
#define __LOCK_INIT_RECURSIVE(class,lock) class _LOCK_RECURSIVE_T lock = __NEWLIB_RECURSIVE_LOCK_INIT;
#define __lock_init(lock) __newlib_lock_init(&(lock))
#define __lock_init_recursive(lock) __newlib_lock_init_recursive(&(lock))
#define __lock_close(lock) __newlib_lock_close(&(lock))
#define __lock_close_recursive(lock) __newlib_lock_close_recursive(&(lock))
#define __lock_acquire(lock) __newlib_lock_acquire(&(lock))
#define __lock_acquire_recursive(lock) __newlib_lock_acquire_recursive(&(lock))
#define __lock_try_acquire(lock) __newlib_lock_try_acquire(&(lock))
#define __lock_try_acquire_recursive(lock) __newlib_lock_try_acquire_recursive(&(lock))
#define __lock_release(lock) __newlib_lock_release(&(lock))
#define __lock_release_recursive(lock) __newlib_lock_release_recursive(&(lock))

void __newlib_lock_init(__newlib_lock_t*);
void __newlib_lock_close(__newlib_lock_t*);
void __newlib_lock_acquire(__newlib_lock_t*);
int __newlib_lock_try_acquire(__newlib_lock_t*);
void __newlib_lock_release(__newlib_lock_t*);

void __newlib_lock_init_recursive(__newlib_recursive_lock_t*);
void __newlib_lock_close_recursive(__newlib_recursive_lock_t*);
void __newlib_lock_acquire_recursive(__newlib_recursive_lock_t*);
int __newlib_lock_try_acquire_recursive(__newlib_recursive_lock_t*);
void __newlib_lock_release_recursive(__newlib_recursive_lock_t*);




# 36 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 2 3
typedef _LOCK_RECURSIVE_T _flock_t;







struct _reent;

struct __locale_t;






struct _Bigint
{
  struct _Bigint *_next;
  int _k, _maxwds, _sign, _wds;
  __ULong _x[1];
};


struct __tm
{
  int __tm_sec;
  int __tm_min;
  int __tm_hour;
  int __tm_mday;
  int __tm_mon;
  int __tm_year;
  int __tm_wday;
  int __tm_yday;
  int __tm_isdst;
};





#define _ATEXIT_SIZE 32

struct _on_exit_args {
 void * _fnargs[32];
 void * _dso_handle[32];

 __ULong _fntypes;


 __ULong _is_cxa;
};
# 99 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
struct _atexit {
 struct _atexit *_next;
 int _ind;

 void (*_fns[32])(void);
        struct _on_exit_args _on_exit_args;
};
#define _ATEXIT_INIT {_NULL, 0, {_NULL}, {{_NULL}, {_NULL}, 0, 0}}
# 116 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
struct __sbuf {
 unsigned char *_base;
 int _size;
};
# 146 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
#define _REENT_SMALL_CHECK_INIT(ptr) 






struct __sFILE {
  unsigned char *_p;
  int _r;
  int _w;
  short _flags;
  short _file;
  struct __sbuf _bf;
  int _lbfsize;






  void * _cookie;

  int (*_read) (struct _reent *, void *,
        char *, int);
  int (*_write) (struct _reent *, void *,
         const char *,
         int);
  _fpos_t (*_seek) (struct _reent *, void *, _fpos_t, int);
  int (*_close) (struct _reent *, void *);


  struct __sbuf _ub;
  unsigned char *_up;
  int _ur;


  unsigned char _ubuf[3];
  unsigned char _nbuf[1];


  struct __sbuf _lb;


  int _blksize;
  _off_t _offset;


  struct _reent *_data;



  _flock_t _lock;

  _mbstate_t _mbstate;
  int _flags2;
};
# 270 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
typedef struct __sFILE __FILE;



extern __FILE __sf[3];

struct _glue
{
  struct _glue *_next;
  int _niobs;
  __FILE *_iobs;
};

extern struct _glue __sglue;
# 299 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
#define _RAND48_SEED_0 (0x330e)
#define _RAND48_SEED_1 (0xabcd)
#define _RAND48_SEED_2 (0x1234)
#define _RAND48_MULT_0 (0xe66d)
#define _RAND48_MULT_1 (0xdeec)
#define _RAND48_MULT_2 (0x0005)
#define _RAND48_ADD (0x000b)
struct _rand48 {
  unsigned short _seed[3];
  unsigned short _mult[3];
  unsigned short _add;




};


#define _REENT_EMERGENCY_SIZE 25
#define _REENT_ASCTIME_SIZE 26
#define _REENT_SIGNAL_SIZE 24
# 330 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
#define _REENT_INIT_RESERVED_0 
#define _REENT_INIT_RESERVED_1 
#define _REENT_INIT_RESERVED_2 
#define _REENT_INIT_RESERVED_6_7 
#define _REENT_INIT_RESERVED_8 
# 580 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
struct _reent
{
  int _errno;




  __FILE *_stdin, *_stdout, *_stderr;

  int _inc;
  char _emergency[25];




  struct __locale_t *_locale;





  void (*__cleanup) (struct _reent *);


  struct _Bigint *_result;
  int _result_k;
  struct _Bigint *_p5s;
  struct _Bigint **_freelist;


  int _cvtlen;
  char *_cvtbuf;

  union
    {
      struct
        {



          char * _strtok_last;
          char _asctime_buf[26];
          struct __tm _localtime_buf;
          int _gamma_signgam;
          __extension__ unsigned long long _rand_next;
          struct _rand48 _r48;
          _mbstate_t _mblen_state;
          _mbstate_t _mbtowc_state;
          _mbstate_t _wctomb_state;
          char _l64a_buf[8];
          char _signal_buf[24];
          int _getdate_err;
          _mbstate_t _mbrlen_state;
          _mbstate_t _mbrtowc_state;
          _mbstate_t _mbsrtowcs_state;
          _mbstate_t _wcrtomb_state;
          _mbstate_t _wcsrtombs_state;
   int _h_errno;
# 653 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
        } _reent;







    } _new;







  void (**_sig_func)(int);
};

#define _REENT_INIT(var) { 0, &__sf[0], &__sf[1], &__sf[2], 0, "", _REENT_INIT_RESERVED_1 _NULL, _REENT_INIT_RESERVED_0 _NULL, _NULL, 0, _NULL, _NULL, 0, _NULL, { { _REENT_INIT_RESERVED_2 _NULL, "", {0, 0, 0, 0, 0, 0, 0, 0, 0}, 0, 1, { {_RAND48_SEED_0, _RAND48_SEED_1, _RAND48_SEED_2}, {_RAND48_MULT_0, _RAND48_MULT_1, _RAND48_MULT_2}, _RAND48_ADD }, {0, {0}}, {0, {0}}, {0, {0}}, "", "", 0, {0, {0}}, {0, {0}}, {0, {0}}, {0, {0}}, {0, {0}}, 0 } }, _REENT_INIT_RESERVED_6_7 _NULL }
# 720 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
#define _REENT_INIT_PTR_ZEROED(var) { (var)->_stdin = &__sf[0]; (var)->_stdout = &__sf[1]; (var)->_stderr = &__sf[2]; (var)->_new._reent._rand_next = 1; (var)->_new._reent._r48._seed[0] = _RAND48_SEED_0; (var)->_new._reent._r48._seed[1] = _RAND48_SEED_1; (var)->_new._reent._r48._seed[2] = _RAND48_SEED_2; (var)->_new._reent._r48._mult[0] = _RAND48_MULT_0; (var)->_new._reent._r48._mult[1] = _RAND48_MULT_1; (var)->_new._reent._r48._mult[2] = _RAND48_MULT_2; (var)->_new._reent._r48._add = _RAND48_ADD; }
# 734 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
#define _REENT_CHECK_RAND48(ptr) 
#define _REENT_CHECK_MP(ptr) 
#define _REENT_CHECK_TM(ptr) 
#define _REENT_CHECK_ASCTIME_BUF(ptr) 
#define _REENT_CHECK_EMERGENCY(ptr) 
#define _REENT_CHECK_MISC(ptr) 
#define _REENT_CHECK_SIGNAL_BUF(ptr) 

#define _REENT_SIGNGAM(ptr) ((ptr)->_new._reent._gamma_signgam)
#define _REENT_RAND_NEXT(ptr) ((ptr)->_new._reent._rand_next)
#define _REENT_RAND48_SEED(ptr) ((ptr)->_new._reent._r48._seed)
#define _REENT_RAND48_MULT(ptr) ((ptr)->_new._reent._r48._mult)
#define _REENT_RAND48_ADD(ptr) ((ptr)->_new._reent._r48._add)
#define _REENT_MP_RESULT(ptr) ((ptr)->_result)
#define _REENT_MP_RESULT_K(ptr) ((ptr)->_result_k)
#define _REENT_MP_P5S(ptr) ((ptr)->_p5s)
#define _REENT_MP_FREELIST(ptr) ((ptr)->_freelist)
#define _REENT_ASCTIME_BUF(ptr) ((ptr)->_new._reent._asctime_buf)
#define _REENT_TM(ptr) (&(ptr)->_new._reent._localtime_buf)
#define _REENT_STRTOK_LAST(ptr) ((ptr)->_new._reent._strtok_last)
#define _REENT_MBLEN_STATE(ptr) ((ptr)->_new._reent._mblen_state)
#define _REENT_MBTOWC_STATE(ptr) ((ptr)->_new._reent._mbtowc_state)
#define _REENT_WCTOMB_STATE(ptr) ((ptr)->_new._reent._wctomb_state)
#define _REENT_MBRLEN_STATE(ptr) ((ptr)->_new._reent._mbrlen_state)
#define _REENT_MBRTOWC_STATE(ptr) ((ptr)->_new._reent._mbrtowc_state)
#define _REENT_MBSRTOWCS_STATE(ptr) ((ptr)->_new._reent._mbsrtowcs_state)
#define _REENT_WCRTOMB_STATE(ptr) ((ptr)->_new._reent._wcrtomb_state)
#define _REENT_WCSRTOMBS_STATE(ptr) ((ptr)->_new._reent._wcsrtombs_state)
# 770 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
#define _REENT_L64A_BUF(ptr) ((ptr)->_new._reent._l64a_buf)
#define _REENT_SIGNAL_BUF(ptr) ((ptr)->_new._reent._signal_buf)
#define _REENT_GETDATE_ERR_P(ptr) (&((ptr)->_new._reent._getdate_err))






#define _REENT_CLEANUP(_ptr) ((_ptr)->__cleanup)
#define _REENT_CVTBUF(_ptr) ((_ptr)->_cvtbuf)
#define _REENT_CVTLEN(_ptr) ((_ptr)->_cvtlen)
#define _REENT_EMERGENCY(_ptr) ((_ptr)->_emergency)
#define _REENT_ERRNO(_ptr) ((_ptr)->_errno)
#define _REENT_INC(_ptr) ((_ptr)->_inc)
#define _REENT_LOCALE(_ptr) ((_ptr)->_locale)
#define _REENT_SIG_FUNC(_ptr) ((_ptr)->_sig_func)
#define _REENT_STDIN(_ptr) ((_ptr)->_stdin)
#define _REENT_STDOUT(_ptr) ((_ptr)->_stdout)
#define _REENT_STDERR(_ptr) ((_ptr)->_stderr)

#define _REENT_INIT_PTR(var) { memset((var), 0, sizeof(*(var))); _REENT_INIT_PTR_ZEROED(var); }
# 802 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
#define __ATTRIBUTE_IMPURE_PTR__ 


extern struct _reent *_impure_ptr ;


#define __ATTRIBUTE_IMPURE_DATA__ 


extern struct _reent _impure_data ;
# 821 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
#define _REENT _impure_ptr


#define _REENT_IS_NULL(_ptr) ((_ptr) == NULL)

#define _GLOBAL_REENT (&_impure_data)
# 923 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/reent.h" 3
#define _Kmax (sizeof (size_t) << 3)

extern struct _atexit *__atexit;
extern struct _atexit __atexit0;

extern void (*__stdio_exit_handler) (void);

void _reclaim_reent (struct _reent *);

extern int _fwalk_sglue (struct _reent *, int (*)(struct _reent *, __FILE *),
    struct _glue *);
# 12 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/string.h" 2 3



#define __need_size_t 
#define __need_NULL 
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 173 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
#undef __need_ptrdiff_t
# 252 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
#undef __need_size_t
# 364 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
#undef __need_wchar_t
# 414 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 3 4
#undef NULL




#define NULL ((void *)0)





#undef __need_NULL




#undef offsetof
#define offsetof(TYPE,MEMBER) __builtin_offsetof (TYPE, MEMBER)
# 18 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/string.h" 2 3
# 27 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/string.h" 3


void * memchr (const void *, int, size_t);
int memcmp (const void *, const void *, size_t);
void * memcpy (void *restrict, const void *restrict, size_t);
void * memmove (void *, const void *, size_t);
void * memset (void *, int, size_t);
char *strcat (char *restrict, const char *restrict);
char *strchr (const char *, int);
int strcmp (const char *, const char *);
int strcoll (const char *, const char *);
char *strcpy (char *restrict, const char *restrict);
size_t strcspn (const char *, const char *);
char *strerror (int);
size_t strlen (const char *);
char *strncat (char *restrict, const char *restrict, size_t);
int strncmp (const char *, const char *, size_t);
char *strncpy (char *restrict, const char *restrict, size_t);
char *strpbrk (const char *, const char *);
char *strrchr (const char *, int);
size_t strspn (const char *, const char *);
char *strstr (const char *, const char *);

char *strtok (char *restrict, const char *restrict);

size_t strxfrm (char *restrict, const char *restrict, size_t);
# 88 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/string.h" 3
char *_strdup_r (struct _reent *, const char *);



char *_strndup_r (struct _reent *, const char *, size_t);
# 114 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/string.h" 3
char * _strerror_r (struct _reent *, int, int, int *);
# 177 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/string.h" 3
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/sys/string.h" 1 3
# 178 "/home/user/K-UI-NeXT/.deps/sh-elf/sh-elf/include/string.h" 2 3


# 25 "include/kui/native_map_capacity.h" 2


# 26 "include/kui/native_map_capacity.h"
static inline unsigned kui_native_map_capacity(const void *module,size_t bytes) {
    static const uint8_t empty[16]={0};
    if(!module || bytes<0x160 +16)return 0;
    const uint8_t *record=(const uint8_t *)module+0x160;
    if(!memcmp(record,empty,sizeof(empty)))return 64;
    const unsigned slots=record[12];





    static const uint8_t version[4]={1,0,0,0};
    if(memcmp(record,"KUINMP01",8u) || memcmp(record+8u,version,sizeof(version)) ||
       record[13] || record[14] || record[15])return 0;
    return slots==160 || slots==128 ? slots : 0;
}
# 55 "include/kui/retail_image.h" 2







#define KUI_RETAIL_ASYNC_SLOTS KUI_NATIVE_MAP_CAP_SLOTS
# 88 "include/kui/retail_image.h"
_Static_assert(160 == 160 &&
    160 == 160,
    "The native map record must match both decoder admission and resident capacity");

#define KUI_RETAIL_IMAGE_MAX_SECTORS 64u
#define KUI_RETAIL_IMAGE_BOOT_MAX (12u * 1024u * 1024u)
# 104 "include/kui/retail_image.h"
struct kui_retail_track {
    uint32_t start_lba, end_lba;
    uint16_t first_extent;
    uint8_t extent_count;
    uint8_t control;
};


#define KUI_RETAIL_TRACK_COOKED 0x80u
#define KUI_RETAIL_TRACK_MODE2 0x40u
#define KUI_RETAIL_TRACK_2336 0x20u
#define KUI_RETAIL_TRACK_2448 0x10u
#define KUI_RETAIL_TRACK_OFFSET_HIGH 0x08u
static inline uint32_t kui_retail_track_control(const struct kui_retail_track *t) {
    return t->control & 4u;
}
static inline uint32_t kui_retail_track_first_extent(const struct kui_retail_track *t) {
    return t->first_extent & 255u;
}
static inline uint32_t kui_retail_track_file_offset(const struct kui_retail_track *t) {
    return (t->first_extent >> 8) | ((t->control & 0x08u) << 5);
}
static inline uint32_t kui_retail_track_sector_bytes(const struct kui_retail_track *t) {
    return (t->control & 0x80u) ? 2048u :
        (t->control & 0x20u) ? 2336u :
        (t->control & 0x10u) ? 2448u : 2352u;
}
static inline uint32_t kui_retail_track_header_bytes(const struct kui_retail_track *t) {
    return (t->control & 0x80u) ? 0u :
        (t->control & 0x20u) ? 8u :
        (t->control & 0x40u) ? 24u : 16u;
}
#define KUI_RETAIL_IMAGE_CD 1u
#define KUI_RETAIL_IMAGE_SCRAMBLED 2u
#define KUI_RETAIL_IMAGE_BOOT_CRC 4u
struct kui_retail_extent { uint32_t file_block, card_lba, blocks; };
union kui_retail_slot {
    struct kui_retail_track track;
    struct kui_retail_extent extent;
};
_Static_assert(sizeof(union kui_retail_slot) == 12u, "retail map slot size");
_Static_assert(99u <= 99u, "GD track numbers");
struct kui_retail_manifest {
    uint64_t card_sectors, partition_start, partition_end;
    uint32_t track_count, extent_count, session_lba, boot_lba, boot_bytes;
    uint32_t storage_transport;
    uint32_t reader;
    uint32_t flags;



    uint32_t boot_crc32, ip_crc32, gdi_crc32;
    char title[128], product[16], bootfile[24], region[16];
    union kui_retail_slot slots[160];
};
# 167 "include/kui/retail_image.h"
enum kui_game_result kui_retail_manifest_validate(const struct kui_retail_manifest *);
enum kui_game_result kui_retail_manifest_encode(const struct kui_retail_manifest *,
    uint8_t out[4096u]);




#define KUI_RETAIL_CE_MAP_SLOTS 96u
enum kui_game_result kui_retail_manifest_encode_capacity(const struct kui_retail_manifest *,
    uint8_t out[4096u], uint32_t async_slots);
enum kui_game_result kui_retail_manifest_decode(
    const uint8_t wire[4096u], struct kui_retail_manifest *);
uint32_t kui_retail_crc32(uint32_t previous, const void *, size_t);





typedef int (*kui_retail_read_block)(void *, uint32_t, uint8_t[512]);
# 197 "include/kui/retail_image.h"
typedef int (*kui_retail_read_run)(void *, uint32_t lba, uint32_t available,
                                  uint8_t[512]);
struct kui_retail_image {
    const struct kui_retail_manifest *manifest;
    kui_retail_read_block read_block;
    kui_retail_read_run read_run;
    void *context;
    uint32_t blocks_read, cached_lba, cache_valid;


    _Alignas(32) uint8_t block[512];
};
_Static_assert(
# 209 "include/kui/retail_image.h" 3 4
              __builtin_offsetof (
# 209 "include/kui/retail_image.h"
              struct kui_retail_image
# 209 "include/kui/retail_image.h" 3 4
              , 
# 209 "include/kui/retail_image.h"
              block
# 209 "include/kui/retail_image.h" 3 4
              ) 
# 209 "include/kui/retail_image.h"
                                                       % 32u == 0,
               "retail sector must begin on its own cache line");
enum kui_game_result kui_retail_image_init(struct kui_retail_image *,
    const struct kui_retail_manifest *, kui_retail_read_block, void *);
enum kui_game_result kui_retail_image_check(const struct kui_retail_manifest *,
    uint32_t lba, uint32_t count, enum kui_game_sector_format);



enum kui_game_result kui_retail_image_check_validated(const struct kui_retail_manifest *,
    uint32_t lba, uint32_t count, enum kui_game_sector_format);
# 231 "include/kui/retail_image.h"
enum kui_game_result kui_retail_image_read(struct kui_retail_image *,
    uint32_t lba, uint32_t count, enum kui_game_sector_format, void *, size_t);





enum kui_game_result kui_retail_image_read_part(struct kui_retail_image *,
    uint32_t lba, uint32_t skip, uint32_t bytes, enum kui_game_sector_format, void *out);







enum kui_retail_header {
    KUI_RETAIL_HEADER_OK, KUI_RETAIL_HEADER_SYNC, KUI_RETAIL_HEADER_MODE,
    KUI_RETAIL_HEADER_ADDRESS
};
enum kui_retail_header kui_retail_sector_header(const uint8_t raw[2352u],
    uint32_t lba);
# 5 "include/kui/retail_cursor.h" 2
# 21 "include/kui/retail_cursor.h"
typedef void (*kui_retail_cursor_write)(void *context, uint32_t offset,
    const uint8_t *bytes, uint32_t count);
struct kui_retail_cursor {
    const struct kui_retail_manifest *manifest;
    kui_retail_cursor_write write;
    void *context;
    uint32_t lba, count, raw;
    uint32_t done;
    uint32_t offset;
    uint32_t track;
    uint32_t block;
    uint32_t run;
    uint32_t subheader;
};

enum kui_game_result kui_retail_cursor_begin(struct kui_retail_cursor *,
    const struct kui_retail_manifest *, uint32_t lba, uint32_t count,
    enum kui_game_sector_format, kui_retail_cursor_write, void *context);



enum kui_game_result kui_retail_cursor_feed(struct kui_retail_cursor *, const uint8_t block[512]);
# 11 "include/kui/native_readahead.h" 2
# 1 "src/loader/sci_stream.h" 1


#define KUI_SCI_STREAM_H 

# 1 "src/loader/sd_reader.h" 1


#define KUI_LOADER_SD_READER_H 


# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 7 "src/loader/sd_reader.h" 2






struct kui_loader_sd_bus {
    void *ctx;
    void (*begin)(void *ctx);
    void (*end)(void *ctx);
    void (*select)(void *ctx, 
# 17 "src/loader/sd_reader.h" 3 4
                             _Bool 
# 17 "src/loader/sd_reader.h"
                                  selected);
    uint8_t (*transfer)(void *ctx, uint8_t data, 
# 18 "src/loader/sd_reader.h" 3 4
                                                _Bool 
# 18 "src/loader/sd_reader.h"
                                                     slow);
    uint32_t (*ticks)(void *ctx);
# 30 "src/loader/sd_reader.h"
    
# 30 "src/loader/sd_reader.h" 3 4
   _Bool 
# 30 "src/loader/sd_reader.h"
        (*transfer_block)(void *ctx, const uint8_t *tx, uint8_t *rx,
                           size_t count, 
# 31 "src/loader/sd_reader.h" 3 4
                                        _Bool 
# 31 "src/loader/sd_reader.h"
                                             slow, uint16_t *crc_out);
};

enum kui_loader_sd_result {
    KUI_LOADER_SD_OK = 0,
    KUI_LOADER_SD_ARGUMENT,
    KUI_LOADER_SD_NOT_READY,
    KUI_LOADER_SD_TIMEOUT,
    KUI_LOADER_SD_COMMAND,
    KUI_LOADER_SD_TOKEN,
    KUI_LOADER_SD_CRC,
    KUI_LOADER_SD_CAPACITY,
    KUI_LOADER_SD_RANGE,
    KUI_LOADER_SD_UNSUPPORTED
};

struct kui_loader_sd {
    struct kui_loader_sd_bus bus;
    uint64_t blocks;
    
# 50 "src/loader/sd_reader.h" 3 4
   _Bool 
# 50 "src/loader/sd_reader.h"
        high_capacity;
    
# 51 "src/loader/sd_reader.h" 3 4
   _Bool 
# 51 "src/loader/sd_reader.h"
        ready;
    
# 52 "src/loader/sd_reader.h" 3 4
   _Bool 
# 52 "src/loader/sd_reader.h"
        slow;
    uint8_t last_command;
    uint8_t last_response;
};

#define KUI_LOADER_SD_MAX_READ_BLOCKS 128u



enum kui_loader_sd_result kui_loader_sd_init(struct kui_loader_sd *card);
enum kui_loader_sd_result kui_loader_sd_init_bus(
    struct kui_loader_sd *card, const struct kui_loader_sd_bus *bus);
enum kui_loader_sd_result kui_loader_sd_read(
    struct kui_loader_sd *card, uint32_t lba, uint32_t count, void *out);




struct kui_loader_sd_stream {
    uint32_t start, span, budget, remaining, next_lba;
    
# 72 "src/loader/sd_reader.h" 3 4
   _Bool 
# 72 "src/loader/sd_reader.h"
        active;
};






enum kui_loader_sd_result kui_loader_sd_stream_start(
    struct kui_loader_sd *card, struct kui_loader_sd_stream *stream,
    uint32_t lba, uint32_t count);
enum kui_loader_sd_result kui_loader_sd_stream_next(
    struct kui_loader_sd *card, struct kui_loader_sd_stream *stream, void *out);
enum kui_loader_sd_result kui_loader_sd_stream_stop(
    struct kui_loader_sd *card, struct kui_loader_sd_stream *stream);






enum kui_loader_sd_result kui_loader_sd_read_multi(
    struct kui_loader_sd *card, uint32_t lba, uint32_t count, void *out);
void kui_loader_sd_shutdown(struct kui_loader_sd *card);
const char *kui_loader_sd_result_name(enum kui_loader_sd_result result);
# 6 "src/loader/sci_stream.h" 2
#define KUI_TOY_SUITE_WIDE_EDC (KUI_TOY_SUITE_MODE == 52)
#define KUI_TOY_SUITE_FRAME_TIMING (KUI_TOY_SUITE_MODE >= 60 && KUI_TOY_SUITE_MODE <= 66)
#define KUI_TOY_SUITE_DECODE_WINDOW (KUI_TOY_SUITE_MODE == 57 || KUI_TOY_SUITE_FRAME_TIMING)
#define KUI_TOY_SUITE_TABLE_CRC16 (KUI_TOY_SUITE_MODE == 58)
#define KUI_TOY_SUITE_FAST_COPY (KUI_TOY_SUITE_MODE == 59)
#define KUI_TOY_SUITE_MOVIE_TIMING (KUI_TOY_SUITE_MODE == 55 || KUI_TOY_SUITE_DECODE_WINDOW || KUI_TOY_SUITE_TABLE_CRC16 || KUI_TOY_SUITE_FAST_COPY)

#define KUI_TOY_SUITE_INTRO_PREFILL (KUI_TOY_SUITE_MODE == 56)
#define KUI_TOY_SUITE_FAST_CRC16 (KUI_TOY_SUITE_MODE == 53 || KUI_TOY_SUITE_MOVIE_TIMING || KUI_TOY_SUITE_INTRO_PREFILL)

#define KUI_TOY_SUITE_INTRO_BUFFER (KUI_TOY_SUITE_MODE == 54)
#define KUI_TOY_SUITE_RESUME_WAKE (KUI_TOY_SUITE_MODE == 51 || KUI_TOY_SUITE_WIDE_EDC || KUI_TOY_SUITE_FAST_CRC16 || KUI_TOY_SUITE_INTRO_BUFFER)

#define KUI_TOY_SUITE_FAST_EDC (KUI_TOY_SUITE_MODE == 50 || KUI_TOY_SUITE_RESUME_WAKE)
#define KUI_TOY_SUITE_RESUME_SLICE (KUI_TOY_SUITE_MODE == 49 || KUI_TOY_SUITE_FAST_EDC)
#define KUI_TOY_SUITE_VERIFIED_RESUME (KUI_TOY_SUITE_MODE == 48 || KUI_TOY_SUITE_RESUME_SLICE)
#define KUI_TOY_SUITE_RESUME_ACTIVE 8u
#define KUI_TOY_SUITE_RESUME_FOREGROUND 16u
#define KUI_TOY_SUITE_FIRST_CUT_PIO (KUI_TOY_SUITE_MODE == 46)
#define KUI_TOY_SUITE_FIRST_CUT_ACTIVE 4u
#define KUI_TOY_SUITE_DMA_ROUND_ROBIN (KUI_TOY_SUITE_MODE == 47)
#define KUI_TOY_SUITE_SEQUENTIAL_PIO (KUI_TOY_SUITE_MODE == 44 || KUI_TOY_SUITE_FIRST_CUT_PIO || KUI_TOY_SUITE_DMA_ROUND_ROBIN)
#define KUI_TOY_SUITE_BOUNDED_DMA (KUI_TOY_SUITE_MODE == 45)
#define KUI_TOY_SUITE_AFTER_START (KUI_TOY_SUITE_SEQUENTIAL_PIO || KUI_TOY_SUITE_BOUNDED_DMA || KUI_TOY_SUITE_VERIFIED_RESUME)
#define KUI_TOY_SUITE_MOVIE_CHUNK (KUI_TOY_SUITE_MODE == 42 || KUI_TOY_SUITE_AFTER_START)
#define KUI_TOY_SUITE_DIRECT_PIO (KUI_TOY_SUITE_MODE == 43)
#define KUI_TOY_SUITE_PIPELINED_PIO (KUI_TOY_SUITE_MODE == 41 || (KUI_TOY_SUITE_MOVIE_CHUNK && !KUI_TOY_SUITE_VERIFIED_RESUME) || KUI_TOY_SUITE_DIRECT_PIO)
#define KUI_TOY_SUITE_PIO_WINDOW (KUI_TOY_SUITE_MODE == 40 || KUI_TOY_SUITE_PIPELINED_PIO)

#define KUI_TOY_SCI_PIO_WINDOW_FIRST 253u

#define KUI_TOY_SUITE_MOVIE_EXIT (KUI_TOY_SUITE_MODE == 39 || KUI_TOY_SUITE_PIO_WINDOW || KUI_TOY_SUITE_VERIFIED_RESUME)
#define KUI_TOY_SUITE_REFILL_SLICE (KUI_TOY_SUITE_MODE == 38 || KUI_TOY_SUITE_MOVIE_EXIT)
#define KUI_TOY_SUITE_SLOW_RETRY (KUI_TOY_SUITE_MODE == 37 || (KUI_TOY_SUITE_REFILL_SLICE && !KUI_TOY_SUITE_VERIFIED_RESUME))
#define KUI_TOY_SUITE_MOVIE_POLL (KUI_TOY_SUITE_MODE == 33 || KUI_TOY_SUITE_MODE == 34 || KUI_TOY_SUITE_MODE == 35 || KUI_TOY_SUITE_MODE == 36 || KUI_TOY_SUITE_SLOW_RETRY || KUI_TOY_SUITE_VERIFIED_RESUME)


#define KUI_TOY_SUITE_SLOW_MOVIE 2u
#define KUI_TOY_SUITE_ASYNC_DEMAND (KUI_TOY_SUITE_MODE == 32 || KUI_TOY_SUITE_MOVIE_POLL)

#define KUI_SCI_STREAM_TOKEN_SLICED 1



#define KUI_TOY_SUITE_LOW_DEMAND (KUI_TOY_SUITE_MODE == 3 || KUI_TOY_SUITE_MODE == 4 || KUI_TOY_SUITE_MODE == 7)
# 73 "src/loader/sci_stream.h"
#define KUI_SCI_STREAM_AREA_BYTES 544u

#define KUI_SCI_STREAM_DMA_STATE 2u

enum kui_sci_stream_result {
    KUI_SCI_STREAM_OK, KUI_SCI_STREAM_PENDING,
    KUI_SCI_STREAM_BUSY,
    KUI_SCI_STREAM_COMMAND,
    KUI_SCI_STREAM_TOKEN,
    KUI_SCI_STREAM_CRC,
    KUI_SCI_STREAM_OVERRUN,
    KUI_SCI_STREAM_RESET
};
struct kui_sci_stream_stats {
# 97 "src/loader/sci_stream.h"
    uint32_t blocks, polled, starts, kept, overruns;
    uint32_t crc_errors, token_errors, foreign;
# 107 "src/loader/sci_stream.h"
    union {
        uint32_t repaired;
        uint32_t toy_resumed_blocks;
    };





    uint32_t ahead;
    uint32_t deferred;
# 139 "src/loader/sci_stream.h"
};

struct kui_sci_stream_state {
    const struct kui_loader_sd *card;
    uint8_t *area[2];


    uint32_t state, position, fill, ready_lba[2], kept_lba, saved[4], arrived;






    union { uint16_t lost[2]; uint32_t token_used; };
    uint8_t ready[2],wire[2],rdr[2];
    uint8_t token_bounded,token_polled,token_budget,stop_failed;
    uint8_t kept,sptr;

    uint8_t toy_suite_poll;



    uint8_t toy_suite_active,toy_suite_kick;
# 206 "src/loader/sci_stream.h"
    struct kui_sci_stream_stats stats;
};
# 218 "src/loader/sci_stream.h"
enum kui_sci_stream_result kui_sci_stream_open(const struct kui_loader_sd *card,
    uint8_t *area0, uint8_t *area1, 
# 219 "src/loader/sci_stream.h" 3 4
                                   _Bool 
# 219 "src/loader/sci_stream.h"
                                        unknown);







enum kui_sci_stream_result kui_sci_stream_fetch(uint32_t lba, uint32_t token_limit, 
# 227 "src/loader/sci_stream.h" 3 4
                                                                                   _Bool 
# 227 "src/loader/sci_stream.h"
                                                                                        polled);


# 229 "src/loader/sci_stream.h" 3 4
_Bool 
# 229 "src/loader/sci_stream.h"
    kui_sci_stream_busy(void);




# 233 "src/loader/sci_stream.h" 3 4
_Bool 
# 233 "src/loader/sci_stream.h"
    kui_sci_stream_ready(uint32_t lba);
# 242 "src/loader/sci_stream.h"
#define KUI_SCI_STREAM_TOKEN_SLICE 64u






void kui_sci_stream_token_budget(
# 249 "src/loader/sci_stream.h" 3 4
                                _Bool 
# 249 "src/loader/sci_stream.h"
                                     bounded);

# 250 "src/loader/sci_stream.h" 3 4
_Bool 
# 250 "src/loader/sci_stream.h"
    kui_sci_stream_token_pending(void);
# 296 "src/loader/sci_stream.h"
enum kui_sci_stream_result kui_sci_stream_poll(
# 296 "src/loader/sci_stream.h" 3 4
                                              _Bool 
# 296 "src/loader/sci_stream.h"
                                                   interrupt);

enum kui_sci_stream_result kui_sci_stream_wait(void);
# 311 "src/loader/sci_stream.h"
const uint8_t *kui_sci_stream_take(uint32_t lba, enum kui_sci_stream_result *result);

void kui_sci_stream_discard(void);

enum kui_sci_stream_result kui_sci_stream_stop(void);
const struct kui_sci_stream_stats *kui_sci_stream_stats(void);
# 12 "include/kui/native_readahead.h" 2
# 1 "src/loader/retail_async.h" 1


#define KUI_RETAIL_ASYNC_H 
# 1 "include/kui/retail_gd.h" 1


#define KUI_RETAIL_GD_H 



# 1 "include/kui/retail_native_drive.h" 1


#define KUI_RETAIL_NATIVE_DRIVE_H 





#define KUI_RETAIL_NATIVE_DRIVE_STATE 0
# 8 "include/kui/retail_gd.h" 2


#define KUI_NATIVE_GD_LEGACY_STREAM 0
# 29 "include/kui/retail_gd.h"
#define KUI_NATIVE_GD_MMU_BUFFERS 0
# 39 "include/kui/retail_gd.h"
#define KUI_NATIVE_GD_DMA_STREAM 0
# 49 "include/kui/retail_gd.h"
#define KUI_NATIVE_GD_PIO_STREAM 0
# 59 "include/kui/retail_gd.h"
#define KUI_NATIVE_GD_VRAM_DMA 0
# 73 "include/kui/retail_gd.h"
#define KUI_RETAIL_CE_VRAM_DMA 0
# 83 "include/kui/retail_gd.h"
#define KUI_NATIVE_SESSION_CONTROLS 0
# 100 "include/kui/retail_gd.h"
#define KUI_RETAIL_GD_STEP_SECTORS 2u
#define KUI_RETAIL_GD_STEP_MAX 8u
#define KUI_RETAIL_GD_CHECK_SECTORS 8u
enum kui_retail_map_access {


    KUI_RETAIL_MAP_VALIDATE = 2,


    KUI_RETAIL_MAP_DMA_VALIDATE = 3,
    KUI_RETAIL_MAP_DMA_WRITE = 4
};
enum kui_retail_gd_command {
    KUI_RETAIL_GD_GETTOC = 18, KUI_RETAIL_GD_PLAY = 20, KUI_RETAIL_GD_PLAY2 = 21,
    KUI_RETAIL_GD_PAUSE = 22, KUI_RETAIL_GD_RELEASE = 23, KUI_RETAIL_GD_SEEK = 27,
    KUI_RETAIL_GD_REQ_MODE = 30, KUI_RETAIL_GD_SET_MODE = 31,
    KUI_RETAIL_GD_GETSCD = 34,
    KUI_RETAIL_GD_REQ_STAT = 36, KUI_RETAIL_GD_GET_VERS = 40
};
# 155 "include/kui/retail_gd.h"
#define KUI_RETAIL_GD_REJECTION_DETAILS 0





enum kui_retail_gd_rejection {
    KUI_RETAIL_GD_REJECT_NONE,
    KUI_RETAIL_GD_REJECT_OWNED,
    KUI_RETAIL_GD_REJECT_UNSUPPORTED,
    KUI_RETAIL_GD_REJECT_PARAMETERS,
    KUI_RETAIL_GD_REJECT_READ_FAD,
    KUI_RETAIL_GD_REJECT_READ_COUNT,
    KUI_RETAIL_GD_REJECT_READ_FLAGS,
    KUI_RETAIL_GD_REJECT_DESTINATION,
    KUI_RETAIL_GD_REJECT_IMAGE_RANGE,
    KUI_RETAIL_GD_REJECT_COMMAND_PARAMETERS,
    KUI_RETAIL_GD_REJECT_FUNCTION_ARGUMENT
};



enum kui_retail_gd_transfer_rejection {
    KUI_RETAIL_GD_TRANSFER_NONE,
    KUI_RETAIL_GD_TRANSFER_OWNERSHIP,
    KUI_RETAIL_GD_TRANSFER_STATE,
    KUI_RETAIL_GD_TRANSFER_PACKET,
    KUI_RETAIL_GD_TRANSFER_EMPTY,
    KUI_RETAIL_GD_TRANSFER_CURSOR,
    KUI_RETAIL_GD_TRANSFER_REMAINING,
    KUI_RETAIL_GD_TRANSFER_BYTE_ALIGNMENT,
    KUI_RETAIL_GD_TRANSFER_SECTOR_ALIGNMENT,
    KUI_RETAIL_GD_TRANSFER_DESTINATION
};







struct kui_retail_gd_diagnostics {

    uint32_t calls, requests, exec_calls, read_steps, sectors_read, rejected;
    uint32_t last_function, last_command, last_lba, last_count, last_destination;

    uint32_t last_error;
    int32_t last_result;



};
struct kui_retail_gd {
    struct kui_gd_ops ops;
    const union kui_retail_slot *tracks;
    uint32_t track_count, guest_begin, guest_end;
    uint32_t sector_part, track_type, sector_bytes;
    uint32_t token, command, lba, count, destination, area, request_bytes;
    uint32_t completed_bytes, error, pending, executing, initialized;
    uint32_t position_lba, drive_status, mode[4], outputs[4];
    uint32_t disc_type;
    int32_t status;


    uint32_t step;
# 252 "include/kui/retail_gd.h"
    struct kui_retail_gd_diagnostics diag;
};
# 268 "include/kui/retail_gd.h"
int kui_retail_gd_init(struct kui_retail_gd *, const union kui_retail_slot *tracks,
    uint32_t count, const struct kui_gd_ops *, uint32_t guest_begin,
    uint32_t guest_end);





void kui_retail_gd_init_validated(struct kui_retail_gd *, const union kui_retail_slot *tracks,
    uint32_t count, const struct kui_gd_ops *, uint32_t guest_begin,
    uint32_t guest_end);




void kui_retail_gd_init_prepared(struct kui_retail_gd *, const struct kui_retail_manifest *,
    const struct kui_gd_ops *, uint32_t guest_begin, uint32_t guest_end);


void kui_retail_gd_set_disc_type(struct kui_retail_gd *, uint32_t disc_type,
    uint32_t session_lba);
# 324 "include/kui/retail_gd.h"
int32_t kui_retail_gd_dispatch(struct kui_retail_gd *, uint32_t r4,
    uint32_t r5, uint32_t r6, uint32_t r7);







void kui_retail_gd_progress(struct kui_retail_gd *, uint32_t sectors, uint32_t error);
# 5 "src/loader/retail_async.h" 2

# 1 "src/loader/retail_storage.h" 1


#define KUI_RETAIL_STORAGE_H 
# 1 "src/loader/retail_sd.h" 1


#define KUI_RETAIL_SD_H 
# 26 "src/loader/retail_sd.h"
enum kui_loader_sd_result kui_retail_sd_init(struct kui_loader_sd *card);




enum kui_loader_sd_result kui_retail_sd_adopt(struct kui_loader_sd *card,
    const struct kui_loader_sd *prepared);
# 41 "src/loader/retail_sd.h"
#define KUI_RETAIL_SD_STREAM_MAX 64u
enum kui_loader_sd_result kui_retail_sd_read_run(struct kui_loader_sd *card,
    struct kui_loader_sd_stream *stream, uint32_t lba, uint32_t available,
    uint8_t out[512]);
enum kui_loader_sd_result kui_retail_sd_acquire(void);
void kui_retail_sd_release(void);
# 5 "src/loader/retail_storage.h" 2

# 1 "include/kui/ata.h" 1


#define KUI_ATA_H 







enum kui_ata_reg {
    KUI_ATA_ALTSTATUS, KUI_ATA_STATUS, KUI_ATA_ERROR, KUI_ATA_COUNT,
    KUI_ATA_LBA0, KUI_ATA_LBA1, KUI_ATA_LBA2, KUI_ATA_DEVICE, KUI_ATA_COMMAND
};
struct kui_ata_bus {
    void *ctx;
    uint8_t (*read8)(void *, enum kui_ata_reg);
    void (*write8)(void *, enum kui_ata_reg, uint8_t);
    uint16_t (*read16)(void *);
    void (*write16)(void *, uint16_t);
    
# 21 "include/kui/ata.h" 3 4
   _Bool 
# 21 "include/kui/ata.h"
        (*dma_busy)(void *);

    void (*prepare)(void *);


    uint64_t (*now_us)(void *);
    void (*pause)(void *);


    
# 30 "include/kui/ata.h" 3 4
   _Bool 
# 30 "include/kui/ata.h"
        (*activate)(void *);


    void (*read_sector)(void *, void *);
    void (*write_sector)(void *, const void *);
};
enum kui_ata_error {
    KUI_ATA_OK, KUI_ATA_INVALID, KUI_ATA_BUSY, KUI_ATA_ABSENT,
    KUI_ATA_TIMEOUT, KUI_ATA_DEVICE_ERROR, KUI_ATA_UNSUPPORTED, KUI_ATA_RANGE,
    KUI_ATA_PROTECTION
};
struct kui_ata {
    const struct kui_ata_bus *bus;
    uint64_t sectors;
    
# 44 "include/kui/ata.h" 3 4
   _Bool 
# 44 "include/kui/ata.h"
        ready, lba48, write_cache, flush_supported;
    enum kui_ata_error error;
    uint64_t read_next_lba;
    uint8_t read_remaining, read_previous;
    
# 48 "include/kui/ata.h" 3 4
   _Bool 
# 48 "include/kui/ata.h"
        read_active;
};








# 57 "include/kui/ata.h" 3 4
_Bool 
# 57 "include/kui/ata.h"
    kui_ata_init(struct kui_ata *, const struct kui_ata_bus *);

# 58 "include/kui/ata.h" 3 4
_Bool 
# 58 "include/kui/ata.h"
    kui_ata_read(struct kui_ata *, uint64_t lba, uint32_t count, void *data);

# 59 "include/kui/ata.h" 3 4
_Bool 
# 59 "include/kui/ata.h"
    kui_ata_write(struct kui_ata *, uint64_t lba, uint32_t count, const void *data);

# 60 "include/kui/ata.h" 3 4
_Bool 
# 60 "include/kui/ata.h"
    kui_ata_sync(struct kui_ata *);







# 67 "include/kui/ata.h" 3 4
_Bool 
# 67 "include/kui/ata.h"
    kui_ata_read_run(struct kui_ata *, uint64_t lba, uint32_t available, void *data);

# 68 "include/kui/ata.h" 3 4
_Bool 
# 68 "include/kui/ata.h"
    kui_ata_read_stop(struct kui_ata *);

void kui_ata_shutdown(struct kui_ata *);
const struct kui_ata_bus *kui_ata_native_bus(void);
# 7 "src/loader/retail_storage.h" 2

struct kui_retail_storage {
    uint32_t transport;
    union { struct kui_loader_sd sd; struct kui_ata ata; } device;
    struct kui_loader_sd_stream stream;
};




#define KUI_RETAIL_STORAGE_API static inline __attribute__((always_inline))



static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_init(struct kui_retail_storage *, uint32_t transport);
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_adopt(struct kui_retail_storage *, const struct kui_retail_storage *);
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_acquire(struct kui_retail_storage *);
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_read_run(struct kui_retail_storage *, uint32_t lba, uint32_t available, uint8_t out[512]);
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_stop(struct kui_retail_storage *);
static inline __attribute__((always_inline)) void kui_retail_storage_release(struct kui_retail_storage *);
static inline __attribute__((always_inline)) uint64_t kui_retail_storage_blocks(const struct kui_retail_storage *);
static inline __attribute__((always_inline)) const char *kui_retail_storage_name(uint32_t transport);

# 1 "src/loader/retail_storage_impl.h" 1

# 1 "src/loader/sci_sd_bus.h" 1


#define KUI_SCI_SD_BUS_H 


#define KUI_NATIVE_VMU_SCI_RX_PACED 0
# 34 "src/loader/sci_sd_bus.h"
enum kui_loader_sd_result kui_sci_sd_acquire(void);
void kui_sci_sd_release(void);



struct kui_sci_sd_port {
    uint32_t work, mode;
    uint16_t data;
    uint8_t smr, brr, scr, ptr, standby;
    
# 43 "src/loader/sci_sd_bus.h" 3 4
   _Bool 
# 43 "src/loader/sci_sd_bus.h"
        acquired, fault, slow;
};
const struct kui_loader_sd_bus *kui_sci_sd_bus(void);

# 46 "src/loader/sci_sd_bus.h" 3 4
_Bool 
# 46 "src/loader/sci_sd_bus.h"
    kui_sci_sd_healthy(void);
# 63 "src/loader/sci_sd_bus.h"

# 63 "src/loader/sci_sd_bus.h" 3 4
_Bool 
# 63 "src/loader/sci_sd_bus.h"
    kui_sci_sd_faulted(void);
# 3 "src/loader/retail_storage_impl.h" 2






_Static_assert(1 >= KUI_STORAGE_SCIF &&
               1 <= KUI_STORAGE_IDE, "resident transport");

static inline uint32_t selected(const struct kui_retail_storage *s) {

    (void)s;
    return 1;



}
static inline 
# 20 "src/loader/retail_storage_impl.h" 3 4
             _Bool 
# 20 "src/loader/retail_storage_impl.h"
                  supported(uint32_t transport) {

    return transport == 1;



}

static inline __attribute__((always_inline)) const char *kui_retail_storage_name(uint32_t transport) {

    (void)transport;



    return "SCI MICROSD";
# 46 "src/loader/retail_storage_impl.h"
}
static inline __attribute__((always_inline)) uint64_t kui_retail_storage_blocks(const struct kui_retail_storage *s) {
    return selected(s) == KUI_STORAGE_IDE ? s->device.ata.sectors : s->device.sd.blocks;
}
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_init(struct kui_retail_storage *s, uint32_t transport) {
    if(!s || !supported(transport)) return KUI_LOADER_SD_ARGUMENT;
    memset(s, 0, sizeof(*s)); s->transport = transport;
    if(selected(s) == KUI_STORAGE_IDE)
        return kui_ata_init(&s->device.ata, kui_ata_native_bus()) ? KUI_LOADER_SD_OK : KUI_LOADER_SD_NOT_READY;
    if(selected(s) == KUI_STORAGE_SCIF) return kui_retail_sd_init(&s->device.sd);
    enum kui_loader_sd_result r = kui_sci_sd_acquire();
    if(r != KUI_LOADER_SD_OK) return r;
    r = kui_loader_sd_init_bus(&s->device.sd, kui_sci_sd_bus());
    if(r == KUI_LOADER_SD_OK && !kui_sci_sd_healthy()) {
        s->device.sd.ready = 
# 60 "src/loader/retail_storage_impl.h" 3 4
                            0
# 60 "src/loader/retail_storage_impl.h"
                                 ; r = KUI_LOADER_SD_TIMEOUT;
    }
    kui_sci_sd_release();
    return r;
}
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_adopt(struct kui_retail_storage *s,
    const struct kui_retail_storage *prepared) {
    if(!s || !prepared || s == prepared || !supported(prepared->transport))
        return KUI_LOADER_SD_ARGUMENT;
    if(prepared->stream.active ||
       (selected(prepared) == KUI_STORAGE_IDE && prepared->device.ata.read_active))
        return KUI_LOADER_SD_NOT_READY;
    memset(s, 0, sizeof(*s)); s->transport = prepared->transport;
    if(selected(s) == KUI_STORAGE_IDE) {
        if(!prepared->device.ata.ready || !prepared->device.ata.sectors)
            return KUI_LOADER_SD_NOT_READY;
        s->device.ata = prepared->device.ata;
        s->device.ata.bus = kui_ata_native_bus();
        return s->device.ata.bus ? KUI_LOADER_SD_OK : KUI_LOADER_SD_UNSUPPORTED;
    }
    if(selected(s) == KUI_STORAGE_SCIF)
        return kui_retail_sd_adopt(&s->device.sd, &prepared->device.sd);
    if(!prepared->device.sd.ready || prepared->device.sd.slow || !prepared->device.sd.blocks)
        return KUI_LOADER_SD_NOT_READY;
    const struct kui_loader_sd_bus *bus = kui_sci_sd_bus();
    if(!bus) return KUI_LOADER_SD_UNSUPPORTED;
    s->device.sd = prepared->device.sd;
    s->device.sd.bus = *bus;
    return KUI_LOADER_SD_OK;
}
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_acquire(struct kui_retail_storage *s) {
    if(!s || !supported(s->transport)) return KUI_LOADER_SD_ARGUMENT;
    switch(selected(s)) {
        case KUI_STORAGE_SCIF: return kui_retail_sd_acquire();
        case KUI_STORAGE_SCI: return kui_sci_sd_acquire();
        case KUI_STORAGE_IDE: return s->device.ata.ready ? KUI_LOADER_SD_OK : KUI_LOADER_SD_NOT_READY;
        default: return KUI_LOADER_SD_ARGUMENT;
    }
}
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_read_run(struct kui_retail_storage *s,
    uint32_t lba, uint32_t available, uint8_t out[512]) {
    if(!s || !out || !available || !supported(s->transport))
        return KUI_LOADER_SD_ARGUMENT;
    if(selected(s) == KUI_STORAGE_IDE)
        return kui_ata_read_run(&s->device.ata, lba, available, out) ? KUI_LOADER_SD_OK : KUI_LOADER_SD_COMMAND;
    return kui_retail_sd_read_run(&s->device.sd, &s->stream, lba, available, out);
}
static inline __attribute__((always_inline)) enum kui_loader_sd_result kui_retail_storage_stop(struct kui_retail_storage *s) {
    if(!s || !supported(s->transport)) return KUI_LOADER_SD_ARGUMENT;
    if(selected(s) == KUI_STORAGE_IDE)
        return kui_ata_read_stop(&s->device.ata) ? KUI_LOADER_SD_OK : KUI_LOADER_SD_COMMAND;
    enum kui_loader_sd_result r = kui_loader_sd_stream_stop(&s->device.sd, &s->stream);
    if(selected(s) == KUI_STORAGE_SCI && !kui_sci_sd_healthy()) {
        s->device.sd.ready = 
# 113 "src/loader/retail_storage_impl.h" 3 4
                            0
# 113 "src/loader/retail_storage_impl.h"
                                 ;
        return KUI_LOADER_SD_TIMEOUT;
    }
    return r;
}
static inline __attribute__((always_inline)) void kui_retail_storage_release(struct kui_retail_storage *s) {
    if(selected(s) == KUI_STORAGE_SCIF) kui_retail_sd_release();
    else if(selected(s) == KUI_STORAGE_SCI) kui_sci_sd_release();
}
# 31 "src/loader/retail_storage.h" 2

#undef KUI_RETAIL_STORAGE_API
# 7 "src/loader/retail_async.h" 2
# 1 "src/loader/retail_display.h" 1


#define KUI_RETAIL_DISPLAY_H 

struct retail_display_state { uint32_t regs[14]; };
void retail_display_capture(struct retail_display_state *);





void retail_display_restore(const struct retail_display_state *);



void retail_display_line(const char *);
void retail_display_hex(const char *, uint32_t);
void retail_display_values(const char *legend, const uint32_t *values, unsigned count);
void retail_display_progress(uint32_t, uint32_t);
# 31 "src/loader/retail_display.h"
void retail_display_pause(uint32_t frames);
# 8 "src/loader/retail_async.h" 2
# 1 "src/loader/sci_stream.h" 1
# 9 "src/loader/retail_async.h" 2
# 1 "include/kui/native_background_budget.h" 1


#define KUI_NATIVE_BACKGROUND_BUDGET_H 

#define KUI_RETAIL_NATIVE_IRQ_BATCH_LIMIT 8u
#define KUI_RETAIL_NATIVE_PUMP_BATCH_LIMIT 2u
#define KUI_RETAIL_NATIVE_PUMP_COOKIE UINT32_C(0x4b504d50)
# 10 "src/loader/retail_async.h" 2

# 1 "include/kui/armada_ce_vmu_sd_loan.h" 1


#define KUI_ARMADA_CE_VMU_SD_LOAN_H 




#define KUI_ARMADA_CE_VMU_WRITE_RUNTIME 0





enum kui_armada_ce_vmu_loan_result {
    KUI_ARMADA_CE_VMU_LOAN_OK,
    KUI_ARMADA_CE_VMU_LOAN_BUSY,
    KUI_ARMADA_CE_VMU_LOAN_FAULT,
    KUI_ARMADA_CE_VMU_LOAN_CONTEXT
};
enum kui_armada_ce_vmu_loan_state {
    KUI_ARMADA_CE_VMU_LOAN_IDLE,
    KUI_ARMADA_CE_VMU_LOAN_STOPPING,
    KUI_ARMADA_CE_VMU_LOAN_WRITER,
    KUI_ARMADA_CE_VMU_LOAN_QUARANTINED
};
#define KUI_ARMADA_CE_VMU_LOAN_DESCRIPTOR_MAGIC UINT32_C(0x564c4f31)
#define KUI_ARMADA_CE_VMU_LOAN_DESCRIPTOR_VERSION 1u
#define KUI_ARMADA_CE_VMU_LOAN_DESCRIPTOR_BYTES 20u
struct kui_loader_sd;
# 42 "include/kui/armada_ce_vmu_sd_loan.h"
enum kui_armada_ce_vmu_loan_result kui_retail_async_vmu_loan_begin(
    struct kui_loader_sd *copied_card);
enum kui_armada_ce_vmu_loan_result kui_retail_async_vmu_loan_end(
# 44 "include/kui/armada_ce_vmu_sd_loan.h" 3 4
                                                                _Bool 
# 44 "include/kui/armada_ce_vmu_sd_loan.h"
                                                                     healthy);
# 12 "src/loader/retail_async.h" 2
# 1 "include/kui/vmu_native_async_loan.h" 1


#define KUI_VMU_NATIVE_ASYNC_LOAN_H 
# 23 "include/kui/vmu_native_async_loan.h"
enum kui_vmu_native_async_loan_result {
    KUI_VMU_NATIVE_ASYNC_LOAN_OK,
    KUI_VMU_NATIVE_ASYNC_LOAN_BUSY,
    KUI_VMU_NATIVE_ASYNC_LOAN_FAULT,
    KUI_VMU_NATIVE_ASYNC_LOAN_CONTEXT
};
enum kui_vmu_native_async_loan_state {
    KUI_VMU_NATIVE_ASYNC_LOAN_IDLE,
    KUI_VMU_NATIVE_ASYNC_LOAN_STOPPING,
    KUI_VMU_NATIVE_ASYNC_LOAN_WRITER,
    KUI_VMU_NATIVE_ASYNC_LOAN_QUARANTINED
};
struct kui_loader_sd;
# 44 "include/kui/vmu_native_async_loan.h"
enum kui_vmu_native_async_loan_result kui_retail_native_async_loan_begin(
    struct kui_loader_sd *copied_card);
enum kui_vmu_native_async_loan_result kui_retail_native_async_loan_end(
# 46 "include/kui/vmu_native_async_loan.h" 3 4
                                                                      _Bool 
# 46 "include/kui/vmu_native_async_loan.h"
                                                                           healthy);
# 13 "src/loader/retail_async.h" 2
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 14 "src/loader/retail_async.h" 2
# 54 "src/loader/retail_async.h"
struct kui_retail_async_stats {
# 67 "src/loader/retail_async.h"
    uint32_t irq_blocks, call_blocks, waits, execs, exec_int;
    uint32_t hooks, releases;

};


#define KUI_RETAIL_ASYNC_RETURNS 3u

void kui_retail_async_trace(uint32_t exit,uint32_t function);



struct kui_retail_async_release {





    uint32_t vbr;
    uint32_t sci;
    uint32_t armed;
    uint32_t depth;


    uint32_t pending[3u][2];



    uint32_t rehooks, released[3], vbr_changes;

};
struct kui_retail_async {
    struct kui_retail_async_release release;
    const struct kui_retail_manifest *manifest;
    struct kui_retail_cursor cursor;


    uint32_t token, destination, since;



    uint32_t active, failed, opened, retries, in_irq, hooked, target;
    struct kui_retail_async_stats stats;


    uint32_t native_loan_state;




    uint32_t native_max_lba,native_max_count;
# 157 "src/loader/retail_async.h"
};


struct kui_retail_async_shared {
    struct kui_retail_gd service;
    struct kui_retail_storage card;
    struct retail_display_state display;
    struct kui_sci_stream_state stream;
    struct kui_sci_sd_port port;
};
# 215 "src/loader/retail_async.h"
struct kui_retail_async_region {
    uint32_t vector100[8];
    uint8_t area0[544u] __attribute__((aligned(32)));





    union { struct kui_retail_async engine; uint8_t gap_a[0x300u - 0x240u]; };
    uint32_t vector400[8];
    union { struct kui_retail_async_shared shared; uint8_t gap_b[0x500u - 0x320u]; };

    uint32_t vector600[16];
    uint8_t area1[544u] __attribute__((aligned(32)));
};

_Static_assert(
# 231 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 231 "src/loader/retail_async.h"
              struct kui_retail_async_region
# 231 "src/loader/retail_async.h" 3 4
              , 
# 231 "src/loader/retail_async.h"
              area0
# 231 "src/loader/retail_async.h" 3 4
              ) 
# 231 "src/loader/retail_async.h"
                                                              == 0x20u, "area0");
_Static_assert(
# 232 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 232 "src/loader/retail_async.h"
              struct kui_retail_async_region
# 232 "src/loader/retail_async.h" 3 4
              , 
# 232 "src/loader/retail_async.h"
              engine
# 232 "src/loader/retail_async.h" 3 4
              ) 
# 232 "src/loader/retail_async.h"
                                                               == 0x240u, "engine");
_Static_assert(
# 233 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 233 "src/loader/retail_async.h"
              struct kui_retail_async_region
# 233 "src/loader/retail_async.h" 3 4
              , 
# 233 "src/loader/retail_async.h"
              vector400
# 233 "src/loader/retail_async.h" 3 4
              ) 
# 233 "src/loader/retail_async.h"
                                                                  == 0x300u, "vector 0x400");
_Static_assert(
# 234 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 234 "src/loader/retail_async.h"
              struct kui_retail_async_region
# 234 "src/loader/retail_async.h" 3 4
              , 
# 234 "src/loader/retail_async.h"
              shared
# 234 "src/loader/retail_async.h" 3 4
              ) 
# 234 "src/loader/retail_async.h"
                                                               == 0x320u, "shared");
_Static_assert(
# 235 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 235 "src/loader/retail_async.h"
              struct kui_retail_async_region
# 235 "src/loader/retail_async.h" 3 4
              , 
# 235 "src/loader/retail_async.h"
              vector600
# 235 "src/loader/retail_async.h" 3 4
              ) 
# 235 "src/loader/retail_async.h"
                                                                  == 0x500u, "vector 0x600");
_Static_assert(
# 236 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 236 "src/loader/retail_async.h"
              struct kui_retail_async_region
# 236 "src/loader/retail_async.h" 3 4
              , 
# 236 "src/loader/retail_async.h"
              area1
# 236 "src/loader/retail_async.h" 3 4
              ) 
# 236 "src/loader/retail_async.h"
                                                              == 0x540u, "area1");
_Static_assert(sizeof(struct kui_retail_async) <= 0xc0u, "engine fits gap A");
_Static_assert(
# 238 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 238 "src/loader/retail_async.h"
              struct kui_retail_async
# 238 "src/loader/retail_async.h" 3 4
              , 
# 238 "src/loader/retail_async.h"
              release
# 238 "src/loader/retail_async.h" 3 4
              ) 
# 238 "src/loader/retail_async.h"
                                                         == 0 &&
               
# 239 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 239 "src/loader/retail_async.h"
              struct kui_retail_async_release
# 239 "src/loader/retail_async.h" 3 4
              , 
# 239 "src/loader/retail_async.h"
              armed
# 239 "src/loader/retail_async.h" 3 4
              ) 
# 239 "src/loader/retail_async.h"
                                                               == 8u &&
               
# 240 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 240 "src/loader/retail_async.h"
              struct kui_retail_async_release
# 240 "src/loader/retail_async.h" 3 4
              , 
# 240 "src/loader/retail_async.h"
              depth
# 240 "src/loader/retail_async.h" 3 4
              ) 
# 240 "src/loader/retail_async.h"
                                                               == 12u &&
               
# 241 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 241 "src/loader/retail_async.h"
              struct kui_retail_async_release
# 241 "src/loader/retail_async.h" 3 4
              , 
# 241 "src/loader/retail_async.h"
              pending
# 241 "src/loader/retail_async.h" 3 4
              ) 
# 241 "src/loader/retail_async.h"
                                                                 == 16u &&
               
# 242 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 242 "src/loader/retail_async.h"
              struct kui_retail_async_release
# 242 "src/loader/retail_async.h" 3 4
              , 
# 242 "src/loader/retail_async.h"
              rehooks
# 242 "src/loader/retail_async.h" 3 4
              ) 
# 242 "src/loader/retail_async.h"
                                                                 == 40u &&
               
# 243 "src/loader/retail_async.h" 3 4
              __builtin_offsetof (
# 243 "src/loader/retail_async.h"
              struct kui_retail_async_release
# 243 "src/loader/retail_async.h" 3 4
              , 
# 243 "src/loader/retail_async.h"
              released
# 243 "src/loader/retail_async.h" 3 4
              ) 
# 243 "src/loader/retail_async.h"
                                                                  == 44u,
               "release frame offsets used by retail_resident.S");
_Static_assert(sizeof(struct kui_retail_async_shared) <= 0x1e0u, "shared fits gap B");


typedef struct kui_retail_async_region kui_retail_async_region_type;
# 258 "src/loader/retail_async.h"
extern kui_retail_async_region_type *kui_retail_async_region_storage;
#define kui_retail_async_region (*kui_retail_async_region_storage)






void kui_retail_async_init(const struct kui_retail_manifest *);
# 296 "src/loader/retail_async.h"
void kui_retail_async_call(uint32_t function);



# 299 "src/loader/retail_async.h" 3 4
_Bool 
# 299 "src/loader/retail_async.h"
    kui_retail_native_demand_wake(void);


void kui_retail_async_after(uint32_t function, int32_t result);







uint32_t kui_retail_async_irq(void);
# 322 "src/loader/retail_async.h"
void kui_retail_release_100(void);
void kui_retail_release_400(void);
void kui_retail_release_600(void);
void kui_retail_rehook(void);
# 13 "include/kui/native_readahead.h" 2
# 1 "include/kui/native_readahead_layout.h" 1


#define KUI_NATIVE_READAHEAD_LAYOUT_H 
# 84 "include/kui/native_readahead_layout.h"
#define KUI_TOY_CART_LEASE 0
# 107 "include/kui/native_readahead_layout.h"
#define KUI_NATIVE_RA_LEASE_BYTES UINT32_C(0x47000)

#define KUI_NATIVE_RA_AUX_OFFSET UINT32_C(0x13000)




#define KUI_NATIVE_RA_STACK_OFFSET UINT32_C(0x19900)



#define KUI_NATIVE_RA_STACK_END UINT32_C(0x1a000)
#define KUI_NATIVE_RA_DATA_OFFSET UINT32_C(0x1a000)
#define KUI_NATIVE_RA_AUX_SPAN UINT32_C(0x7000)

#define KUI_NATIVE_RA_AUX_IMAGE_BYTES UINT32_C(0x6900)







#define KUI_NATIVE_RA_DATA_BYTES UINT32_C(0x2d000)
#define KUI_NATIVE_RA_BLOCKS 360u
# 204 "include/kui/native_readahead_layout.h"
#define KUI_NATIVE_RA_AUX_FRONT_BYTES UINT32_C(0x1000)
_Static_assert(0x13000UL==0x13000UL &&
    0x47000UL==(0?0x37000UL:0x47000UL),
    "Test 103's front page lies in front of the header at 0x13000 of the 0x47000 lease (CART: 0x37000)");

#define KUI_NATIVE_RA_LOW_ENTRY_OFFSET 40u
#define KUI_NATIVE_RA_ENTRY_INDEX 0u
#define KUI_NATIVE_RA_CONTEXT_INDEX 1u
#define KUI_NATIVE_RA_OPS_MAGIC UINT32_C(0x4b52414f)
#define KUI_NATIVE_RA_AUX_MAGIC UINT32_C(0x4b524131)
#define KUI_NATIVE_RA_VERSION 1u

_Static_assert(0x13000UL +0x6900UL==0x19900UL,
    "Auxiliary initialized bytes stop before its private stack");
_Static_assert(0x13000UL +0x7000UL==0x1a000UL &&
    0x1a000UL==0x1a000UL,
    "Auxiliary stack and cache are adjacent disjoint spans");
_Static_assert(0x1a000UL +0x2d000UL==0x47000UL,
    "The complete cache ends at the exact compact lease boundary");
# 14 "include/kui/native_readahead.h" 2

# 1 "include/kui/toy_movie_trace.h" 1


#define KUI_TOY_MOVIE_TRACE_H 




struct kui_toy_movie_range { uint32_t lba, count; };

struct kui_toy_suite_seed { uint32_t base[2], count[2]; };

struct kui_toy_movie_stats {
    union {
        struct { uint32_t completed, sectors, failed, bad_clock; };
        uint32_t totals[4];
    };
    union {
        struct { uint32_t longest, longest_lba, longest_count, gap, gap_lba; };
        uint32_t timing[5];
    };
    union {
        struct { uint32_t first_error, first_error_lba, first_error_count, first_error_bytes; };
        uint32_t error[4];
    };
};

struct kui_toy_playback_stats {
    union {
        struct { uint32_t sectors, span, end_lba, failed, bad_clock; };
        uint32_t progress[5];
    };
    union {
        struct { uint32_t foreground, foreground_wait, sci_irq, foreground_max, sci_irq_max; };
        uint32_t costs[5];
    };
    union {



        struct { uint32_t gap, gap_lba, foreground_blocks, sci_irq_blocks, longest; };

        uint32_t reads[5];
    };
};
# 16 "include/kui/native_readahead.h" 2


# 1 "include/kui/toy_movie_exit.h" 1


#define KUI_TOY_MOVIE_EXIT_H 

#define KUI_TOY_MOVIE_EXIT_OFFSET 656
#define KUI_TOY_MOVIE_EXIT_BYTES 36
#define KUI_TOY_MOVIE_EXIT_STARTED 1
#define KUI_TOY_MOVIE_EXIT_TERMINAL 2
#define KUI_TOY_MOVIE_EXIT_INPUT_STOP 4
#define KUI_TOY_MOVIE_EXIT_FOLLOWUP_STOP 8
#define KUI_TOY_MOVIE_EXIT_LARGER_BUFFER 16
#define KUI_TOY_MOVIE_EXIT_MORE_PREFILL 32




struct kui_toy_movie_exit_witness {
    uint32_t flags, start_status;

    uint32_t output_frames, skipped_frames;



    uint32_t status, frame, samples, lag, limit;
};

_Static_assert(sizeof(struct kui_toy_movie_exit_witness)==36,
    "Toy movie exit witness assembly stride");
# 19 "include/kui/native_readahead.h" 2





# 1 "include/kui/toy_demand_trace.h" 1


#define KUI_TOY_DEMAND_TRACE_H 


struct kui_toy_demand_timing {
    uint32_t count,ticks,max;
};

struct kui_toy_demand_movie_trace {
    struct kui_toy_demand_timing exec,check,no_arm;
    uint32_t wakes,wake_arms;

    uint32_t polls[4];
# 30 "include/kui/toy_demand_trace.h"
    uint32_t slice_visits, slice_blocks;

    uint32_t wake_resumes;


};
# 46 "include/kui/toy_demand_trace.h"
struct kui_toy_demand_trace {
    struct kui_toy_demand_movie_trace movie[2];

    uint32_t owner_verified;




    uint32_t gd_variant,gd_function,gd_tick;
    uint32_t idle_variant,idle_token,idle_tick;
};
# 25 "include/kui/native_readahead.h" 2

enum kui_native_ra_event {
    KUI_NATIVE_RA_DELIVER=1u,
    KUI_NATIVE_RA_TICK=2u,
    KUI_NATIVE_RA_QUIESCE=3u,
    KUI_NATIVE_RA_RESUME=4u,
    KUI_NATIVE_RA_RESET=5u,

    KUI_NATIVE_RA_CAPTURE_START=6u,




    KUI_NATIVE_RA_MOVIE_COMPLETE=7u,
# 48 "include/kui/native_readahead.h"
    KUI_NATIVE_RA_DEMAND_GD_ENTER=11u,
    KUI_NATIVE_RA_DEMAND_GD_LEAVE=12u,


    KUI_NATIVE_RA_MOVIE_AHEAD=13u,




    KUI_NATIVE_RA_WIRE_TIMER=14u,

};




#define KUI_NATIVE_RA_TICK_DEFAULT 0u
#define KUI_NATIVE_RA_TICK_ONE_BLOCK 1u
struct kui_retail_cursor;


struct kui_native_ra_low_ops {
    uint32_t magic,version,bytes;
    kui_retail_async_region_type **region_storage;
    void (*deliver)(uint32_t wait);
    void (*hook)(void);
    void (*unhook)(void);
    enum kui_sci_stream_result (*fetch)(uint32_t lba,uint32_t token_limit,
# 75 "include/kui/native_readahead.h" 3 4
                                                                         _Bool 
# 75 "include/kui/native_readahead.h"
                                                                              polled);



    enum kui_sci_stream_result (*poll)(
# 79 "include/kui/native_readahead.h" 3 4
                                      _Bool 
# 79 "include/kui/native_readahead.h"
                                           interrupt);

    const uint8_t *(*take)(uint32_t lba,enum kui_sci_stream_result *result);
    enum kui_sci_stream_result (*stop)(void);
    
# 83 "include/kui/native_readahead.h" 3 4
   _Bool 
# 83 "include/kui/native_readahead.h"
        (*busy)(void);
    enum kui_game_result (*feed)(struct kui_retail_cursor *,const uint8_t block[512]);
};
typedef uint32_t (*kui_native_ra_visit)(uint32_t event,uint32_t arg,
    kui_retail_async_region_type *region,uint32_t reserved);






#define KUI_TOY_CDDA_VISIT_END UINT32_C(0x101)
typedef uint32_t (*kui_toy_cdda_player)(uint32_t event,uint32_t arg,
    kui_retail_async_region_type *region,const struct kui_native_ra_low_ops *ops);
uint32_t kui_toy_cdda_player_visit(uint32_t event,uint32_t arg,
    kui_retail_async_region_type *region,const struct kui_native_ra_low_ops *ops);


struct kui_toy_cdda_mail;

struct kui_native_ra_config {
    uint32_t version,bytes;
    kui_retail_async_region_type *region;
    const struct kui_native_ra_low_ops *ops;
    uint8_t *data;
    uint32_t data_bytes,lease,lease_bytes;

    struct kui_toy_movie_range movie_ranges[4];


    struct kui_toy_suite_seed suite_seed;
    uint32_t suite_source;


    uint32_t toy_poll_owner;



    kui_toy_cdda_player cdda_player;





    struct kui_toy_cdda_mail *cdda_mail;

};


struct kui_native_ra_exports {
    uint32_t magic,version,bytes;
    kui_native_ra_visit visit;
    int (*init)(const struct kui_native_ra_config *);
    void *context;
    uint32_t image_end,stack_bottom,stack_top,memory_end;
    uint32_t reserved[6];
};
struct kui_native_ra_stats {
    uint32_t hits,misses,hit_requests,producer_blocks,producer_visits;
    uint32_t crc_errors,token_errors,abandoned,seeks,quiesces,resumes;
    uint32_t full,extent_ends,heartbeat_visits,irq_visits,guard_faults;
    uint32_t max_visit_ticks,clock_bad;
};


enum kui_native_ra_failure_stage {
    KUI_NATIVE_RA_STAGE_NONE=0u,KUI_NATIVE_RA_STAGE_POLL,
    KUI_NATIVE_RA_STAGE_TAKE,KUI_NATIVE_RA_STAGE_APPEND,
    KUI_NATIVE_RA_STAGE_FETCH,KUI_NATIVE_RA_STAGE_RESUME,
    KUI_NATIVE_RA_STAGE_QUIESCE,KUI_NATIVE_RA_STAGE_COUNT
};
#define KUI_NATIVE_RA_RESULT_COUNT 8u





enum kui_native_ra_pio_metric {
    KUI_NATIVE_RA_PIO_ATTEMPTS=0u,KUI_NATIVE_RA_PIO_MAX_TICKS,
    KUI_NATIVE_RA_PIO_CLOCK_BAD,KUI_NATIVE_RA_PIO_SECOND_ATTEMPTS,
    KUI_NATIVE_RA_PIO_SECOND_TIME_SKIPS,KUI_NATIVE_RA_PIO_MAX_SINGLE_TICKS,
    KUI_NATIVE_RA_PIO_WINDOW_OVERRUNS,





    KUI_NATIVE_RA_AUX_MAX_CONTEXT
};
#define KUI_NATIVE_RA_PIO_BLOCK_LIMIT 2u
#define KUI_NATIVE_RA_PIO_WINDOW_TICKS 2344u
#define KUI_NATIVE_RA_PIO_RESERVE_TICKS 1200u
#define KUI_NATIVE_RA_PIO_SECOND_LIMIT_TICKS (KUI_NATIVE_RA_PIO_WINDOW_TICKS-KUI_NATIVE_RA_PIO_RESERVE_TICKS)

enum kui_native_ra_skip {
    KUI_NATIVE_RA_SKIP_QUIESCED=0u,KUI_NATIVE_RA_SKIP_ABANDONED,
    KUI_NATIVE_RA_SKIP_NO_SEED,KUI_NATIVE_RA_SKIP_LOAN,
    KUI_NATIVE_RA_SKIP_ACTIVE,KUI_NATIVE_RA_SKIP_PENDING,
    KUI_NATIVE_RA_SKIP_FAILED,KUI_NATIVE_RA_SKIP_NOT_OPENED,
    KUI_NATIVE_RA_SKIP_PORT_FAULT,KUI_NATIVE_RA_SKIP_BUSY,
    KUI_NATIVE_RA_SKIP_GUEST_DMA,KUI_NATIVE_RA_SKIP_STREAM_POSITION,
    KUI_NATIVE_RA_SKIP_DEFERRED,KUI_NATIVE_RA_SKIP_SPEC_OWNED,
    KUI_NATIVE_RA_SKIP_COUNT
};
enum kui_native_ra_snapshot_flag {
    KUI_NATIVE_RA_SNAP_ACTIVE=1u,KUI_NATIVE_RA_SNAP_PENDING=2u,
    KUI_NATIVE_RA_SNAP_EXECUTING=4u,KUI_NATIVE_RA_SNAP_FAILED=8u,
    KUI_NATIVE_RA_SNAP_SPEC_OWNED=16u,KUI_NATIVE_RA_SNAP_DEFERRED=32u,
    KUI_NATIVE_RA_SNAP_QUIESCED=64u,KUI_NATIVE_RA_SNAP_ABANDONED=128u,
    KUI_NATIVE_RA_SNAP_HAVE_SEED=256u,KUI_NATIVE_RA_SNAP_ACQUIRED=512u,
    KUI_NATIVE_RA_SNAP_PORT_FAULT=1024u,KUI_NATIVE_RA_SNAP_OPENED=2048u,
    KUI_NATIVE_RA_SNAP_IRQ=4096u
};
struct kui_native_ra_hw_snapshot {
    uint32_t sar,dar,tcr,chcr,dmaor;

    uint32_t sci;

    uint32_t pins,tmu;
};
struct kui_native_ra_failure_snapshot {
    uint32_t stage,result,event,flags,token,cursor_block;
    uint32_t stream_state,stream_position,cache_base,cache_count,cache_end;


    uint32_t operation_lba;



    uint32_t loan_state;

    uint32_t rx_flags,ready_lba[2],kept_lba,arrived;

    uint32_t lost;
    struct kui_native_ra_hw_snapshot pre,post;
    uint32_t post_stream_state,post_stream_position;
};
struct kui_native_ra_diagnostics {
    uint32_t failures;
    uint32_t stage_result[KUI_NATIVE_RA_STAGE_COUNT][8u];
    uint32_t skipped[KUI_NATIVE_RA_SKIP_COUNT];
    struct kui_native_ra_failure_snapshot first,last;
};
# 245 "include/kui/native_readahead.h"
struct kui_toy_movie_chunk_trace {
    uint32_t ready, wait_gd, wait_no_gd, other;
};


struct kui_toy_movie_onset_trace {

    uint32_t wait_frame, wait_used, wait_missing, skip_frame, last_out_frame;
    uint32_t skip_used, skip_missing, last_out_count;

    uint32_t quiet_ctx, quiet_tick, quiet_defers, quiet_reason, quiet_end_frame;



};
_Static_assert(sizeof(struct kui_toy_movie_onset_trace)==sizeof(struct kui_toy_movie_stats),
    "Onset trace reuses the unused suite movie-statistics slot");


struct kui_toy_movie_present_trace {
    uint32_t submitted, on_time, first_gap, max_gap, max_gap_frame;
    uint32_t tail_gap, last_frame, last_tick, clock_lost;

    uint32_t render_entries, scene_hits;

};
struct kui_toy_movie_wait_trace {
    uint32_t lba, sectors, verified, elapsed;

    uint32_t age, to_complete;

};

struct kui_native_ra_public {
    uint32_t busy;
    struct kui_native_ra_stats stats;
    struct kui_native_ra_diagnostics diagnostics;

    struct kui_toy_movie_exit_witness movie_exit[2];


    struct kui_toy_movie_chunk_trace movie_chunk[2];



    struct kui_toy_movie_onset_trace onset[2];



    uint32_t movie_mask;


    struct kui_toy_playback_stats playback[2];


    uint32_t suite[5], suite_source;


    struct kui_toy_demand_trace demand;


    struct kui_toy_movie_present_trace present[2];
    struct kui_toy_movie_wait_trace wait[2];
# 320 "include/kui/native_readahead.h"
};
_Static_assert(sizeof(struct kui_native_ra_hw_snapshot)==32u,"read-ahead hardware snapshot ABI");
_Static_assert(sizeof(struct kui_native_ra_failure_snapshot)==148u,"read-ahead failure snapshot ABI");

_Static_assert(
# 324 "include/kui/native_readahead.h" 3 4
              __builtin_offsetof (
# 324 "include/kui/native_readahead.h"
              struct kui_native_ra_public
# 324 "include/kui/native_readahead.h" 3 4
              , 
# 324 "include/kui/native_readahead.h"
              diagnostics
# 324 "include/kui/native_readahead.h" 3 4
              )
# 324 "include/kui/native_readahead.h"
                                                               ==76u,"read-ahead diagnostic prefix ABI");

_Static_assert(
# 326 "include/kui/native_readahead.h" 3 4
              __builtin_offsetof (
# 326 "include/kui/native_readahead.h"
              struct kui_native_ra_public
# 326 "include/kui/native_readahead.h" 3 4
              , 
# 326 "include/kui/native_readahead.h"
              movie_exit
# 326 "include/kui/native_readahead.h" 3 4
              )
# 326 "include/kui/native_readahead.h"
                                                              ==656,
    "Toy movie exit witness assembly offset");





_Static_assert(sizeof(struct kui_native_ra_low_ops)==52u,"read-ahead low operations ABI");
_Static_assert(sizeof(struct kui_native_ra_exports)==64u,"read-ahead auxiliary exports ABI");

_Static_assert(sizeof(struct kui_native_ra_config)==96u,"Test 85 audio configuration ABI");
# 5 "src/loader/native_readahead_aux_internal.h" 2
# 1 "include/kui/native_readahead_cache.h" 1


#define KUI_NATIVE_READAHEAD_CACHE_H 


# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 7 "include/kui/native_readahead_cache.h" 2



#define KUI_NATIVE_RA_CACHE_BLOCKS 360u







#define KUI_NATIVE_RA_CACHE_BLOCK_BYTES 512u
#define KUI_NATIVE_RA_CACHE_BYTES (KUI_NATIVE_RA_CACHE_BLOCKS * KUI_NATIVE_RA_CACHE_BLOCK_BYTES)





struct kui_native_ra_cache {
    uint8_t *data;
    uint32_t base,head,count,end;
};




# 32 "include/kui/native_readahead_cache.h" 3 4
_Bool 
# 32 "include/kui/native_readahead_cache.h"
    kui_native_ra_cache_init(struct kui_native_ra_cache *,void *data,size_t bytes);



# 35 "include/kui/native_readahead_cache.h" 3 4
_Bool 
# 35 "include/kui/native_readahead_cache.h"
    kui_native_ra_cache_rebase(struct kui_native_ra_cache *,uint32_t base,uint32_t end);




const uint8_t *kui_native_ra_cache_lookup(struct kui_native_ra_cache *,uint32_t lba);



# 43 "include/kui/native_readahead_cache.h" 3 4
_Bool 
# 43 "include/kui/native_readahead_cache.h"
    kui_native_ra_cache_append(struct kui_native_ra_cache *,uint32_t lba,const uint8_t checked[512]);

# 44 "include/kui/native_readahead_cache.h" 3 4
_Bool 
# 44 "include/kui/native_readahead_cache.h"
    kui_native_ra_cache_next(const struct kui_native_ra_cache *,uint32_t *lba);





uint32_t kui_native_ra_extent_end(const struct kui_retail_manifest *,uint32_t lba);
# 6 "src/loader/native_readahead_aux_internal.h" 2
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 7 "src/loader/native_readahead_aux_internal.h" 2


# 1 "include/kui/toy_wire_report.h" 1


#define KUI_TOY_WIRE_REPORT_H 






#define KUI_TOY_WIRE_REPORT_MAGIC UINT32_C(0x4b573638)
# 19 "include/kui/toy_wire_report.h"
#define KUI_TOY_WIRE_REPORT_OFFSET UINT32_C(150528)




#define KUI_TOY_WIRE_TICK 0







#define KUI_TOY_WIRE_MEASURE (KUI_TOY_WIRE_TICK || KUI_TOY_WIRE_CACHED)
# 83 "include/kui/toy_wire_report.h"
#define KUI_TOY_WIRE_OPEN KUI_TOY_WIRE_LEAN


#define KUI_TOY_WIRE_CLEAN KUI_TOY_WIRE_LEAN


#define KUI_TOY_WIRE_MSB KUI_TOY_WIRE_LEAN


#define KUI_TOY_WIRE_QUICK KUI_TOY_WIRE_LEAN


#define KUI_TOY_WIRE_SWIFT KUI_TOY_WIRE_LEAN
# 124 "include/kui/toy_wire_report.h"
#define KUI_TOY_WIRE_STAY KUI_TOY_WIRE_STEADY
# 149 "include/kui/toy_wire_report.h"
#define KUI_TOY_WIRE_RING KUI_TOY_WIRE_STEADY
# 344 "include/kui/toy_wire_report.h"
enum { KUI_TOY_WIRE_SHUT_AFTER = 3 };




#define KUI_TOY_WIRE_SHUT_CONTROL 0




_Static_assert(KUI_TOY_WIRE_SHUT_AFTER >= 1 && KUI_TOY_WIRE_SHUT_AFTER <= 15,
    "the row has four bits of the report's word, and lies below every sector address");
# 381 "include/kui/toy_wire_report.h"
enum {
    KUI_WIRE_ROUTE_BASE = 1,
    KUI_WIRE_ROUTE_OTHER = 2,
    KUI_WIRE_ROUTE_HALF = 3,
    KUI_WIRE_ROUTE_RESIDENT = 4,
    KUI_WIRE_ROUTE_WORDS = 5,
    KUI_WIRE_ROUTE_VERIFY = 6,
    KUI_WIRE_ROUTE_FULL = 7
};
#define KUI_WIRE_ROUTE_CAUSE_SHIFT 18u
#define KUI_WIRE_ROUTE_COUNT_SHIFT 21u
#define KUI_WIRE_ROUTE_MOST 2047u
#define KUI_WIRE_ROUTE_LOW UINT32_C(0x3ffff)
# 447 "include/kui/toy_wire_report.h"
#define KUI_TOY_WIRE_QUIT KUI_TOY_WIRE_FLUID


#define KUI_TOY_WIRE_HOT KUI_TOY_WIRE_FLUID


#define KUI_TOY_WIRE_COPY KUI_TOY_WIRE_FLUID
# 462 "include/kui/toy_wire_report.h"
#define KUI_TOY_WIRE_APART KUI_TOY_WIRE_FLUID
# 472 "include/kui/toy_wire_report.h"
#define KUI_TOY_WIRE_PARTS (KUI_TOY_WIRE_STAY | KUI_TOY_WIRE_LATER << 1 | KUI_TOY_WIRE_RING << 2 | KUI_TOY_WIRE_QUIT << 3 | KUI_TOY_WIRE_HOT << 4 | KUI_TOY_WIRE_COPY << 5 | KUI_TOY_WIRE_GAP << 6 | KUI_TOY_WIRE_APART << 7 | KUI_TOY_WIRE_SEQ << 8 | KUI_TOY_WIRE_ANY << 9 | KUI_TOY_WIRE_TITLES << 10 | KUI_TOY_WIRE_QUERY << 11 | KUI_TOY_WIRE_TIMER << 12 | KUI_TOY_WIRE_STAND << 13)




#define KUI_TOY_WIRE_BUCKETS 12u
#define KUI_TOY_WIRE_BUCKET_SHIFT 22u
enum {
    KUI_TOY_WIRE_STOP_CLOSE,
    KUI_TOY_WIRE_STOP_JUMP,
    KUI_TOY_WIRE_STOP_SECTOR,
    KUI_TOY_WIRE_STOP_FRAME,
    KUI_TOY_WIRE_STOP_FAULT,
    KUI_TOY_WIRE_STOPS
};
enum {
    KUI_TOY_WIRE_DROP_ERROR,
    KUI_TOY_WIRE_DROP_ENDED,
    KUI_TOY_WIRE_DROP_IDLE,
    KUI_TOY_WIRE_DROP_COMMAND,
    KUI_TOY_WIRE_DROP_WAITING,
    KUI_TOY_WIRE_DROP_OTHER,
    KUI_TOY_WIRE_DROPS
};

enum {
    KUI_TOY_WIRE_VISIT_SCI,
    KUI_TOY_WIRE_VISIT_TIMER,
    KUI_TOY_WIRE_VISIT_GAME,
    KUI_TOY_WIRE_VISITS
};



struct kui_wire_frame_note {
    uint32_t before;
    uint32_t after;




    uint32_t gap;
    uint32_t since_lost;


    uint32_t blocks;
};

struct kui_wire_counters {
    uint32_t starts;
    uint32_t segments;
    uint32_t cuts;
    uint32_t waits;
    uint32_t fulls;
    uint32_t bytes;
    uint32_t wait_ticks;
    uint32_t blocks;
    uint32_t rebuilt;
    uint32_t unsolved;
    uint32_t holed;
    uint32_t unchecked;
    uint32_t gap_idle;
    uint32_t gap_token;
    uint32_t bad_crc, lost_frame, ambiguous;

    uint32_t ticks;


    uint32_t frame_bit[2];
    uint32_t frame_kind;
    struct kui_wire_frame_note frame_note[2];






    uint32_t frame_end, frame_held, frame_twice;





    uint32_t again[2][3];


    uint32_t order, undecided;

};

enum kui_wire_order {
    KUI_WIRE_ORDER_TRY,
    KUI_WIRE_ORDER_LSB,
    KUI_WIRE_ORDER_SEEN,
    KUI_WIRE_ORDER_MSB,
    KUI_WIRE_ORDER_BACK
};




enum {
    KUI_WIRE_LOST_HANDLER = 1,
    KUI_WIRE_LOST_RUNNING = 2,
    KUI_WIRE_LOST_CHANGED = 3,
    KUI_WIRE_LOST_CONTROL = 4,
    KUI_WIRE_LOST_PARTLY = 5,
    KUI_WIRE_LOST_BASE = 6,
    KUI_WIRE_LOST_TABLE = 7
};
#define KUI_WIRE_TIMERS_FIRST UINT32_C(0x80000000)
#define KUI_WIRE_TIMERS_PICTURE UINT32_C(0x40000000)
#define KUI_WIRE_TIMERS_ARMED UINT32_C(0x20000000)
struct kui_wire_timers {


    uint32_t begun;






    uint32_t state;





    uint32_t lost[3];






    uint32_t first[2];
};

struct kui_toy_wire_report {
    uint32_t magic;
    struct kui_wire_counters n;
    uint32_t seek_blocks;
    uint32_t stops[KUI_TOY_WIRE_STOPS];
    uint32_t drops[KUI_TOY_WIRE_DROPS];
    uint32_t filled, filled_bytes;
    uint32_t most_lost;
    uint32_t refused;
    uint32_t check_bad;
    union {
        uint32_t parity;





        uint32_t shut;
    };
    uint32_t first_error, first_detail, timer_mode;
    uint32_t declined;


    uint32_t visit_calls[KUI_TOY_WIRE_VISITS], visit_ticks[KUI_TOY_WIRE_VISITS];




    uint32_t budget_ends;
# 657 "include/kui/toy_wire_report.h"
    uint16_t course_frames[12u], course_sectors[12u];



    uint32_t course_wait[12u], course_interrupt[12u];
    uint32_t course_game[12u];





    uint32_t updates, update_work, update_due;




    uint32_t idles, idle_work, idle_due;


    uint32_t deliver_calls, deliver_ticks;





    struct kui_toy_wire_player {
        uint32_t out, out_ticks, out_cycle, out_interrupt, skip, skip_ticks;
    } player[2];






    uint32_t buffer_capacity;
    uint32_t course_free[12u], course_pause[12u];
# 705 "include/kui/toy_wire_report.h"
    uint32_t light, edc, mends, mend_bad, light_bad;
# 719 "include/kui/toy_wire_report.h"
    uint32_t parse_ticks, feed_ticks, seek_ticks, publish_ticks;



    uint32_t service_ticks, check_ticks;


    uint32_t later;

    uint32_t skip_first;


    uint32_t stays;




    uint32_t halt_ticks;




    uint32_t other_windows, other_sectors;





    uint32_t large_requests, large_sectors, large_returned;





    uint32_t command_seen[2], queries;




    uint32_t visit_longest[KUI_TOY_WIRE_VISITS], deliver_longest;




    uint32_t stands;







    struct kui_wire_timers timers;

};
# 10 "src/loader/native_readahead_aux_internal.h" 2




struct kui_native_readahead_aux_context {
    uint32_t busy;
    struct kui_native_ra_stats stats;
    struct kui_native_ra_diagnostics diagnostics;

    struct kui_toy_movie_exit_witness movie_exit[2];


    struct kui_toy_movie_chunk_trace movie_chunk[2];



    struct kui_toy_movie_onset_trace onset[2];



    uint32_t movie_mask;


    struct kui_toy_playback_stats playback[2];


    uint32_t suite[5], suite_source;


    struct kui_toy_demand_trace demand;


    struct kui_toy_movie_present_trace present[2];
    struct kui_toy_movie_wait_trace wait[2];
# 56 "src/loader/native_readahead_aux_internal.h"
    struct kui_native_ra_config config;
    struct kui_native_ra_cache cache;
    uint32_t initialized,quiesced,abandoned,have_seed;
    uint32_t completed_token,have_completed,hit_token,have_hit;
    uint32_t spec_owned,spec_lba,deferred;


    struct kui_native_ra_failure_snapshot observation;
    uint32_t current_event;

    struct {
        struct kui_retail_cursor cursor;
        uint32_t token,written,checked,resumed_start;
        uint8_t state,variant;
    } resume;
# 91 "src/loader/native_readahead_aux_internal.h"
    uint32_t playback_started[2], playback_valid;
    uint32_t playback_token, playback_variant;



    uint32_t last_play_variant, last_play_tick;
# 114 "src/loader/native_readahead_aux_internal.h"
    uint32_t wait_token[2];
# 134 "src/loader/native_readahead_aux_internal.h"
#define KUI_TOY_AHEAD_HOT 1
    _Alignas(32)



    struct {
        struct kui_retail_cursor cursor;
        uint32_t first, head, verified, failed_token, receive_token;
        uint8_t variant;
        
# 143 "src/loader/native_readahead_aux_internal.h" 3 4
       _Bool 
# 143 "src/loader/native_readahead_aux_internal.h"
            error, receiving;

        uint8_t retry;

    }

    movie_ahead_uncached;
#define KUI_TOY_AHEAD (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-UINT32_C(0x20000000)))






};




_Static_assert(
# 162 "src/loader/native_readahead_aux_internal.h" 3 4
              __builtin_offsetof (
# 162 "src/loader/native_readahead_aux_internal.h"
              struct kui_native_readahead_aux_context
# 162 "src/loader/native_readahead_aux_internal.h" 3 4
              , 
# 162 "src/loader/native_readahead_aux_internal.h"
              movie_ahead_uncached
# 162 "src/loader/native_readahead_aux_internal.h" 3 4
              )
# 162 "src/loader/native_readahead_aux_internal.h"
                                                                                    %32u==0u &&

    sizeof(struct kui_native_readahead_aux_context)%32u==0u,
    "The window's state owns whole cache lines, to the context's end");


_Static_assert(sizeof(struct kui_native_readahead_aux_context)-
    
# 169 "src/loader/native_readahead_aux_internal.h" 3 4
   __builtin_offsetof (
# 169 "src/loader/native_readahead_aux_internal.h"
   struct kui_native_readahead_aux_context
# 169 "src/loader/native_readahead_aux_internal.h" 3 4
   , 
# 169 "src/loader/native_readahead_aux_internal.h"
   movie_ahead_uncached
# 169 "src/loader/native_readahead_aux_internal.h" 3 4
   )
# 169 "src/loader/native_readahead_aux_internal.h"
                                                                         ==96u,
    "The window's state is the context's last three cache lines");


_Static_assert(
# 173 "src/loader/native_readahead_aux_internal.h" 3 4
              __builtin_offsetof (
# 173 "src/loader/native_readahead_aux_internal.h"
              struct kui_native_readahead_aux_context
# 173 "src/loader/native_readahead_aux_internal.h" 3 4
              , 
# 173 "src/loader/native_readahead_aux_internal.h"
              busy
# 173 "src/loader/native_readahead_aux_internal.h" 3 4
              )
# 173 "src/loader/native_readahead_aux_internal.h"
                                                                    ==0u,
    "auxiliary assembly busy word");
_Static_assert(
# 175 "src/loader/native_readahead_aux_internal.h" 3 4
              __builtin_offsetof (
# 175 "src/loader/native_readahead_aux_internal.h"
              struct kui_native_readahead_aux_context
# 175 "src/loader/native_readahead_aux_internal.h" 3 4
              , 
# 175 "src/loader/native_readahead_aux_internal.h"
              stats
# 175 "src/loader/native_readahead_aux_internal.h" 3 4
              )
# 175 "src/loader/native_readahead_aux_internal.h"
                                                                     ==4u,
    "auxiliary public statistics prefix");
_Static_assert(
# 177 "src/loader/native_readahead_aux_internal.h" 3 4
              __builtin_offsetof (
# 177 "src/loader/native_readahead_aux_internal.h"
              struct kui_native_readahead_aux_context
# 177 "src/loader/native_readahead_aux_internal.h" 3 4
              , 
# 177 "src/loader/native_readahead_aux_internal.h"
              diagnostics
# 177 "src/loader/native_readahead_aux_internal.h" 3 4
              )
# 177 "src/loader/native_readahead_aux_internal.h"
                                                                           ==76u,
    "auxiliary appended diagnostic prefix");

_Static_assert(
# 180 "src/loader/native_readahead_aux_internal.h" 3 4
              __builtin_offsetof (
# 180 "src/loader/native_readahead_aux_internal.h"
              struct kui_native_readahead_aux_context
# 180 "src/loader/native_readahead_aux_internal.h" 3 4
              , 
# 180 "src/loader/native_readahead_aux_internal.h"
              movie_exit
# 180 "src/loader/native_readahead_aux_internal.h" 3 4
              )
# 180 "src/loader/native_readahead_aux_internal.h"
                                                                          ==656,
    "Toy movie exit witness assembly offset");


_Static_assert(
# 184 "src/loader/native_readahead_aux_internal.h" 3 4
              __builtin_offsetof (
# 184 "src/loader/native_readahead_aux_internal.h"
              struct kui_native_readahead_aux_context
# 184 "src/loader/native_readahead_aux_internal.h" 3 4
              , 
# 184 "src/loader/native_readahead_aux_internal.h"
              movie_chunk
# 184 "src/loader/native_readahead_aux_internal.h" 3 4
              )
# 184 "src/loader/native_readahead_aux_internal.h"
                                                                           ==
    
# 185 "src/loader/native_readahead_aux_internal.h" 3 4
   __builtin_offsetof (
# 185 "src/loader/native_readahead_aux_internal.h"
   struct kui_native_ra_public
# 185 "src/loader/native_readahead_aux_internal.h" 3 4
   , 
# 185 "src/loader/native_readahead_aux_internal.h"
   movie_chunk
# 185 "src/loader/native_readahead_aux_internal.h" 3 4
   )
# 185 "src/loader/native_readahead_aux_internal.h"
                                                    ,"Toy movie chunk report prefix");
void kui_toy_movie_chunk_observe(uint32_t ctx,int32_t result);


_Static_assert(
# 189 "src/loader/native_readahead_aux_internal.h" 3 4
              __builtin_offsetof (
# 189 "src/loader/native_readahead_aux_internal.h"
              struct kui_native_readahead_aux_context
# 189 "src/loader/native_readahead_aux_internal.h" 3 4
              , 
# 189 "src/loader/native_readahead_aux_internal.h"
              playback
# 189 "src/loader/native_readahead_aux_internal.h" 3 4
              )
# 189 "src/loader/native_readahead_aux_internal.h"
                                                                        ==
    
# 190 "src/loader/native_readahead_aux_internal.h" 3 4
   __builtin_offsetof (
# 190 "src/loader/native_readahead_aux_internal.h"
   struct kui_native_ra_public
# 190 "src/loader/native_readahead_aux_internal.h" 3 4
   , 
# 190 "src/loader/native_readahead_aux_internal.h"
   playback
# 190 "src/loader/native_readahead_aux_internal.h" 3 4
   )
# 190 "src/loader/native_readahead_aux_internal.h"
                                                 ,"playback report prefix");


_Static_assert(
# 193 "src/loader/native_readahead_aux_internal.h" 3 4
              __builtin_offsetof (
# 193 "src/loader/native_readahead_aux_internal.h"
              struct kui_native_readahead_aux_context
# 193 "src/loader/native_readahead_aux_internal.h" 3 4
              , 
# 193 "src/loader/native_readahead_aux_internal.h"
              suite
# 193 "src/loader/native_readahead_aux_internal.h" 3 4
              )
# 193 "src/loader/native_readahead_aux_internal.h"
                                                                     ==
    
# 194 "src/loader/native_readahead_aux_internal.h" 3 4
   __builtin_offsetof (
# 194 "src/loader/native_readahead_aux_internal.h"
   struct kui_native_ra_public
# 194 "src/loader/native_readahead_aux_internal.h" 3 4
   , 
# 194 "src/loader/native_readahead_aux_internal.h"
   suite
# 194 "src/loader/native_readahead_aux_internal.h" 3 4
   )
# 194 "src/loader/native_readahead_aux_internal.h"
                                              ,"Toy suite report prefix");
# 209 "src/loader/native_readahead_aux_internal.h"
_Static_assert(
# 209 "src/loader/native_readahead_aux_internal.h" 3 4
              __builtin_offsetof (
# 209 "src/loader/native_readahead_aux_internal.h"
              struct kui_native_readahead_aux_context
# 209 "src/loader/native_readahead_aux_internal.h" 3 4
              , 
# 209 "src/loader/native_readahead_aux_internal.h"
              demand
# 209 "src/loader/native_readahead_aux_internal.h" 3 4
              )
# 209 "src/loader/native_readahead_aux_internal.h"
                                                                      ==
    
# 210 "src/loader/native_readahead_aux_internal.h" 3 4
   __builtin_offsetof (
# 210 "src/loader/native_readahead_aux_internal.h"
   struct kui_native_ra_public
# 210 "src/loader/native_readahead_aux_internal.h" 3 4
   , 
# 210 "src/loader/native_readahead_aux_internal.h"
   demand
# 210 "src/loader/native_readahead_aux_internal.h" 3 4
   )
# 210 "src/loader/native_readahead_aux_internal.h"
                                               ,"Toy demand report prefix");


_Static_assert(
# 213 "src/loader/native_readahead_aux_internal.h" 3 4
              __builtin_offsetof (
# 213 "src/loader/native_readahead_aux_internal.h"
              struct kui_native_readahead_aux_context
# 213 "src/loader/native_readahead_aux_internal.h" 3 4
              , 
# 213 "src/loader/native_readahead_aux_internal.h"
              present
# 213 "src/loader/native_readahead_aux_internal.h" 3 4
              )
# 213 "src/loader/native_readahead_aux_internal.h"
                                                                       ==
    
# 214 "src/loader/native_readahead_aux_internal.h" 3 4
   __builtin_offsetof (
# 214 "src/loader/native_readahead_aux_internal.h"
   struct kui_native_ra_public
# 214 "src/loader/native_readahead_aux_internal.h" 3 4
   , 
# 214 "src/loader/native_readahead_aux_internal.h"
   present
# 214 "src/loader/native_readahead_aux_internal.h" 3 4
   )
# 214 "src/loader/native_readahead_aux_internal.h"
                                                ,"Toy frame timing report prefix");
_Static_assert(
# 215 "src/loader/native_readahead_aux_internal.h" 3 4
              __builtin_offsetof (
# 215 "src/loader/native_readahead_aux_internal.h"
              struct kui_native_readahead_aux_context
# 215 "src/loader/native_readahead_aux_internal.h" 3 4
              , 
# 215 "src/loader/native_readahead_aux_internal.h"
              wait
# 215 "src/loader/native_readahead_aux_internal.h" 3 4
              )
# 215 "src/loader/native_readahead_aux_internal.h"
                                                                    ==
    
# 216 "src/loader/native_readahead_aux_internal.h" 3 4
   __builtin_offsetof (
# 216 "src/loader/native_readahead_aux_internal.h"
   struct kui_native_ra_public
# 216 "src/loader/native_readahead_aux_internal.h" 3 4
   , 
# 216 "src/loader/native_readahead_aux_internal.h"
   wait
# 216 "src/loader/native_readahead_aux_internal.h" 3 4
   )
# 216 "src/loader/native_readahead_aux_internal.h"
                                             ,"Toy movie wait report prefix");

_Static_assert(
# 218 "src/loader/native_readahead_aux_internal.h" 3 4
              __builtin_offsetof (
# 218 "src/loader/native_readahead_aux_internal.h"
              struct kui_native_readahead_aux_context
# 218 "src/loader/native_readahead_aux_internal.h" 3 4
              , 
# 218 "src/loader/native_readahead_aux_internal.h"
              stats
# 218 "src/loader/native_readahead_aux_internal.h" 3 4
              )
# 218 "src/loader/native_readahead_aux_internal.h"
                                                                     +
    
# 219 "src/loader/native_readahead_aux_internal.h" 3 4
   __builtin_offsetof (
# 219 "src/loader/native_readahead_aux_internal.h"
   struct kui_native_ra_stats
# 219 "src/loader/native_readahead_aux_internal.h" 3 4
   , 
# 219 "src/loader/native_readahead_aux_internal.h"
   guard_faults
# 219 "src/loader/native_readahead_aux_internal.h" 3 4
   )
# 219 "src/loader/native_readahead_aux_internal.h"
                                                    ==64u,
    "auxiliary assembly guard fault counter");
_Static_assert(sizeof(struct kui_native_readahead_aux_context)<=4096u-64u,
    "auxiliary context fits its owned first page with export/guard margin");
extern struct kui_native_readahead_aux_context kui_native_readahead_aux_context;
int kui_native_readahead_aux_init(const struct kui_native_ra_config *);
uint32_t kui_native_readahead_aux_dispatch(uint32_t,uint32_t,
    kui_retail_async_region_type *,uint32_t);
# 7 "src/loader/native_readahead_aux.c" 2
# 1 "include/kui/vmu_native_background.h" 1


#define KUI_VMU_NATIVE_BACKGROUND_H 



# 1 "include/kui/native_dual_reader.h" 1


#define KUI_NATIVE_DUAL_READERS_H 



# 1 "include/kui/native_isolation.h" 1


#define KUI_NATIVE_ISOLATION_H 




#define KUI_NATIVE_READER_ONLY_ISOLATION 0


#define KUI_NATIVE_STANDARD_VMU_ISOLATION 0


#define KUI_NATIVE_RA_TICK_OFF_ISOLATION 0


#define KUI_NATIVE_E1_WAIT_CAPTURE 0


#define KUI_NATIVE_MAPLE_BYPASS_ISOLATION 0


#define KUI_NATIVE_MAPLE_DELAY_ISOLATION 0


#define KUI_NATIVE_MAPLE_DELAY_COMPLETE_ONLY_ISOLATION 0


#define KUI_NATIVE_MAPLE_DELAY_SUBMIT_ONLY_ISOLATION 0


#define KUI_NATIVE_MAPLE_DELAY_POST_START_ISOLATION 0


#define KUI_NATIVE_METADATA_CACHE_ISOLATION 0
# 48 "include/kui/native_isolation.h"
#define KUI_NATIVE_VMU_ONLY 0




#define KUI_NATIVE_VMU_ONLY_FULL_SUBMIT 0
# 76 "include/kui/native_isolation.h"
#define KUI_NATIVE_VMU_LITE 0
# 118 "include/kui/native_isolation.h"
#define KUI_NATIVE_VMU_SCI_RX_POLICY_TEXT "0"
# 238 "include/kui/native_isolation.h"
#define KUI_NATIVE_CURRENT_BOTTOM_HEAP (KUI_NATIVE_DUAL_READERS || KUI_NATIVE_STANDARD_VMU_ISOLATION || KUI_NATIVE_VMU_ONLY)
# 8 "include/kui/native_dual_reader.h" 2
# 18 "include/kui/native_dual_reader.h"
# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 19 "include/kui/native_dual_reader.h" 2
#define KUI_NATIVE_DUAL_MAGIC0 UINT32_C(0x3152444b)
#define KUI_NATIVE_DUAL_MAGIC1 UINT32_C(0x4c415544)
#define KUI_NATIVE_DUAL_CAPABILITY_BYTES 32u
#define KUI_NATIVE_DUAL_GENERAL_LEASE_BYTES UINT32_C(0x51000)
#define KUI_NATIVE_DUAL_DIAGNOSTIC_LEASE_BYTES UINT32_C(0x55000)
#define KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES UINT32_C(0x47000)





#define KUI_NATIVE_DUAL_FLAG_CART_LEASE UINT32_C(1)
#define KUI_NATIVE_DUAL_CART_LEASE_BYTES UINT32_C(0x37000)

#define KUI_NATIVE_DUAL_LEASE_BYTES KUI_NATIVE_RA_LEASE_BYTES





#define KUI_NATIVE_DUAL_FLAGS 0u




struct kui_native_dual_capability {
    uint32_t magic0,magic1,version,bytes,new_reader,legacy_reader,lease_bytes,flags;
};
_Static_assert(sizeof(struct kui_native_dual_capability)==32u,
    "Dual reader capability wire ABI");
static inline uint32_t kui_native_dual_u32(const volatile uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
static inline 
# 52 "include/kui/native_dual_reader.h" 3 4
             _Bool 
# 52 "include/kui/native_dual_reader.h"
                  kui_native_dual_descriptor_valid(const volatile void *data,size_t bytes) {
    const volatile uint8_t *p=data;
    return p && bytes>=32u &&
        kui_native_dual_u32(p)==0x3152444bUL &&
        kui_native_dual_u32(p+4u)==0x4c415544UL &&
        kui_native_dual_u32(p+8u)==1u &&
        kui_native_dual_u32(p+12u)==32u &&
        kui_native_dual_u32(p+16u)==KUI_RETAIL_READER_ASYNC &&
        kui_native_dual_u32(p+20u)==KUI_RETAIL_READER_ASYNC_EAGER &&

        kui_native_dual_u32(p+24u)==0x47000UL &&
# 71 "include/kui/native_dual_reader.h"
        kui_native_dual_u32(p+28u)==0u;



}


static inline int kui_native_dual_descriptor_find(const void *data,size_t bytes,size_t *offset) {
    const volatile uint8_t *p=data;size_t found=0u;
# 79 "include/kui/native_dual_reader.h" 3 4
                                                  _Bool 
# 79 "include/kui/native_dual_reader.h"
                                                       have=
# 79 "include/kui/native_dual_reader.h" 3 4
                                                            0
# 79 "include/kui/native_dual_reader.h"
                                                                 ;
    if(!p || bytes<8u)return 0;
    for(size_t i=0u;i<=bytes-8u;i++) {
        if(kui_native_dual_u32(p+i)!=0x3152444bUL ||
           kui_native_dual_u32(p+i+4u)!=0x4c415544UL)continue;
        if(!kui_native_dual_descriptor_valid(p+i,bytes-i))continue;
        if(have)return -1;
        have=
# 86 "include/kui/native_dual_reader.h" 3 4
            1
# 86 "include/kui/native_dual_reader.h"
                ;found=i;
    }
    if(have && offset)*offset=found;
    return have?1:0;
}
# 124 "include/kui/native_dual_reader.h"
static inline 
# 124 "include/kui/native_dual_reader.h" 3 4
             _Bool 
# 124 "include/kui/native_dual_reader.h"
                  kui_native_reader_uses_sdk(uint32_t reader) {
    return reader==KUI_RETAIL_READER_ASYNC;
}
static inline 
# 127 "include/kui/native_dual_reader.h" 3 4
             _Bool 
# 127 "include/kui/native_dual_reader.h"
                  kui_native_dual_reader_valid(uint32_t reader,uint32_t transport) {
    return transport==KUI_STORAGE_SCI &&
        (kui_native_reader_uses_sdk(reader) || reader==KUI_RETAIL_READER_ASYNC_EAGER);
}
# 8 "include/kui/vmu_native_background.h" 2
# 34 "include/kui/vmu_native_background.h"
#define KUI_VMU_NATIVE_BACKGROUND_WORKER_BYTES UINT32_C(0x11000)

#define KUI_VMU_NATIVE_BACKGROUND_REGION_OFFSET UINT32_C(0x11880)
# 46 "include/kui/vmu_native_background.h"
#define KUI_VMU_NATIVE_LITE_CHAIN_BYTES UINT32_C(0x1000)
# 60 "include/kui/vmu_native_background.h"
#define KUI_VMU_NATIVE_BACKGROUND_LEASE_BYTES KUI_NATIVE_RA_LEASE_BYTES






#define KUI_VMU_NATIVE_BACKGROUND_MAP_BYTES UINT32_C(2172)



#define KUI_VMU_NATIVE_BACKGROUND_REGION_BYTES UINT32_C(0x760)






_Static_assert((0x11880UL & 31u) == 0 &&
    0x11880UL ==
        (0x11000UL + 2172UL + 31u) / 32u * 32u &&
    0x11880UL + 0x760UL + 32u ==
        0x13000UL - 0x1000UL,
    "The enlarged map is followed by the cache-line aligned reader region and one spare line before the auxiliary's front page");
# 108 "include/kui/vmu_native_background.h"
_Static_assert(0x11000UL==0x11000UL &&
    0x47000UL==(0?0x37000UL:0x47000UL),
    "Test 103's compact Background keeps a 68 KiB worker inside its complete 284 KiB lease (CART: 220 KiB)");






_Static_assert((0x1a000UL - 0x11000UL) % 16384UL == 4096UL &&
    0x11880UL + 0x760UL <=
        0x11000UL + 4096UL,
    "Test 103's map and shared state lie on the cache lines its spec worked out");
# 129 "include/kui/vmu_native_background.h"
_Static_assert(0x47000UL==0x47000UL,
    "Both dual low engines own the advertised complete lease");


_Static_assert(0x11000UL +2172UL<=
    0x11880UL,"Background map excludes its vector region");
_Static_assert(0x11880UL +0x760UL<=
    0x47000UL,"Background state fits the existing allocation tail");


_Static_assert(0x11880UL +0x760UL<=
    0x13000UL,"Read-ahead auxiliary excludes the retained reader region");


_Static_assert(0x13000UL +0x7000UL==0x1a000UL &&
    0x19900UL +0x700UL==0x1a000UL,
    "Read-ahead auxiliary owns its complete private stack");





_Static_assert(0x1a000UL<=0x1a000UL &&
    0x1a000UL +0x2d000UL==0x47000UL &&
    0x2d000UL==360u*512u,
    "Read-ahead data arena is disjoint and ends at the selected lease boundary");





static inline 
# 160 "include/kui/vmu_native_background.h" 3 4
             _Bool 
# 160 "include/kui/vmu_native_background.h"
                  kui_vmu_native_background_stage_map_address(uint32_t address) {
    return !(address&3u) && address>=0x8ce00000UL &&
        address<=0x8cfe0000UL -2172UL;
}
static inline 
# 164 "include/kui/vmu_native_background.h" 3 4
             _Bool 
# 164 "include/kui/vmu_native_background.h"
                  kui_vmu_native_background_stage_region_address(uint32_t address) {
    return !(address&31u) && address>=0x8ce00000UL &&
        address<=0x8cfe0000UL -0x760UL;
}




static inline 
# 172 "include/kui/vmu_native_background.h" 3 4
             _Bool 
# 172 "include/kui/vmu_native_background.h"
                  kui_vmu_native_background_map_address(uint32_t lease,uint32_t address) {
    uint32_t area=lease&0xe0000000UL,physical=lease&0x1fffffffUL;
    return (area==0u || area==0x80000000UL || area==0xa0000000UL) &&
        !(lease&31u) && physical>=0x0c010020UL &&
        physical<=0x0d000000UL -0x47000UL &&
        address==(physical|0x80000000UL)+0x11000UL;
}
static inline 
# 179 "include/kui/vmu_native_background.h" 3 4
             _Bool 
# 179 "include/kui/vmu_native_background.h"
                  kui_vmu_native_background_region_address(uint32_t lease,uint32_t address) {
    return kui_vmu_native_background_map_address(lease,
        address-(0x11880UL -0x11000UL));
}

struct kui_retail_manifest;



int kui_vmu_native_background_manifest_bind(const struct kui_retail_manifest *temporary,
                                          const struct kui_retail_manifest *owned);
# 8 "src/loader/native_readahead_aux.c" 2
# 1 "include/kui/toy_pilot_clock.h" 1


#define KUI_TOY_PILOT_CLOCK_H 




static inline 
# 8 "include/kui/toy_pilot_clock.h" 3 4
             _Bool 
# 8 "include/kui/toy_pilot_clock.h"
                  kui_toy_pilot_clock_profile(uint32_t frqcr, uint32_t tcor,
    uint32_t tcr, uint32_t tstr) {
    return (((frqcr & 0x0fffu) ^ 0x0e0au) | ~tcor |
        ((tcr & 0x0027u) ^ 0x0002u) | ((tstr & 1u) ^ 1u)) == 0u;
}
# 9 "src/loader/native_readahead_aux.c" 2

# 1 "include/kui/toy_cdda_mail.h" 1


#define KUI_TOY_CDDA_MAIL_H 
# 23 "include/kui/toy_cdda_mail.h"
#define KUI_TOY_CDDA_MAIL_MAGIC UINT32_C(0x4b43444d)

#define KUI_TOY_CDDA_SINK_BYTES 1024u

enum kui_toy_cdda_why {
    KUI_TOY_CDDA_WHY_NONE = 0u,
    KUI_TOY_CDDA_WHY_TRACK = 1u,
    KUI_TOY_CDDA_WHY_KIND = 2u,
    KUI_TOY_CDDA_WHY_UNMAPPED = 3u,
    KUI_TOY_CDDA_WHY_PIECES = 4u,
    KUI_TOY_CDDA_WHY_RANGE = 5u,
    KUI_TOY_CDDA_WHY_BEGIN = 6u,
    KUI_TOY_CDDA_WHY_FEED = 7u,
    KUI_TOY_CDDA_WHY_CARD = 8u
};

struct kui_toy_cdda_mail {
    uint32_t magic;





    uint32_t want_generation, want_track, want_lba, want_end;
    uint8_t want_blocks, seek_ok, yield_ok, reserved;





    uint32_t have_generation, card, why;
    uint32_t sink_offset, sink_bytes;
# 76 "include/kui/toy_cdda_mail.h"
    uint32_t blocks, rebuilt, rereads, seek_blocks, seek_waits, yields, declined;
    uint32_t data_halts, other_halts, external_halts, refused, seek_ticks;
    uint32_t first_error, first_detail;




    uint32_t visits, visit_ticks, heartbeats, longest, round_longest;

    struct kui_wire_counters wire;
    uint8_t sink[1024u];
};

_Static_assert(sizeof(struct kui_toy_cdda_mail) == 1312u && sizeof(struct kui_toy_cdda_mail) % 32u == 0u,
    "The shared block is whole cache lines, and the stage, the worker and the auxiliary agree on it");





static inline 
# 96 "include/kui/toy_cdda_mail.h" 3 4
             _Bool 
# 96 "include/kui/toy_cdda_mail.h"
                  kui_toy_cdda_mail_address(uint32_t address, uint32_t begin, uint32_t end) {
    return !(address & 31u) && address >= begin && address <= end &&
        end - address >= (uint32_t)sizeof(struct kui_toy_cdda_mail);
}


extern struct kui_toy_cdda_mail kui_toy_cdda_mail;
# 11 "src/loader/native_readahead_aux.c" 2
# 19 "src/loader/native_readahead_aux.c"
# 1 "include/kui/retail_loader_layout.h" 1


#define KUI_RETAIL_LOADER_LAYOUT_H 







#define KUI_RETAIL_PACKAGE_MAGIC "KUIRBT01"
#define KUI_RETAIL_PACKAGE_VERSION 1
#define KUI_RETAIL_HEADER_OFFSET 0x100
#define KUI_RETAIL_HEADER_BYTES 64
#define KUI_RETAIL_MAP_OFFSET 0x1000
#define KUI_RETAIL_MAP_BYTES 0x1000
#define KUI_RETAIL_STAGE_BLOB_OFFSET 0x2000
#define KUI_RETAIL_STAGE_ADDRESS 0x8ce00000



#define KUI_RETAIL_CE_PACKAGE_MAGIC "KUIRCE01"
#define KUI_RETAIL_CE_STAGE_ADDRESS 0x8ce10000
#define KUI_RETAIL_STAGE_MAX_BYTES 0x100000
#define KUI_RETAIL_STAGE_MEMORY_END 0x8cfe0000
#define KUI_RETAIL_STAGE_STACK 0x8cff0000
#define KUI_RETAIL_IP_ADDRESS 0x8c008000
#define KUI_RETAIL_IP_BYTES 0x8000
#define KUI_RETAIL_BOOT2_ADDRESS 0x8c00e000
#define KUI_RETAIL_BOOT_VBR 0x8c00f400
#define KUI_RETAIL_EXEC_ADDRESS 0x8c010000


#define KUI_RETAIL_EXEC_MAX_BYTES 0xc00000
#define KUI_RETAIL_TRAMPOLINE_BYTES 128






#define KUI_RETAIL_LOW_RESIDENT 0







#define KUI_RETAIL_LOW_RESIDENT_ADDRESS 0x8c004000
#define KUI_RETAIL_LOW_STANDARD_LIMIT 0x8c007800



#define KUI_RETAIL_LOW_ASYNC_LIMIT 0x8c007e80
#define KUI_RETAIL_LOW_HOOK_STACK 0x8c007fe0
# 104 "include/kui/retail_loader_layout.h"
#define KUI_RETAIL_LEGACY_RESIDENT_ADDRESS 0x8c008300
#define KUI_RETAIL_LEGACY_STANDARD_LIMIT 0x8c00bb00
#define KUI_RETAIL_LEGACY_ASYNC_LIMIT 0x8c00bea0
#define KUI_RETAIL_LEGACY_HOOK_STACK 0x8c00c000
#define KUI_RETAIL_RESIDENT_ADDRESS 0x8c008300



#define KUI_RETAIL_STANDARD_LIMIT 0x8c00bb00




#define KUI_RETAIL_ASYNC_LIMIT 0x8c00bea0




#define KUI_RETAIL_CE_LIMIT 0x8c00c800
#define KUI_RETAIL_CE_HOOK_STACK 0x8c00d000
# 166 "include/kui/retail_loader_layout.h"
#define KUI_RETAIL_CE_ASYNC_LIMIT 0x8c00d800

#define KUI_RETAIL_CE_ASYNC_HOOK_STACK 0x8c00e000



#define KUI_RETAIL_CE_KERNEL 0x8c008324
#define KUI_RETAIL_CE_KERNEL_WORDS 4


#define KUI_RETAIL_CE_STREAM_BUS 0x8c008334


#define KUI_RETAIL_CE_PROBE_SEED_ENTRY 0x8c008334


#define KUI_RETAIL_CE_POOL_ENTRY 0x8c008334
# 199 "include/kui/retail_loader_layout.h"
#define KUI_RETAIL_RESIDENT_LIMIT KUI_RETAIL_ASYNC_LIMIT





#define KUI_RETAIL_HOOK_STACK_BOTTOM KUI_RETAIL_RESIDENT_LIMIT




#define KUI_RETAIL_HOOK_STACK 0x8c00c000






#define KUI_RETAIL_RAM_END 0x8d000000
# 20 "src/loader/native_readahead_aux.c" 2
#define RA_LOW_LIMIT KUI_RETAIL_LOW_ASYNC_LIMIT
# 53 "src/loader/native_readahead_aux.c"
enum { RA_CLOSED=0u,RA_PAUSED=1u,RA_DMA=2u,RA_LOST=3u,RA_RESUME=4u };



#define SPEC_TOKEN_LIMIT 256u
__asm__(".global __kui_native_readahead_diagnostic_auxiliary\n"
        ".set __kui_native_readahead_diagnostic_auxiliary,1\n"
        ".global __kui_native_readahead_repair_diagnostic_auxiliary\n"
        ".set __kui_native_readahead_repair_diagnostic_auxiliary,1\n"
        ".global __kui_native_readahead_pio_auxiliary\n"
        ".set __kui_native_readahead_pio_auxiliary,1\n"
        ".global __kui_native_readahead_pio_pair_auxiliary\n"
        ".set __kui_native_readahead_pio_pair_auxiliary,1\n"
        ".global __kui_native_readahead_tick_budget_auxiliary\n"
        ".set __kui_native_readahead_tick_budget_auxiliary,1\n"
        ".global __kui_native_readahead_max_context_auxiliary\n"
        ".set __kui_native_readahead_max_context_auxiliary,1\n");

__asm__(".global __kui_native_general_lean_auxiliary\n"
        ".set __kui_native_general_lean_auxiliary,1\n");
# 81 "src/loader/native_readahead_aux.c"
__asm__(".global __kui_native_background_compact_auxiliary\n"
        ".set __kui_native_background_compact_auxiliary,1\n"
        ".global __kui_native_isolation_lease_bytes\n"
        ".set __kui_native_isolation_lease_bytes,0x47000\n");


#define C kui_native_readahead_aux_context
struct kui_native_readahead_aux_context kui_native_readahead_aux_context
    __attribute__((section(".data.native_ra_context"),aligned(32)))={0};





static uint32_t read_hw(uint32_t address,unsigned width) {
    if(width==1u)return *(volatile const uint8_t *)(uintptr_t)address;
    if(width==2u)return *(volatile const uint16_t *)(uintptr_t)address;
    return *(volatile const uint32_t *)(uintptr_t)address;
}

struct ra_clock {uint32_t counter,valid;};
static struct ra_clock clock_read(void) {
    uint32_t frqcr=read_hw(0xffc00000UL,2u);
    uint32_t tcor=read_hw(0xffd80008UL,4u);
    uint32_t tcr=read_hw(0xffd80010UL,2u);
    uint32_t tstr=read_hw(0xffd80004UL,1u);
    struct ra_clock result={read_hw(0xffd8000cUL,4u),
        kui_toy_pilot_clock_profile(frqcr,tcor,tcr,tstr)?1u:0u};
    return result;
}

# 1 "src/loader/toy_movie_present_trace.inc" 1




static struct {
    uint32_t owner, start_tick, on_time_limit;
    struct kui_toy_movie_present_trace *trace;
    
# 8 "src/loader/toy_movie_present_trace.inc" 3 4
   _Bool 
# 8 "src/loader/toy_movie_present_trace.inc"
        start_valid, last_valid;

    
# 10 "src/loader/toy_movie_present_trace.inc" 3 4
   _Bool 
# 10 "src/loader/toy_movie_present_trace.inc"
        render_active;

} toy_present;

static uint32_t toy_present_word(uint32_t address) {
    return *(volatile const uint32_t *)(uintptr_t)address;
}

void kui_toy_movie_present_boundary(uint32_t ctx,uintptr_t witness,unsigned phase) {
    const 
# 19 "src/loader/toy_movie_present_trace.inc" 3 4
         _Bool 
# 19 "src/loader/toy_movie_present_trace.inc"
              intro=witness==(uintptr_t)&kui_native_readahead_aux_context.movie_exit[1];
    struct kui_toy_movie_present_trace *trace=&kui_native_readahead_aux_context.present[intro];
    if(phase==1) {
        if(kui_native_readahead_aux_context.movie_exit[intro].start_status!=0x07dbu)return;



        const struct ra_clock now=clock_read();
        toy_present.owner=ctx;
        toy_present.start_tick=now.counter;

        toy_present.on_time_limit=0u;
        trace->on_time=0xffffffffUL
# 31 "src/loader/toy_movie_present_trace.inc"
                                ;



        toy_present.trace=trace;
        toy_present.start_valid=now.valid;
        toy_present.last_valid=
# 37 "src/loader/toy_movie_present_trace.inc" 3 4
                              0
# 37 "src/loader/toy_movie_present_trace.inc"
                                   ;

        toy_present.render_active=
# 39 "src/loader/toy_movie_present_trace.inc" 3 4
                                 0
# 39 "src/loader/toy_movie_present_trace.inc"
                                      ;

        if(!now.valid)++trace->clock_lost;
        return;
    }
    if(ctx!=toy_present.owner || trace!=toy_present.trace)return;
    const struct ra_clock now=clock_read();
    const uint32_t gap=trace->last_tick-now.counter;
    if(!now.valid || (toy_present.last_valid && gap>0x7fffffffL
# 47 "src/loader/toy_movie_present_trace.inc"
                                                            ))++trace->clock_lost;
    else if(toy_present.last_valid)trace->tail_gap=gap;
    toy_present.owner=0u;
}


static void toy_wire_course_frame(uint32_t now);


static void kui_toy_movie_present_observe(uint32_t ctx) {



    if(!ctx || ctx!=toy_present.owner)return;
    const struct ra_clock now=clock_read();
    const uint32_t frame=toy_present_word(ctx+0x1c0u)+1u;
    struct kui_toy_movie_present_trace *trace=toy_present.trace;



    if(!toy_present.on_time_limit) {
        const uint32_t fps=toy_present_word(ctx+0xa0u);
        if(fps>=10u && fps<=60u) {
            toy_present.on_time_limit=1171875u/fps;
            trace->on_time=0u;
        }
    }

    if(!now.valid)++trace->clock_lost;
    else if(!trace->submitted && toy_present.start_valid) {
        const uint32_t gap=toy_present.start_tick-now.counter;
        if(gap<=0x7fffffffL
# 78 "src/loader/toy_movie_present_trace.inc"
                        )trace->first_gap=gap;
        else ++trace->clock_lost;
    } else if(toy_present.last_valid) {
        const uint32_t gap=trace->last_tick-now.counter;
        if(gap>0x7fffffffL
# 82 "src/loader/toy_movie_present_trace.inc"
                       )++trace->clock_lost;
        else {
            if(gap>trace->max_gap) {
                trace->max_gap=gap;
                trace->max_gap_frame=trace->last_frame;
            }
            if(toy_present.on_time_limit && gap<=toy_present.on_time_limit &&
               frame==trace->last_frame+1u)++trace->on_time;
        }
    }

    if(now.valid)toy_wire_course_frame(now.counter);

    ++trace->submitted;
    trace->last_frame=frame;
    trace->last_tick=now.counter;
    toy_present.last_valid=now.valid;
}





void kui_toy_movie_render_enter(uint32_t ctx) {
    if(!toy_present.owner)return;
    ++toy_present.trace->render_entries;
    if(ctx==toy_present.owner)toy_present.render_active=
# 108 "src/loader/toy_movie_present_trace.inc" 3 4
                                                       1
# 108 "src/loader/toy_movie_present_trace.inc"
                                                           ;
}

void kui_toy_movie_render_leave(uint32_t ctx) {
    if(ctx==toy_present.owner)toy_present.render_active=
# 112 "src/loader/toy_movie_present_trace.inc" 3 4
                                                       0
# 112 "src/loader/toy_movie_present_trace.inc"
                                                            ;
}

void kui_toy_movie_scene_observe(void) {
    if(!toy_present.owner)return;
    ++toy_present.trace->scene_hits;
    if(toy_present.render_active)kui_toy_movie_present_observe(toy_present.owner);
}
# 113 "src/loader/native_readahead_aux.c" 2







static 
# 120 "src/loader/native_readahead_aux.c" 3 4
      _Bool 
# 120 "src/loader/native_readahead_aux.c"
           no_overlap(const void *a,size_t an,const void *b,size_t bn) {
    uintptr_t x=(uintptr_t)a,y=(uintptr_t)b;
    return x<=0xffffffffU 
# 122 "src/loader/native_readahead_aux.c"
                        -an && y<=0xffffffffU 
# 122 "src/loader/native_readahead_aux.c"
                                             -bn && (x+an<=y || y+bn<=x);
}

static 
# 125 "src/loader/native_readahead_aux.c" 3 4
      _Bool 
# 125 "src/loader/native_readahead_aux.c"
           low_code(uintptr_t address) {
    return !(address&1u) && address>=0x8c004028UL &&

        address<0x8c007e80;



}

static 
# 134 "src/loader/native_readahead_aux.c" 3 4
      _Bool 
# 134 "src/loader/native_readahead_aux.c"
           config_valid(const struct kui_native_ra_config *c) {
    if(!c || c->version!=1u || c->bytes!=sizeof(*c) ||
       !c->region || !c->ops || !c->data || c->data_bytes!=0x2d000UL ||
       c->lease_bytes!=0x47000UL || ((uintptr_t)c->data&31u) ||
       !no_overlap(c,sizeof(*c),&kui_native_readahead_aux_context,sizeof(kui_native_readahead_aux_context)) ||
       !no_overlap(c->data,c->data_bytes,&kui_native_readahead_aux_context,sizeof(kui_native_readahead_aux_context)) ||
       !no_overlap(c->data,c->data_bytes,c->region,sizeof(*c->region)) ||
       !no_overlap(c->data,c->data_bytes,c->ops,sizeof(*c->ops)))return 
# 141 "src/loader/native_readahead_aux.c" 3 4
                                                                       0
# 141 "src/loader/native_readahead_aux.c"
                                                                            ;

    uint32_t area=c->lease&0xe0000000UL,p=c->lease&0x1fffffffUL;
    uintptr_t ops=(uintptr_t)c->ops;
    if((area && area!=0x80000000UL && area!=0xa0000000UL) ||
       (p&31u) || p<0x0c010020UL ||
       p>0x0d000000UL -0x47000UL ||
       (uintptr_t)&kui_native_readahead_aux_context<(p|0xa0000000UL)+0x13000UL +64u ||
       (uintptr_t)&kui_native_readahead_aux_context>(p|0xa0000000UL)+0x13000UL +4096u-sizeof(kui_native_readahead_aux_context) ||
       (uintptr_t)c->region!=(p|0x80000000UL)+0x11880UL ||
       (uintptr_t)c->data!=(p|0xa0000000UL)+0x1a000UL ||
       (ops&3u) || ops<0x8c004028UL ||

       ops>0x8c007e80 -sizeof(*c->ops))return 
# 154 "src/loader/native_readahead_aux.c" 3 4
                                              0
# 154 "src/loader/native_readahead_aux.c"
                                                   ;
    uintptr_t cell=(uintptr_t)c->ops->region_storage;
    if(
       (cell&3u) || cell<0x8c004000UL || cell>0x8c007e80 -4u ||






       !low_code((uintptr_t)c->ops->deliver) || !low_code((uintptr_t)c->ops->hook) ||
       !low_code((uintptr_t)c->ops->unhook) || !low_code((uintptr_t)c->ops->fetch) ||

       !low_code((uintptr_t)c->ops->poll) || !low_code((uintptr_t)c->ops->take) ||



       !low_code((uintptr_t)c->ops->stop) || !low_code((uintptr_t)c->ops->busy) ||
       !low_code((uintptr_t)c->ops->feed))return 
# 172 "src/loader/native_readahead_aux.c" 3 4
                                                0
# 172 "src/loader/native_readahead_aux.c"
                                                     ;



    uintptr_t player=(uintptr_t)c->cdda_player;
    if(player && ((player&1u) || player<(p|0x80000000UL)+64u ||
       player>=(p|0x80000000UL)+0x11000UL))return 
# 178 "src/loader/native_readahead_aux.c" 3 4
                                                                                      0
# 178 "src/loader/native_readahead_aux.c"
                                                                                           ;





    if(c->cdda_mail && !kui_toy_cdda_mail_address((uint32_t)(uintptr_t)c->cdda_mail,
       (p|0xa0000000UL)+64u,(p|0xa0000000UL)+0x11000UL))
        return 
# 186 "src/loader/native_readahead_aux.c" 3 4
              0
# 186 "src/loader/native_readahead_aux.c"
                   ;


    const struct kui_native_ra_low_ops *o=c->ops;
    return o->magic==0x4b52414fUL && o->version==1u &&
        o->bytes==sizeof(*o) && o->region_storage && *o->region_storage==c->region &&

        o->deliver && o->hook && o->unhook && o->fetch &&

        o->poll && o->take &&



        o->stop && o->busy && o->feed;




}
# 224 "src/loader/native_readahead_aux.c"
static void toy_wire_reset(
# 224 "src/loader/native_readahead_aux.c" 3 4
                          _Bool 
# 224 "src/loader/native_readahead_aux.c"
                               all);


static void toy_cdda_reset(void);

int kui_native_readahead_aux_init(const struct kui_native_ra_config *c) {
    if(kui_native_readahead_aux_context.busy || kui_native_readahead_aux_context.initialized || !config_valid(c))return -1;
    struct kui_native_ra_cache cache;

    if(!kui_native_ra_cache_init(&cache,c->data,(360u * 512u)))return -1;




    const struct kui_toy_suite_seed *seed=&c->suite_seed;
    uint32_t max_seed=0x2d000UL/(66==1?2048u:512u);
    if(c->suite_source>2u || seed->count[0]>max_seed || seed->count[1]>max_seed-seed->count[0] ||
       (seed->count[1] && !seed->count[0]) ||
       seed->base[0]>0xffffffffUL 
# 242 "src/loader/native_readahead_aux.c"
                              -seed->count[0] || seed->base[1]>0xffffffffUL 
# 242 "src/loader/native_readahead_aux.c"
                                                                         -seed->count[1])return -1;

    memset(&kui_native_readahead_aux_context,0,sizeof(kui_native_readahead_aux_context));
    kui_native_readahead_aux_context.config=*c;kui_native_readahead_aux_context.cache=cache;kui_native_readahead_aux_context.initialized=1u;




    kui_native_readahead_aux_context.demand.owner_verified=c->toy_poll_owner;





    kui_native_readahead_aux_context.suite_source=c->suite_source;





    for(unsigned i=0;i<4u;i++)
        if(c->movie_ranges[i].count)kui_native_readahead_aux_context.movie_mask|=1u<<i;


    toy_wire_reset(
# 266 "src/loader/native_readahead_aux.c" 3 4
                  1
# 266 "src/loader/native_readahead_aux.c"
                      );



    toy_cdda_reset();

    return 0;
}
# 344 "src/loader/native_readahead_aux.c"
static 
# 344 "src/loader/native_readahead_aux.c" 3 4
      _Bool 
# 344 "src/loader/native_readahead_aux.c"
           skipped(enum kui_native_ra_skip reason) {
    ++kui_native_readahead_aux_context.diagnostics.skipped[reason];return 
# 345 "src/loader/native_readahead_aux.c" 3 4
                                          1
# 345 "src/loader/native_readahead_aux.c"
                                              ;

}
# 510 "src/loader/native_readahead_aux.c"
static unsigned movie_variant(const struct kui_retail_gd *s);






static 
# 517 "src/loader/native_readahead_aux.c" 3 4
      _Bool 
# 517 "src/loader/native_readahead_aux.c"
           suite_raw(const kui_retail_async_region_type *r) {
    const struct kui_retail_async *e=&r->engine;
    const struct kui_retail_gd *s=&r->shared.service;
    if(kui_native_readahead_aux_context.suite_source!=1u || !e->active || e->failed || !s->pending || e->token!=s->token ||
       s->sector_bytes!=2048u || !s->count ||
       !e->cursor.manifest || e->cursor.track>=e->cursor.manifest->track_count ||
       e->cursor.track>=160 || e->cursor.raw)return 
# 523 "src/loader/native_readahead_aux.c" 3 4
                                                                         0
# 523 "src/loader/native_readahead_aux.c"
                                                                              ;
    const struct kui_retail_track *track=&e->cursor.manifest->slots[e->cursor.track].track;
    return kui_retail_track_sector_bytes(track)==2352u &&
        kui_retail_track_header_bytes(track)==16u;
}


static unsigned suite_file(const struct kui_retail_gd *s) {
    const unsigned variant=movie_variant(s);
    if(!variant)return 0u;
    const struct kui_toy_movie_range *movie=&kui_native_readahead_aux_context.config.movie_ranges[variant-1u];
    return s->lba<movie->lba || s->lba-movie->lba>=movie->count ||
        s->count>movie->count-(s->lba-movie->lba)?0u:variant;
}
# 561 "src/loader/native_readahead_aux.c"
enum { TOY_REFILL_TICKS=1172u, TOY_REFILL_BLOCKS=3u, TOY_REFILL_EXTRA_LIMIT=256u };

static inline 
# 563 "src/loader/native_readahead_aux.c" 3 4
             _Bool 
# 563 "src/loader/native_readahead_aux.c"
                  toy_refill_time_left(struct ra_clock start) {
    const struct ra_clock now=clock_read();
    return now.valid && start.counter-now.counter<TOY_REFILL_TICKS;
}





# 1 "src/loader/toy_resume_verify.inc" 1

# 1 "include/kui/hash.h" 1


#define KUI_HASH_H 
# 1 "include/kui/core.h" 1


#define KUI_CORE_H 


# 1 "/home/user/K-UI-NeXT/.deps/sh-elf/lib/gcc/sh-elf/15.2.0/include/stddef.h" 1 3 4
# 7 "include/kui/core.h" 2


#define KUI_RAW_BYTES 2352u
#define KUI_DATA_BYTES 2048u


enum kui_command_result {
    KUI_CMD_OK, KUI_CMD_FAILED, KUI_CMD_TIMEOUT, KUI_CMD_CANCELLED,
    KUI_CMD_RECOVERY_FAILED, KUI_CMD_INVALID
};
struct kui_command_ops {
    void *ctx;
    uint64_t (*now_ms)(void *);
    void (*yield)(void *);
    
# 21 "include/kui/core.h" 3 4
   _Bool 
# 21 "include/kui/core.h"
        (*cancelled)(void *);
    int (*submit)(void *, int command, void *params);
    int (*poll)(void *, int handle);
    void (*abort)(void *, int handle);
};



enum kui_command_result kui_command(const struct kui_command_ops *ops,
    int command, void *params, uint32_t timeout_ms, uint32_t abort_ms);
# 41 "include/kui/core.h"
struct kui_command_async { int handle; uint64_t start; uint32_t timeout_ms, abort_ms; 
# 41 "include/kui/core.h" 3 4
                                                                                     _Bool 
# 41 "include/kui/core.h"
                                                                                          live; };
enum kui_command_result kui_command_begin(const struct kui_command_ops *ops,
    int command, void *params, uint32_t timeout_ms, uint32_t abort_ms,
    struct kui_command_async *out);


# 46 "include/kui/core.h" 3 4
_Bool 
# 46 "include/kui/core.h"
    kui_command_ready(const struct kui_command_ops *ops, struct kui_command_async *async);
enum kui_command_result kui_command_end(const struct kui_command_ops *ops,
    struct kui_command_async *async);
const char *kui_command_name(enum kui_command_result result);

struct kui_volume { uint32_t start, count; 
# 51 "include/kui/core.h" 3 4
                                          _Bool 
# 51 "include/kui/core.h"
                                               partitioned; };



# 54 "include/kui/core.h" 3 4
_Bool 
# 54 "include/kui/core.h"
    kui_select_volume(const uint8_t mbr[512], uint64_t blocks,
                       struct kui_volume *out);

# 56 "include/kui/core.h" 3 4
_Bool 
# 56 "include/kui/core.h"
    kui_block_range(uint64_t start, uint64_t count, uint64_t total);

# 57 "include/kui/core.h" 3 4
_Bool 
# 57 "include/kui/core.h"
    kui_fad_to_lba(uint32_t fad, uint32_t *lba);

struct kui_track { unsigned number, control; uint32_t start, end; };
struct kui_toc { struct kui_track tracks[99]; unsigned count; };


# 62 "include/kui/core.h" 3 4
_Bool 
# 62 "include/kui/core.h"
    kui_parse_toc(const uint32_t entries[99], uint32_t first, uint32_t last,
                   uint32_t leadout, struct kui_toc *out);
unsigned kui_sample_points(const struct kui_track *track, uint32_t points[3]);
int kui_data_offset(const uint8_t raw[2352u]);

# 66 "include/kui/core.h" 3 4
_Bool 
# 66 "include/kui/core.h"
    kui_guard_is(const uint8_t *data, size_t size, uint8_t value);


void kui_pattern(uint8_t *out, uint64_t offset, size_t size);
uint32_t kui_crc32(uint32_t previous, const void *data, size_t size);
# 5 "include/kui/hash.h" 2
struct kui_sha256 { uint32_t h[8]; uint64_t bytes; uint8_t block[64]; };
void kui_sha256_init(struct kui_sha256 *s);
void kui_sha256_update(struct kui_sha256 *s, const void *data, size_t size);

void kui_sha256_digest(const struct kui_sha256 *s, uint8_t digest[32]);
void kui_hex(const uint8_t *bytes, size_t size, char *out);
uint32_t kui_cd_edc(const uint8_t *data, size_t size);



uint32_t kui_crc32_capture(uint32_t previous,const void *data,size_t size);

# 16 "include/kui/hash.h" 3 4
_Bool 
# 16 "include/kui/hash.h"
    kui_sector_edc_valid(const uint8_t raw[2352u]);




# 20 "include/kui/hash.h" 3 4
_Bool 
# 20 "include/kui/hash.h"
    kui_sector_edc_valid_at(const uint8_t raw[2352u],uint32_t fad);
# 3 "src/loader/toy_resume_verify.inc" 2




enum { TOY_RESUME_IDLE, TOY_RESUME_STAGE, TOY_RESUME_RESTART, TOY_RESUME_STRICT };
# 17 "src/loader/toy_resume_verify.inc"
#define TOY_RESUME_MAX_SECTORS KUI_RETAIL_IMAGE_MAX_SECTORS

_Static_assert(64u*2352u<=0x2d000UL,
    "All admitted raw request bytes fit the existing owned arena");

static uint8_t *toy_resume_data(void) {





    return (void *)((uintptr_t)kui_native_readahead_aux_context.config.data&~0x20000000UL);

}

static void toy_resume_invalidate(void) {
    kui_native_readahead_aux_context.resume.token=0u;
    kui_native_readahead_aux_context.resume.state=TOY_RESUME_IDLE;
}

static void toy_resume_write(void *context,uint32_t offset,const uint8_t *bytes,uint32_t count) {
    struct kui_retail_async *e=context;
    if(e->failed)return;
    const uint32_t begin=kui_native_readahead_aux_context.resume.checked*2352u;
    const uint32_t end=begin+2352u;
    if(kui_native_readahead_aux_context.resume.checked>=kui_native_readahead_aux_context.resume.cursor.count || offset!=kui_native_readahead_aux_context.resume.written ||
       offset<begin || offset>=end || !count || count>end-offset) {
        e->failed=KUI_GD_ERROR_IO;
        return;
    }
    uint8_t *data=toy_resume_data();



    memcpy(data+offset,bytes,count);

    kui_native_readahead_aux_context.resume.written=offset+count;
    if(kui_native_readahead_aux_context.resume.written==end) {
        const uint8_t *raw=data+begin;
        const uint32_t fad=kui_native_readahead_aux_context.resume.cursor.lba+kui_native_readahead_aux_context.resume.checked+150u;



        const 
# 60 "src/loader/toy_resume_verify.inc" 3 4
             _Bool 
# 60 "src/loader/toy_resume_verify.inc"
                  valid=raw[15]==1u && kui_sector_edc_valid_at(raw,fad);

        if(!valid) {
            e->failed=KUI_GD_ERROR_IO;
            return;
        }
        ++kui_native_readahead_aux_context.resume.checked;
    }
}

static 
# 70 "src/loader/toy_resume_verify.inc" 3 4
      _Bool 
# 70 "src/loader/toy_resume_verify.inc"
           toy_resume_begin(kui_retail_async_region_type *r,unsigned variant) {
    struct kui_retail_async *e=&r->engine;
    const struct kui_retail_gd *s=&r->shared.service;
    const struct kui_retail_cursor *c=&e->cursor;
    if(!c->write || c->manifest!=e->manifest || c->done || c->offset ||
       c->lba!=s->lba || !c->count || c->count!=s->count || c->count>64u ||
       c->lba>719851u-c->count || !r->shared.port.acquired || r->shared.port.fault)
        return 
# 77 "src/loader/toy_resume_verify.inc" 3 4
              0
# 77 "src/loader/toy_resume_verify.inc"
                   ;
    if(kui_retail_cursor_begin(&kui_native_readahead_aux_context.resume.cursor,c->manifest,c->lba,c->count,
        KUI_GAME_SECTOR_RAW,toy_resume_write,e)!=KUI_GAME_OK)return 
# 79 "src/loader/toy_resume_verify.inc" 3 4
                                                                   0
# 79 "src/loader/toy_resume_verify.inc"
                                                                        ;
    kui_native_readahead_aux_context.resume.written=kui_native_readahead_aux_context.resume.checked=0u;
    kui_native_readahead_aux_context.resume.resumed_start=r->shared.stream.stats.toy_resumed_blocks;
    kui_native_readahead_aux_context.resume.variant=(uint8_t)variant;
    kui_native_readahead_aux_context.resume.state=TOY_RESUME_STAGE;
    return 
# 84 "src/loader/toy_resume_verify.inc" 3 4
          1
# 84 "src/loader/toy_resume_verify.inc"
              ;
}

static void toy_resume_retry(kui_retail_async_region_type *r) {
    struct kui_retail_async *e=&r->engine;


    e->failed=0u;e->active=1u;
    if(e->in_irq) {



        if(kui_native_readahead_aux_context.config.ops->busy())(void)kui_native_readahead_aux_context.config.ops->poll(
# 96 "src/loader/toy_resume_verify.inc" 3 4
                                                        1
# 96 "src/loader/toy_resume_verify.inc"
                                                            );
        return;
    }
    if(kui_native_readahead_aux_context.config.ops->stop()!=KUI_SCI_STREAM_OK) {
        e->failed=KUI_GD_ERROR_IO;e->active=0u;
    }
    e->retries=e->since=0u;
    kui_native_readahead_aux_context.resume.state=TOY_RESUME_STRICT;
}


static void toy_resume_slice(kui_retail_async_region_type *r,unsigned clip) {
    const struct ra_clock start=clock_read();
    const uint32_t blocks=r->engine.stats.call_blocks;
    const uint32_t polled=r->shared.stream.stats.polled;


    kui_native_readahead_aux_context.config.ops->deliver(0u);
    if(!start.valid)return;
    const uint32_t first=r->engine.stats.call_blocks;
    unsigned extra=0u;
    while(r->engine.active && !r->engine.failed &&
          r->engine.stats.call_blocks-blocks<TOY_REFILL_BLOCKS &&
          r->shared.stream.stats.polled==polled && extra<TOY_REFILL_EXTRA_LIMIT) {
        if(!toy_refill_time_left(start))break;
        ++extra;
        kui_native_readahead_aux_context.config.ops->deliver(0u);
    }
    if(extra) {
        struct kui_toy_demand_movie_trace *movie=&kui_native_readahead_aux_context.demand.movie[clip];
        ++movie->slice_visits;
        movie->slice_blocks+=r->engine.stats.call_blocks-first;
    }
}


static 
# 132 "src/loader/toy_resume_verify.inc" 3 4
      _Bool 
# 132 "src/loader/toy_resume_verify.inc"
           toy_resume_deliver(uint32_t wait,kui_retail_async_region_type *r,
    unsigned variant,
# 133 "src/loader/toy_resume_verify.inc" 3 4
                    _Bool 
# 133 "src/loader/toy_resume_verify.inc"
                         selected) {
    struct kui_retail_async *e=&r->engine;
    struct kui_sci_stream_state *stream=&r->shared.stream;
    const struct kui_retail_gd *s=&r->shared.service;
    if(!s->pending || !s->token || e->token!=s->token) {
        toy_resume_invalidate();
        return 
# 139 "src/loader/toy_resume_verify.inc" 3 4
              0
# 139 "src/loader/toy_resume_verify.inc"
                   ;
    }
    if(kui_native_readahead_aux_context.resume.token!=s->token) {
        kui_native_readahead_aux_context.resume.token=s->token;
        kui_native_readahead_aux_context.resume.state=TOY_RESUME_IDLE;
    }
    if(kui_native_readahead_aux_context.resume.state==TOY_RESUME_STRICT)return 
# 145 "src/loader/toy_resume_verify.inc" 3 4
                                               0
# 145 "src/loader/toy_resume_verify.inc"
                                                    ;
    if(kui_native_readahead_aux_context.resume.state==TOY_RESUME_RESTART) {
        toy_resume_retry(r);
        return 
# 148 "src/loader/toy_resume_verify.inc" 3 4
              1
# 148 "src/loader/toy_resume_verify.inc"
                  ;
    }
    if(kui_native_readahead_aux_context.resume.state==TOY_RESUME_IDLE && (!selected || !toy_resume_begin(r,variant)))
        return 
# 151 "src/loader/toy_resume_verify.inc" 3 4
              0
# 151 "src/loader/toy_resume_verify.inc"
                   ;




    const unsigned clip=(kui_native_readahead_aux_context.resume.variant-1u)/2u;
    if(selected && variant==kui_native_readahead_aux_context.resume.variant) {
        const struct kui_retail_cursor original=e->cursor;
        const uint8_t original_policy=stream->toy_suite_active;
        e->cursor=kui_native_readahead_aux_context.resume.cursor;



        const uint32_t parked_lba=stream->position;
        const 
# 165 "src/loader/toy_resume_verify.inc" 3 4
             _Bool 
# 165 "src/loader/toy_resume_verify.inc"
                  wake_resume=e->in_irq==2u && stream->state==RA_RESUME &&
            parked_lba==e->cursor.block;
        const uint32_t resumed=stream->stats.toy_resumed_blocks;



        stream->toy_suite_active=original_policy|8u|
            (!e->in_irq || wake_resume?16u:0u);

        if(!e->in_irq && (stream->toy_suite_poll==1u || stream->toy_suite_poll==2u))
            toy_resume_slice(r,clip);
        else kui_native_readahead_aux_context.config.ops->deliver(wait);




        if(wake_resume && !e->failed &&
           ((stream->state==RA_DMA && stream->position==parked_lba) ||
            stream->stats.toy_resumed_blocks!=resumed))
            ++kui_native_readahead_aux_context.demand.movie[clip].wake_resumes;

        stream->toy_suite_active=original_policy;
        kui_native_readahead_aux_context.resume.cursor=e->cursor;
        e->cursor=original;
        if(!e->failed && e->active)return 
# 189 "src/loader/toy_resume_verify.inc" 3 4
                                         1
# 189 "src/loader/toy_resume_verify.inc"
                                             ;
        if(!e->failed && s->pending && s->token==kui_native_readahead_aux_context.resume.token && e->token==s->token &&
           kui_native_readahead_aux_context.resume.cursor.done==original.count && kui_native_readahead_aux_context.resume.checked==original.count &&
           kui_native_readahead_aux_context.resume.written==original.count*2352u) {
            const uint8_t *raw=toy_resume_data();



            for(uint32_t sector=0u;sector<original.count && !e->failed;
                ++sector,raw+=2352u)
                original.write(original.context,sector*2048u,
                    raw+16u,2048u);
            if(!e->failed) {
                e->cursor.done=original.count;
                e->cursor.block=kui_native_readahead_aux_context.resume.cursor.block;
                e->cursor.run=kui_native_readahead_aux_context.resume.cursor.run;
                kui_native_readahead_aux_context.suite[clip]+=stream->stats.toy_resumed_blocks-kui_native_readahead_aux_context.resume.resumed_start;
            }
            toy_resume_invalidate();
            return 
# 208 "src/loader/toy_resume_verify.inc" 3 4
                  1
# 208 "src/loader/toy_resume_verify.inc"
                      ;
        }
    }



    ++kui_native_readahead_aux_context.suite[2u+clip];
    kui_native_readahead_aux_context.resume.state=TOY_RESUME_RESTART;
    toy_resume_retry(r);
    return 
# 217 "src/loader/toy_resume_verify.inc" 3 4
          1
# 217 "src/loader/toy_resume_verify.inc"
              ;
}
# 573 "src/loader/native_readahead_aux.c" 2


# 1 "src/loader/toy_movie_ahead.inc" 1





#define A KUI_TOY_AHEAD




#define AHEAD_LOW_PIPE (KUI_TOY_SUITE_MODE == 66 && !KUI_TOY_WIRE_STREAM)






enum { AHEAD_SLOTS=62u, AHEAD_TOKEN_WAIT=5u, AHEAD_TOKEN_LIMIT=65536u };





enum { AHEAD_REQUEST_MAX=AHEAD_SLOTS-2u<64u?
    AHEAD_SLOTS-2u:64u };




#define AHEAD_SEQ (KUI_TOY_WIRE_STREAM && KUI_TOY_WIRE_SEQ)



enum { AHEAD_OTHER=5u };





#define AHEAD_ANY (AHEAD_SEQ && KUI_TOY_WIRE_ANY)





#define AHEAD_QUERY (AHEAD_ANY && KUI_TOY_WIRE_QUERY)





enum { AHEAD_SLICE=16u };

_Static_assert(AHEAD_SLOTS*2352u<=0x2d000UL,
    "Verified movie window must fit the private reader arena");
# 74 "src/loader/toy_movie_ahead.inc"
static uint8_t *toy_ahead_sector(uint32_t lba) {
    uint32_t slot=(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).head+lba-(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).first;
    if(slot>=AHEAD_SLOTS)slot-=AHEAD_SLOTS;
    return toy_resume_data()+slot*2352u;
}


# 1 "src/loader/toy_wire_ahead.inc" 1
# 14 "src/loader/toy_wire_ahead.inc"
# 1 "src/loader/toy_wire_stream.h" 1


#define KUI_TOY_WIRE_STREAM_H 
# 29 "src/loader/toy_wire_stream.h"
#define KUI_WIRE_RING_BYTES 32768u
#define KUI_WIRE_SEGMENT_MAX 8192u
#define KUI_WIRE_HOLES 256u
#define KUI_WIRE_BLOCK_LOST 24u


#define KUI_WIRE_GOOD_RUN 128u

#define KUI_WIRE_BACKOFF_MIN 64u
#define KUI_WIRE_BACKOFF_MAX 1024u




#define KUI_WIRE_FIXED_WAIT 2048u
# 65 "src/loader/toy_wire_stream.h"
#define KUI_WIRE_BLOCK_BYTES 512u
# 74 "src/loader/toy_wire_stream.h"
#define KUI_WIRE_TABLE_BYTES 1536u




enum kui_wire_state {
    KUI_WIRE_OFF,
    KUI_WIRE_RUN,
    KUI_WIRE_WAIT,
    KUI_WIRE_FULL,
    KUI_WIRE_FAULT
};
enum kui_wire_error {
    KUI_WIRE_OK,
    KUI_WIRE_E_CHANNEL = 1,
    KUI_WIRE_E_BUS,
    KUI_WIRE_E_START,
    KUI_WIRE_E_FOREIGN = 16,
    KUI_WIRE_E_HANDOFF,
    KUI_WIRE_E_END,
    KUI_WIRE_E_STOP,
    KUI_WIRE_E_ARM,
    KUI_WIRE_E_HOLES
};

enum kui_wire_parse {
    KUI_WIRE_NEED = 0,
    KUI_WIRE_BLOCK = 1,
    KUI_WIRE_LOST_FRAME = -1,
    KUI_WIRE_BAD_CRC = -2,
    KUI_WIRE_AMBIGUOUS = -3
};



enum kui_wire_kind {



    KUI_WIRE_LOOSE,
    KUI_WIRE_CLEAN,




    KUI_WIRE_REBUILT
};

struct kui_wire_block {
    const uint8_t *data;
    const uint16_t *lost;
    uint32_t lost_count;

    uint32_t kind;
    uint32_t rebuilt_at;

};
struct kui_wire_stream {
    uint32_t state, error, detail;
    uint32_t mode;

    uint32_t head;
    uint32_t seg_begin, seg_len;
    uint32_t run_begin;
    uint32_t tail;
    uint32_t want;
    uint32_t backoff, wait_tick;
    uint32_t hole_put, hole_get;
    uint32_t phase, data_at, gap_hole, alternative;
    uint32_t sptr, saved_dma[4];
    uint32_t timer_reg, timer_bit, timer_event, timer_slot, timer_shift, timer_callback;

    uint32_t timer_default;
    uint32_t timer_saved[3];

    uint32_t ring_physical;
    uint8_t *ring;

    uint8_t *blocks;
    uint8_t *block;

    uint8_t *reverse;
    uint16_t *crc;
    uint8_t *inverse;
    struct kui_wire_counters *n;
    uint32_t floor;
    uint32_t wait_ticks;

    uint32_t gap_begin;
    uint32_t handed;
    uint32_t last_kind;


    uint16_t *crc2;
    uint32_t held[256u / 32u];


    uint32_t began;


    uint32_t asked;
    uint32_t msb;
    uint32_t token;

    uint32_t hole[256u];
    uint16_t lost[24u];






    struct kui_wire_timers *timers;
    uint32_t timer_vbr;
    uint32_t timer_left[3];
    uint32_t timer_armed;

};
# 208 "src/loader/toy_wire_stream.h"

# 208 "src/loader/toy_wire_stream.h" 3 4
_Bool 
# 208 "src/loader/toy_wire_stream.h"
    kui_wire_start(struct kui_wire_stream *, struct kui_wire_counters *counters,
    uint8_t *ring, uint8_t *tables, uint8_t sptr, uint32_t timer_callback,
    uint32_t timer_vbr, uint32_t timer_default


    , struct kui_wire_timers *timers

    );







void kui_wire_service(struct kui_wire_stream *);

void kui_wire_timer(struct kui_wire_stream *);
# 239 "src/loader/toy_wire_stream.h"

# 239 "src/loader/toy_wire_stream.h" 3 4
_Bool 
# 239 "src/loader/toy_wire_stream.h"
    kui_wire_overdue(const struct kui_wire_stream *);



enum kui_wire_parse kui_wire_next(struct kui_wire_stream *, struct kui_wire_block *);




# 247 "src/loader/toy_wire_stream.h" 3 4
_Bool 
# 247 "src/loader/toy_wire_stream.h"
    kui_wire_stop(struct kui_wire_stream *);






void kui_wire_route_hook(struct kui_toy_wire_report *report, const void *region, void (*hook)(void));
# 15 "src/loader/toy_wire_ahead.inc" 2


# 1 "include/kui/native_sdk_sci_runtime.h" 1


#define KUI_NATIVE_SDK_SCI_RUNTIME_H 
# 21 "include/kui/native_sdk_sci_runtime.h"
#define KUI_NATIVE_STANDALONE_READER 0


#define KUI_NATIVE_STANDALONE_STAGE 0
# 33 "include/kui/native_sdk_sci_runtime.h"
#define KUI_NATIVE_STANDALONE_STRUCTURAL 0
# 62 "include/kui/native_sdk_sci_runtime.h"
#define KUI_NATIVE_SDK_SCI_DESCRIPTOR_MAGIC 0x4b535231
#define KUI_NATIVE_SDK_SCI_DESCRIPTOR_VERSION 1
#define KUI_NATIVE_SDK_SCI_DESCRIPTOR_BYTES 20
#define KUI_NATIVE_SDK_SCI_DESCRIPTOR_ENTRY_OFFSET 36
#define KUI_NATIVE_SDK_SCI_COOKIE 0x53434931
#define KUI_NATIVE_SDK_SCI_COOKIE_INDEX 12
#define KUI_NATIVE_SDK_SCI_DEFAULT_INDEX 13
#define KUI_NATIVE_SDK_SCI_VBR_INDEX 14
#define KUI_NATIVE_SDK_SCI_COOKIE_OFFSET 0x530
#define KUI_NATIVE_SDK_SCI_DEFAULT_OFFSET 0x534
#define KUI_NATIVE_SDK_SCI_VBR_OFFSET 0x538
#define KUI_NATIVE_SDK_SCI_OWNER_VBR 0x8c00f400
#define KUI_NATIVE_SDK_SCI_ERI_SLOT_OFFSET 0x25c
#define KUI_NATIVE_SDK_SCI_RXI_SLOT_OFFSET 0x260
#define KUI_NATIVE_SDK_SCI_VBR_FIRST 0x8c000000
#define KUI_NATIVE_SDK_SCI_VBR_LAST 0x8cfff900
#define KUI_NATIVE_SDK_SCI_VBR_SPAN 0x660







static inline 
# 86 "include/kui/native_sdk_sci_runtime.h" 3 4
             _Bool 
# 86 "include/kui/native_sdk_sci_runtime.h"
                  kui_native_sdk_sci_vbr_address(uint32_t vbr) {
    return !(vbr&255u) && vbr-0x8c000000UL<0x00fffa00UL;
}
struct kui_native_sdk_sci_runtime_exports {
    uint32_t magic,version,bytes,callback,region_storage;
};
_Static_assert(sizeof(struct kui_native_sdk_sci_runtime_exports)==20,
    "SDK SCI runtime descriptor");
void kui_retail_sdk_sci_entry(void);
uint32_t kui_retail_sdk_sci_dispatch(uint32_t event);
# 18 "src/loader/toy_wire_ahead.inc" 2

# 1 "include/kui/mode1_erasure.h" 1


#define KUI_MODE1_ERASURE_H 




#define KUI_MODE1_ERASURE_MAX 32u
# 22 "include/kui/mode1_erasure.h"

# 22 "include/kui/mode1_erasure.h" 3 4
_Bool 
# 22 "include/kui/mode1_erasure.h"
    kui_mode1_fill_lost(uint8_t raw[2352], const uint16_t *lost, unsigned count, uint32_t fad);





# 27 "include/kui/mode1_erasure.h" 3 4
_Bool 
# 27 "include/kui/mode1_erasure.h"
    kui_mode1_parity_holds(const uint8_t raw[2352]);
# 20 "src/loader/toy_wire_ahead.inc" 2

# 1 "src/loader/toy_wire_msf.h" 1


#define KUI_TOY_WIRE_MSF_H 
# 14 "src/loader/toy_wire_msf.h"
static inline uint32_t kui_toy_msf_next(uint32_t msf) {
#define KUI_TOY_BCD_NEXT(x) ((x) + (((x) & 15u) == 9u ? 7u : 1u))
    uint32_t minutes = msf & 255u, seconds = msf >> 8 & 255u, frames = ((msf >> 16 & 255u) + (((msf >> 16 & 255u) & 15u) == 9u ? 7u : 1u));
    if(frames == 0x75u) {
        frames = 0u;
        seconds = ((seconds) + (((seconds) & 15u) == 9u ? 7u : 1u));
        if(seconds == 0x60u) {
            seconds = 0u;
            minutes = ((minutes) + (((minutes) & 15u) == 9u ? 7u : 1u));
        }
    }
#undef KUI_TOY_BCD_NEXT
    return minutes | seconds << 8 | frames << 16;
}
# 22 "src/loader/toy_wire_ahead.inc" 2


enum { TOY_WIRE_STALL_LIMIT=8u, TOY_WIRE_SEEK_STEPS=64u };
enum { TOY_WIRE_TICKS_FOREGROUND=1172u, TOY_WIRE_TICKS_INTERRUPT=390u };
# 51 "src/loader/toy_wire_ahead.inc"
enum { TOY_WIRE_MENDS=6u, TOY_WIRE_SAMPLE=16u, TOY_WIRE_P_END=2248u };
# 65 "src/loader/toy_wire_ahead.inc"
struct toy_wire_keep {
    struct kui_toy_wire_report report;
    uint32_t on, bad, stalls;
    uint32_t solid;
    uint32_t lost_count;
    uint32_t block_lost_count;
    const uint8_t *block;
    const uint16_t *block_lost;
    uint16_t lost[32u +2u];

    uint32_t block_kind, block_rebuilt;
    uint32_t block_open;
    uint32_t loose;
    uint32_t mend_count;
    uint32_t light_run, light_off;




    uint32_t head_fad;
    uint8_t head[4];
    uint16_t mend[TOY_WIRE_MENDS];






    uint32_t wait_token, wait_start;


    uint32_t update_tick;
    uint32_t clock_good;





    uint32_t seen_start, seen_out, seen_skip, seen_interrupt, seen_tick;





    uint32_t seen_pause;




    uint32_t stay_token, stay_verified, stay_tick;


    uint32_t query_token;





    uint32_t stand_mark, stand_tick, stand_stop;

};
#define TOY_WIRE_STATE_OFFSET (AHEAD_SLOTS*KUI_GAME_RAW_BYTES)
# 136 "src/loader/toy_wire_ahead.inc"
#define TOY_WIRE_KEEP_OFFSET (KUI_RETAIL_IMAGE_MAX_SECTORS*KUI_GAME_RAW_BYTES)

#define TOY_WIRE_RING_OFFSET (KUI_NATIVE_RA_DATA_BYTES-KUI_WIRE_RING_BYTES)
# 150 "src/loader/toy_wire_ahead.inc"
#define TOY_WIRE_BLOCK_OFFSET ((TOY_WIRE_STATE_OFFSET+(uint32_t)sizeof(struct kui_wire_stream)+16383u)&~UINT32_C(16383))
#define TOY_WIRE_TABLE_OFFSET (TOY_WIRE_BLOCK_OFFSET+KUI_WIRE_BLOCK_BYTES)
#define TOY_WIRE_TABLE_END (TOY_WIRE_TABLE_OFFSET+KUI_WIRE_TABLE_BYTES+KUI_WIRE_BLOCK_BYTES)



_Static_assert(0x1a000UL==0x1a000UL &&
    0x1a000UL -0x19900UL<=4096u,
    "The private stack ends at the arena and is at most the 4 KiB its cache lines are told by");





_Static_assert((((((AHEAD_SLOTS*2352u)+(uint32_t)sizeof(struct kui_wire_stream)+16383u)&~16383UL)+512u)+1536u +512u)-(((AHEAD_SLOTS*2352u)+(uint32_t)sizeof(struct kui_wire_stream)+16383u)&~16383UL)<=16384u-4096u,
    "Block buffers and tables use none of the stack's cache lines");
_Static_assert((512u +1536u)/32u>=18u+16u,
    "The second block buffer is further from the first than a block's bytes in the ring reach");
# 176 "src/loader/toy_wire_ahead.inc"
_Static_assert((64u*2352u)==150528UL,
    "The worker reads the kept counters at their published offset");
_Static_assert((((((AHEAD_SLOTS*2352u)+(uint32_t)sizeof(struct kui_wire_stream)+16383u)&~16383UL)+512u)+1536u +512u)<=(64u*2352u) && ((((AHEAD_SLOTS*2352u)+(uint32_t)sizeof(struct kui_wire_stream)+16383u)&~16383UL)+512u)%32u==0u,
    "Stream state, tables and block buffers fit below the kept counters");
_Static_assert((64u*2352u)+sizeof(struct toy_wire_keep)<=(0x2d000UL -32768u),
    "Kept counters end before the ring");
_Static_assert((0x2d000UL -32768u)%32u==0u && (64u*2352u)%32u==0u &&
    (AHEAD_SLOTS*2352u)%32u==0u,"Each part owns whole cache lines");
# 196 "src/loader/toy_wire_ahead.inc"
static struct toy_wire_keep *toy_wire_keep(void) {
    return (void *)(toy_resume_data()+(64u*2352u));
}
# 209 "src/loader/toy_wire_ahead.inc"
#define toy_wire_phase() read_hw(UINT32_C(0xffd8000c),4u)


static struct kui_wire_stream *toy_wire_stream(void) {
    return (void *)(toy_resume_data()+(AHEAD_SLOTS*2352u));
}



static void toy_wire_serve(struct toy_wire_keep *k,struct kui_wire_stream *w) {

    const uint32_t tick=read_hw(0xffd8000cUL,4u);
    kui_wire_service(w);
    k->report.service_ticks+=tick-read_hw(0xffd8000cUL,4u);




}
static void toy_ahead_write(void *,uint32_t,const uint8_t *,uint32_t);
void kui_toy_wire_timer_callback(uint32_t event);
extern uint32_t kui_native_readahead_aux_visit(uint32_t,uint32_t,
    kui_retail_async_region_type *,uint32_t);


static void toy_wire_reset(
# 234 "src/loader/toy_wire_ahead.inc" 3 4
                          _Bool 
# 234 "src/loader/toy_wire_ahead.inc"
                               all) {
    struct toy_wire_keep *k=toy_wire_keep();



    memset(k,0,all?sizeof(*k):
# 239 "src/loader/toy_wire_ahead.inc" 3 4
                             __builtin_offsetof (
# 239 "src/loader/toy_wire_ahead.inc"
                             struct kui_toy_wire_report
# 239 "src/loader/toy_wire_ahead.inc" 3 4
                             , 
# 239 "src/loader/toy_wire_ahead.inc"
                             timers
# 239 "src/loader/toy_wire_ahead.inc" 3 4
                             )
# 239 "src/loader/toy_wire_ahead.inc"
                                                                        );



    k->report.magic=0x4b573638UL;


    k->seen_pause=0u;

}




static void toy_wire_halt(kui_retail_async_region_type *r,unsigned why) {
    struct toy_wire_keep *k=toy_wire_keep();
    if(!k->on)return;
    struct kui_wire_stream *w=toy_wire_stream();
    struct kui_sci_stream_state *stream=&r->shared.stream;
    if(!k->report.first_error && w->error) {k->report.first_error=w->error;k->report.first_detail=w->detail;}


    const uint32_t halt_tick=read_hw(0xffd8000cUL,4u);
    const 
# 262 "src/loader/toy_wire_ahead.inc" 3 4
         _Bool 
# 262 "src/loader/toy_wire_ahead.inc"
              stopped=kui_wire_stop(w);
    k->report.halt_ticks+=halt_tick-read_hw(0xffd8000cUL,4u);
    if(!stopped) {





        if(!k->report.first_error) {k->report.first_error=KUI_WIRE_E_HANDOFF;k->report.first_detail=0u;}
        r->shared.port.fault=
# 271 "src/loader/toy_wire_ahead.inc" 3 4
                            1
# 271 "src/loader/toy_wire_ahead.inc"
                                ;
        (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error=
# 272 "src/loader/toy_wire_ahead.inc" 3 4
               1
# 272 "src/loader/toy_wire_ahead.inc"
                   ;
    }
    stream->state=RA_LOST;
    stream->ready[0]=stream->ready[1]=0u;
    stream->kept=0u;
    stream->arrived=0u;
    k->on=0u;
    ++k->report.stops[why];
}





static inline int toy_wire_course(uint32_t now) {
    (void)now;
    return -1;
}
# 300 "src/loader/toy_wire_ahead.inc"
static void toy_wire_course_frame(uint32_t now) {
    const int piece=toy_wire_course(now);
    if(piece>=0)++toy_wire_keep()->report.course_frames[piece];
}



static void toy_wire_visit_time(struct toy_wire_keep *k,unsigned who,struct ra_clock entered) {
    if(!entered.valid)return;
    const struct ra_clock now=clock_read();
    const uint32_t spent=entered.counter-now.counter;
    ++k->report.visit_calls[who];
    k->report.visit_ticks[who]+=spent;




    if(spent>k->report.visit_longest[who])k->report.visit_longest[who]=spent;


    const int piece=toy_wire_course(now.counter);
    if(piece>=0)(who==KUI_TOY_WIRE_VISIT_GAME?k->report.course_game:k->report.course_interrupt)[piece]+=spent;




    if(piece>=0)k->report.course_pause[piece]+=k->report.n.wait_ticks-k->seen_pause;
    k->seen_pause=k->report.n.wait_ticks;

}
# 373 "src/loader/toy_wire_ahead.inc"
static void toy_wire_rewind(kui_retail_async_region_type *r,unsigned why) {
    struct toy_wire_keep *k=toy_wire_keep();
# 388 "src/loader/toy_wire_ahead.inc"
    toy_wire_halt(r,why);
    k->bad=0u;
    k->lost_count=0u;


    k->loose=k->mend_count=0u;
# 407 "src/loader/toy_wire_ahead.inc"
    if(why==KUI_TOY_WIRE_STOP_SECTOR && k->solid==(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).verified+1u &&
       (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).verified==(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).first && !(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error) {
        k->head_fad=k->head_fad<KUI_TOY_WIRE_SHUT_AFTER?k->head_fad+1u:0u;
        k->report.shut=((k->report.shut&~15UL)+16u)|k->head_fad;



        if(k->head_fad==KUI_TOY_WIRE_SHUT_AFTER)kui_native_readahead_aux_context.suite_source=0u;
        (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error=
# 415 "src/loader/toy_wire_ahead.inc" 3 4
               1
# 415 "src/loader/toy_wire_ahead.inc"
                   ;
    }

    k->solid=why==KUI_TOY_WIRE_STOP_SECTOR?(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).verified+1u:0u;
    if((*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error)return;
    const uint32_t end=(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).cursor.lba+(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).cursor.count;
    if(++k->stalls>TOY_WIRE_STALL_LIMIT || (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).verified>=end ||
       kui_retail_cursor_begin(&(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).cursor,(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).cursor.manifest,(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).verified,end-(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).verified,
           KUI_GAME_SECTOR_RAW,toy_ahead_write,
# 423 "src/loader/toy_wire_ahead.inc" 3 4
                                              ((void *)0)
# 423 "src/loader/toy_wire_ahead.inc"
                                                  )!=KUI_GAME_OK)(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error=
# 423 "src/loader/toy_wire_ahead.inc" 3 4
                                                                         1
# 423 "src/loader/toy_wire_ahead.inc"
                                                                             ;
}


static void toy_wire_note(struct toy_wire_keep *k,uint32_t part,const uint8_t *data,uint32_t bytes) {


    if(k->block_kind==KUI_WIRE_REBUILT) {
        const uint32_t first=(uint32_t)(data-k->block),at=k->block_rebuilt;
        if(at<first) {


            if(k->block_open)k->loose=1u;
        } else if(part+at-first>=TOY_WIRE_P_END || k->mend_count==TOY_WIRE_MENDS) {




            k->loose=1u;
        } else k->mend[k->mend_count++]=(uint16_t)(part+at-first);
    } else if(k->block_kind!=KUI_WIRE_CLEAN)k->loose=1u;

    if(!k->block_lost_count)return;
    const uint32_t from=(uint32_t)(data-k->block);
    for(uint32_t i=0u;i<k->block_lost_count;i++) {
        const uint32_t at=k->block_lost[i];
        if(at<from || at-from>=bytes)continue;
        if(k->lost_count<=32u)k->lost[k->lost_count]=(uint16_t)(part+at-from);
        ++k->lost_count;
    }
}






static 
# 460 "src/loader/toy_wire_ahead.inc" 3 4
      _Bool 
# 460 "src/loader/toy_wire_ahead.inc"
           toy_wire_head_holds(const struct toy_wire_keep *k,const uint8_t *raw) {
    const uint32_t next=kui_toy_msf_next(k->head[0]|(uint32_t)k->head[1]<<8|(uint32_t)k->head[2]<<16);
    return (raw[12]|(uint32_t)raw[13]<<8|(uint32_t)raw[14]<<16)==next && raw[15]==1u;
}


static 
# 466 "src/loader/toy_wire_ahead.inc" 3 4
      _Bool 
# 466 "src/loader/toy_wire_ahead.inc"
           toy_wire_mend_holds(const uint8_t *raw,uint32_t at) {
    if(at<12u)return raw[at]==(at-1u<10u?255u:0u);
    uint32_t word=at-12u,sum=0u;
    while(word>=86u)word-=86u;
    for(const uint8_t *p=raw+12u+word,*end=raw+TOY_WIRE_P_END;p<end;p+=86u)sum^=*p;
    return !sum;
}

static 
# 474 "src/loader/toy_wire_ahead.inc" 3 4
      _Bool 
# 474 "src/loader/toy_wire_ahead.inc"
           toy_wire_sector(struct toy_wire_keep *k,uint8_t *raw,uint32_t lba) {
    const uint32_t lost=k->lost_count;
    k->lost_count=0u;

    const uint32_t mends=k->mend_count;

    
# 480 "src/loader/toy_wire_ahead.inc" 3 4
   _Bool 
# 480 "src/loader/toy_wire_ahead.inc"
        light=!lost && !k->loose && !k->light_off && k->head_fad+1u==lba+150u;
    k->loose=k->mend_count=0u;
    if(light) {
        if(!toy_wire_head_holds(k,raw)) {
            ++k->report.check_bad;
            return 
# 485 "src/loader/toy_wire_ahead.inc" 3 4
                  0
# 485 "src/loader/toy_wire_ahead.inc"
                       ;
        }
        for(uint32_t i=0u;i<mends && light;i++)light=toy_wire_mend_holds(raw,k->mend[i]);
        if(!light)++k->report.mend_bad;
        else {

            if(!(++k->light_run%TOY_WIRE_SAMPLE) && !kui_sector_edc_valid_at(raw,lba+150u)) {
                ++k->report.light_bad;
                ++k->report.check_bad;
                k->light_off=1u;
                return 
# 495 "src/loader/toy_wire_ahead.inc" 3 4
                      0
# 495 "src/loader/toy_wire_ahead.inc"
                           ;
            }
            ++k->report.light;
            k->report.mends+=mends;

            k->block_open=0u;
            goto accepted;
        }
    }
    ++k->report.edc;

    if(lost) {
        if(lost>k->report.most_lost)k->report.most_lost=lost;
        if(lost>32u || !kui_mode1_fill_lost(raw,k->lost,lost,lba+150u)) {
            ++k->report.refused;
            return 
# 510 "src/loader/toy_wire_ahead.inc" 3 4
                  0
# 510 "src/loader/toy_wire_ahead.inc"
                       ;
        }
    }


    if(0 || raw[15]!=1u || !kui_sector_edc_valid_at(raw,lba+150u)) {
        ++k->report.check_bad;
        return 
# 517 "src/loader/toy_wire_ahead.inc" 3 4
              0
# 517 "src/loader/toy_wire_ahead.inc"
                   ;
    }
    if(lost) {
        ++k->report.filled;
        k->report.filled_bytes+=lost;
    }




accepted:
    k->head_fad=lba+150u;
    k->head[0]=raw[12];
    k->head[1]=raw[13];
    k->head[2]=raw[14];



    return 
# 535 "src/loader/toy_wire_ahead.inc" 3 4
          1
# 535 "src/loader/toy_wire_ahead.inc"
              ;
}

static 
# 538 "src/loader/toy_wire_ahead.inc" 3 4
      _Bool 
# 538 "src/loader/toy_wire_ahead.inc"
           toy_wire_room(void) {

    return (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).cursor.done<(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).cursor.count && (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).verified-(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).first<=AHEAD_SLOTS-2u;
}



static 
# 545 "src/loader/toy_wire_ahead.inc" 3 4
      _Bool 
# 545 "src/loader/toy_wire_ahead.inc"
           toy_wire_take_over(kui_retail_async_region_type *r) {
    struct kui_sci_stream_state *stream=&r->shared.stream;
    struct toy_wire_keep *k=toy_wire_keep();
    struct kui_wire_stream *w=toy_wire_stream();
# 559 "src/loader/toy_wire_ahead.inc"
    _Static_assert(
# 559 "src/loader/toy_wire_ahead.inc" 3 4
                  __builtin_offsetof (
# 559 "src/loader/toy_wire_ahead.inc"
                  kui_retail_async_region_type
# 559 "src/loader/toy_wire_ahead.inc" 3 4
                  , 
# 559 "src/loader/toy_wire_ahead.inc"
                  vector600
# 559 "src/loader/toy_wire_ahead.inc" 3 4
                  )
# 559 "src/loader/toy_wire_ahead.inc"
                                                                  +4u*12==
        0x530,"the region's three saved words");

    _Static_assert(0x534==0x530 +4u &&
        0x538==0x530 +8u &&
        13==12 +1u &&
        14==12 +2u,"the region's three saved words");
    kui_wire_route_hook(&k->report,r,kui_native_readahead_aux_context.config.ops->hook);
# 575 "src/loader/toy_wire_ahead.inc"
    if(!r->engine.hooked || r->engine.release.armed!=0x10u ||
       !kui_wire_start(w,&k->report.n,(uint8_t *)kui_native_readahead_aux_context.config.data+(0x2d000UL -32768u),
           toy_resume_data()+((((AHEAD_SLOTS*2352u)+(uint32_t)sizeof(struct kui_wire_stream)+16383u)&~16383UL)+512u),stream->sptr,

           (uint32_t)(uintptr_t)kui_toy_wire_timer_callback,
           r->vector600[14],
           r->vector600[13]

           ,&k->report.timers

           )) {



        if(!k->report.first_error && r->engine.hooked && r->engine.release.armed==0x10u) {
            k->report.first_error=w->error;
            k->report.first_detail=w->detail;
        }
        ++k->report.declined;
        return 
# 594 "src/loader/toy_wire_ahead.inc" 3 4
              0
# 594 "src/loader/toy_wire_ahead.inc"
                   ;
    }


    stream->state=RA_DMA;
    k->on=1u;
    k->report.timer_mode=w->mode;
# 612 "src/loader/toy_wire_ahead.inc"
    return 
# 612 "src/loader/toy_wire_ahead.inc" 3 4
          1
# 612 "src/loader/toy_wire_ahead.inc"
              ;
}



static void toy_wire_seek(kui_retail_async_region_type *r) {
    const struct kui_native_ra_low_ops *ops=kui_native_readahead_aux_context.config.ops;
    struct kui_sci_stream_state *stream=&r->shared.stream;
    struct toy_wire_keep *k=toy_wire_keep();

    if(r->engine.in_irq || ops->busy())return;
    const uint8_t saved_active=stream->toy_suite_active;
    const uint8_t saved_bounded=stream->token_bounded,saved_budget=stream->token_budget;
    stream->toy_suite_active&=(uint8_t)~(8u|16u);
    const struct ra_clock start=clock_read();
    
# 627 "src/loader/toy_wire_ahead.inc" 3 4
   _Bool 
# 627 "src/loader/toy_wire_ahead.inc"
        declined=
# 627 "src/loader/toy_wire_ahead.inc" 3 4
                 0
# 627 "src/loader/toy_wire_ahead.inc"
                      ;
    for(unsigned step=0u;step<TOY_WIRE_SEEK_STEPS && toy_wire_room() && !(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error;step++) {
        const uint32_t block=(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).cursor.block;
        if(!declined && stream->state==RA_PAUSED && stream->position==block &&
           (!k->solid || (int32_t)((*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).verified-k->solid)>=0)) {
            if(toy_wire_take_over(r))break;
            declined=
# 633 "src/loader/toy_wire_ahead.inc" 3 4
                    1
# 633 "src/loader/toy_wire_ahead.inc"
                        ;
        }
        if(step && (!start.valid || !toy_refill_time_left(start)))break;


        enum kui_sci_stream_result result=KUI_SCI_STREAM_OK;
        const uint8_t *data=ops->take(block,&result);
        if(!data && result==KUI_SCI_STREAM_PENDING) {
            stream->token_bounded=1u;
            stream->token_budget=64u;
            result=ops->fetch(block,AHEAD_TOKEN_LIMIT,
# 643 "src/loader/toy_wire_ahead.inc" 3 4
                                                     1
# 643 "src/loader/toy_wire_ahead.inc"
                                                         );
            if(result==KUI_SCI_STREAM_PENDING)continue;
            if(result==KUI_SCI_STREAM_OK)data=ops->take(block,&result);
        }
        if(!data) {


            if(result==KUI_SCI_STREAM_RESET || ++k->stalls>TOY_WIRE_STALL_LIMIT)(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error=
# 650 "src/loader/toy_wire_ahead.inc" 3 4
                                                                                       1
# 650 "src/loader/toy_wire_ahead.inc"
                                                                                           ;
            break;
        }
        k->block_lost_count=0u;



        k->block_kind=KUI_WIRE_LOOSE;

        const uint32_t verified=(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).verified;
        if(ops->feed(&(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).cursor,data)!=KUI_GAME_OK)(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error=
# 660 "src/loader/toy_wire_ahead.inc" 3 4
                                                         1
# 660 "src/loader/toy_wire_ahead.inc"
                                                             ;
        ++k->report.seek_blocks;
        if(k->bad) {

            toy_wire_rewind(r,KUI_TOY_WIRE_STOP_SECTOR);
            break;
        }
        if((*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).verified!=verified)k->stalls=0u;
    }
    stream->toy_suite_active=saved_active;
    stream->token_bounded=saved_bounded;
    stream->token_budget=saved_budget;
}



static 
# 676 "src/loader/toy_wire_ahead.inc" 3 4
      _Bool 
# 676 "src/loader/toy_wire_ahead.inc"
           toy_wire_drain(kui_retail_async_region_type *r,uint32_t ticks) {
    struct kui_wire_stream *w=toy_wire_stream();
    struct toy_wire_keep *k=toy_wire_keep();
    const struct ra_clock start=clock_read();
    
# 680 "src/loader/toy_wire_ahead.inc" 3 4
   _Bool 
# 680 "src/loader/toy_wire_ahead.inc"
        more=
# 680 "src/loader/toy_wire_ahead.inc" 3 4
             0
# 680 "src/loader/toy_wire_ahead.inc"
                  ;
    for(unsigned blocks=0u;;blocks++) {


        toy_wire_serve(k,w);
        if(w->state==KUI_WIRE_FAULT) {
            toy_wire_rewind(r,KUI_TOY_WIRE_STOP_FAULT);
            return 
# 687 "src/loader/toy_wire_ahead.inc" 3 4
                  0
# 687 "src/loader/toy_wire_ahead.inc"
                       ;
        }
        if(!toy_wire_room())break;
        if(blocks) {
            if(!start.valid) {
                if(blocks>=4u) {more=
# 692 "src/loader/toy_wire_ahead.inc" 3 4
                                    1
# 692 "src/loader/toy_wire_ahead.inc"
                                        ;break;}
            } else if(start.counter-clock_read().counter>=ticks) {more=
# 693 "src/loader/toy_wire_ahead.inc" 3 4
                                                                      1
# 693 "src/loader/toy_wire_ahead.inc"
                                                                          ;break;}
        }
        struct kui_wire_block block;


        const uint32_t parse_tick=read_hw(0xffd8000cUL,4u);

        const enum kui_wire_parse parse=kui_wire_next(w,&block);

        const uint32_t feed_tick=read_hw(0xffd8000cUL,4u);
        k->report.parse_ticks+=parse_tick-feed_tick;

        if(parse==KUI_WIRE_NEED)break;
        if(parse!=KUI_WIRE_BLOCK) {
            toy_wire_rewind(r,KUI_TOY_WIRE_STOP_FRAME);
            return 
# 708 "src/loader/toy_wire_ahead.inc" 3 4
                  0
# 708 "src/loader/toy_wire_ahead.inc"
                       ;
        }
        const uint32_t next=(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).cursor.block+1u,verified=(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).verified;
        k->block=block.data;
        k->block_lost=block.lost;
        k->block_lost_count=block.lost_count;

        k->block_kind=block.kind;
        k->block_rebuilt=block.rebuilt_at;
        k->block_open=block.kind==KUI_WIRE_REBUILT;

        const enum kui_game_result fed=kui_native_readahead_aux_context.config.ops->feed(&(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).cursor,block.data);

        k->report.feed_ticks+=feed_tick-read_hw(0xffd8000cUL,4u);

        k->block_lost_count=0u;
        if(k->bad) {
            toy_wire_rewind(r,KUI_TOY_WIRE_STOP_SECTOR);
            return 
# 726 "src/loader/toy_wire_ahead.inc" 3 4
                  0
# 726 "src/loader/toy_wire_ahead.inc"
                       ;
        }
        if(fed!=KUI_GAME_OK || (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error) {
            (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error=
# 729 "src/loader/toy_wire_ahead.inc" 3 4
                   1
# 729 "src/loader/toy_wire_ahead.inc"
                       ;
            return 
# 730 "src/loader/toy_wire_ahead.inc" 3 4
                  0
# 730 "src/loader/toy_wire_ahead.inc"
                       ;
        }
        if((*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).verified!=verified)k->stalls=0u;
        if((*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).cursor.done==(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).cursor.count) {
            toy_wire_halt(r,KUI_TOY_WIRE_STOP_CLOSE);
            return 
# 735 "src/loader/toy_wire_ahead.inc" 3 4
                  0
# 735 "src/loader/toy_wire_ahead.inc"
                       ;
        }
        if((*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).cursor.block!=next) {
            toy_wire_halt(r,KUI_TOY_WIRE_STOP_JUMP);
            return 
# 739 "src/loader/toy_wire_ahead.inc" 3 4
                  0
# 739 "src/loader/toy_wire_ahead.inc"
                       ;
        }
    }

    toy_wire_serve(k,w);
    return more;
}
# 779 "src/loader/toy_wire_ahead.inc"
static void toy_wire_timer_visit(void) {
    struct toy_wire_keep *k=toy_wire_keep();
    if(!k->on)return;
    const struct ra_clock entered=clock_read();
    kui_wire_timer(toy_wire_stream());
    toy_wire_visit_time(k,KUI_TOY_WIRE_VISIT_TIMER,entered);
}
# 806 "src/loader/toy_wire_ahead.inc"
enum { TOY_WIRE_UPDATE_TICKS=3125u };
# 815 "src/loader/toy_wire_ahead.inc"
static 
# 815 "src/loader/toy_wire_ahead.inc" 3 4
      _Bool 
# 815 "src/loader/toy_wire_ahead.inc"
           toy_wire_foreground_due(
# 815 "src/loader/toy_wire_ahead.inc" 3 4
                                   _Bool 
# 815 "src/loader/toy_wire_ahead.inc"
                                        idle) {
    struct toy_wire_keep *k=toy_wire_keep();
    struct kui_toy_wire_report *w=&k->report;
    ++*(idle?&w->idles:&w->updates);

    if((*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).variant==0u)return 
# 820 "src/loader/toy_wire_ahead.inc" 3 4
                           0
# 820 "src/loader/toy_wire_ahead.inc"
                                ;
    if((toy_wire_room() && (k->on==0u || toy_wire_stream()->state==KUI_WIRE_FULL)) ||
       (k->on!=0u && kui_wire_overdue(toy_wire_stream()))) {
        ++*(idle?&w->idle_work:&w->update_work);
        return 
# 824 "src/loader/toy_wire_ahead.inc" 3 4
              1
# 824 "src/loader/toy_wire_ahead.inc"
                  ;
    }
    const uint32_t tick=read_hw(0xffd8000cUL,4u);
    if(!(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error && k->clock_good && k->update_tick-tick<TOY_WIRE_UPDATE_TICKS)return 
# 827 "src/loader/toy_wire_ahead.inc" 3 4
                                                                                    0
# 827 "src/loader/toy_wire_ahead.inc"
                                                                                         ;
    k->update_tick=tick;
    ++*(idle?&w->idle_due:&w->update_due);
    return 
# 830 "src/loader/toy_wire_ahead.inc" 3 4
          1
# 830 "src/loader/toy_wire_ahead.inc"
              ;
}
static 
# 832 "src/loader/toy_wire_ahead.inc" 3 4
      _Bool 
# 832 "src/loader/toy_wire_ahead.inc"
           toy_wire_update_due(void) {return toy_wire_foreground_due(
# 832 "src/loader/toy_wire_ahead.inc" 3 4
                                                                     0
# 832 "src/loader/toy_wire_ahead.inc"
                                                                          );}
static 
# 833 "src/loader/toy_wire_ahead.inc" 3 4
      _Bool 
# 833 "src/loader/toy_wire_ahead.inc"
           toy_wire_idle_due(void) {return toy_wire_foreground_due(
# 833 "src/loader/toy_wire_ahead.inc" 3 4
                                                                   1
# 833 "src/loader/toy_wire_ahead.inc"
                                                                       );}






enum { TOY_PLAYER_OUT=0xacu, TOY_PLAYER_SKIP=0x90u };
#define TOY_PLAYER_LAG UINT32_C(0x8c1138c4)
static uint32_t toy_chunk_word(uint32_t address);

static 
# 844 "src/loader/toy_wire_ahead.inc" 3 4
      _Bool 
# 844 "src/loader/toy_wire_ahead.inc"
           toy_chunk_ram(uint32_t address,uint32_t bytes);

static void toy_wire_update_seen(uint32_t ctx,uint32_t entered) {
    struct toy_wire_keep *k=toy_wire_keep();
    struct kui_toy_wire_report *w=&k->report;
    const struct ra_clock now=clock_read();
    if(!now.valid || !toy_present.start_valid)return;
    const unsigned movie=toy_present.trace==&kui_native_readahead_aux_context.present[1];
    struct kui_toy_wire_player *p=&w->player[movie];
    const uint32_t spent=entered-now.counter;
    const uint32_t out=toy_chunk_word(ctx+TOY_PLAYER_OUT),skip=toy_chunk_word(ctx+TOY_PLAYER_SKIP);
    const uint32_t interrupt=w->visit_ticks[KUI_TOY_WIRE_VISIT_SCI]+w->visit_ticks[KUI_TOY_WIRE_VISIT_TIMER];
    if(k->seen_start==toy_present.start_tick) {


        if(movie && skip!=k->seen_skip && !w->skip_first)w->skip_first=toy_chunk_word(ctx+0x1c0u)+1u;

        if(out!=k->seen_out) {
            ++p->out;
            p->out_ticks+=spent;
            p->out_cycle+=k->seen_tick-now.counter;
            p->out_interrupt+=interrupt-k->seen_interrupt;
        } else if(skip!=k->seen_skip) {
            ++p->skip;
            p->skip_ticks+=spent;
        }
    }



    const 
# 874 "src/loader/toy_wire_ahead.inc" 3 4
         _Bool 
# 874 "src/loader/toy_wire_ahead.inc"
              frame=k->seen_start==toy_present.start_tick && (out!=k->seen_out || skip!=k->seen_skip);

    k->seen_start=toy_present.start_tick;
    k->seen_out=out;
    k->seen_skip=skip;
    k->seen_interrupt=interrupt;
    k->seen_tick=now.counter;

    const int piece=toy_wire_course(now.counter);

    if(piece<0 || !frame)return;







    const uint32_t stream=toy_chunk_word(ctx+8u);
    if(!toy_chunk_ram(stream,20u))return;
    const uint32_t channel=toy_chunk_word(stream+4u);
    if(!toy_chunk_ram(channel,72u))return;
    const uint32_t avi=toy_chunk_word(channel+68u);
    if(!toy_chunk_ram(avi,108u))return;
    const uint32_t capacity=toy_chunk_word(avi+0x14u);
    const uint32_t used=toy_chunk_word(avi+0x68u)-toy_chunk_word(avi+0x64u);
    if(!capacity || capacity>0x400000UL || used>capacity)return;
    w->buffer_capacity=capacity;
    if(capacity-used>w->course_free[piece])w->course_free[piece]=capacity-used;

}
# 963 "src/loader/toy_wire_ahead.inc"
enum { TOY_WIRE_STAY_TICKS=195312u };
static 
# 964 "src/loader/toy_wire_ahead.inc" 3 4
      _Bool 
# 964 "src/loader/toy_wire_ahead.inc"
           toy_wire_stay(uint32_t token) {
    struct toy_wire_keep *k=toy_wire_keep();
    const struct ra_clock now=clock_read();
    if(!now.valid)return 
# 967 "src/loader/toy_wire_ahead.inc" 3 4
                        0
# 967 "src/loader/toy_wire_ahead.inc"
                             ;
    if(k->stay_token!=token) {
        k->stay_token=token;
        ++k->report.stays;
    } else if(k->stay_verified==(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).verified)return k->stay_tick-now.counter<TOY_WIRE_STAY_TICKS;


    k->stay_verified=(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).verified;
    k->stay_tick=now.counter;
    return 
# 976 "src/loader/toy_wire_ahead.inc" 3 4
          1
# 976 "src/loader/toy_wire_ahead.inc"
              ;
}
# 1048 "src/loader/toy_wire_ahead.inc"
static 
# 1048 "src/loader/toy_wire_ahead.inc" 3 4
      _Bool 
# 1048 "src/loader/toy_wire_ahead.inc"
           toy_ahead_clear(kui_retail_async_region_type *r);
enum { TOY_WIRE_STAND_TICKS=390625u };
static void toy_wire_stand(kui_retail_async_region_type *r) {
    struct toy_wire_keep *k=toy_wire_keep();
    const struct kui_retail_gd *s=&r->shared.service;




    const uint32_t mark=k->report.n.fulls+(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).first;
    if(k->on || !(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).variant)k->stand_stop=0u;
    if(!k->stand_stop) {
        if(!k->on || !(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).variant || toy_wire_stream()->state!=KUI_WIRE_FULL) {
            k->stand_mark=mark;
            return;
        }
        const struct ra_clock now=clock_read();
        if(!now.valid)return;
        if(k->stand_mark!=mark) {
            k->stand_mark=mark;
            k->stand_tick=now.counter;
            return;
        }
        if(k->stand_tick-now.counter<TOY_WIRE_STAND_TICKS)return;
    }



    if(r->engine.active || s->executing || s->pending || r->shared.port.fault)return;
    const uint8_t variant=(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).variant;
    if(!k->stand_stop)++k->report.stands;
    k->stand_stop=1u;
    if(toy_ahead_clear(r)) {
        (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).variant=variant;
        k->stand_stop=0u;
    }
}


static void toy_ahead_pump(kui_retail_async_region_type *r,
# 1087 "src/loader/toy_wire_ahead.inc" 3 4
                                                          _Bool 
# 1087 "src/loader/toy_wire_ahead.inc"
                                                               demand) {
    struct kui_sci_stream_state *stream=&r->shared.stream;
    struct toy_wire_keep *k=toy_wire_keep();
    const uint32_t verified=(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).verified;
    const 
# 1091 "src/loader/toy_wire_ahead.inc" 3 4
         _Bool 
# 1091 "src/loader/toy_wire_ahead.inc"
              interrupt=r->engine.in_irq==1u;
    uint32_t *trace=kui_native_readahead_aux_context.diagnostics.stage_result[KUI_NATIVE_RA_STAGE_NONE];
    ++trace[r->engine.in_irq?5u:4u];

    const struct ra_clock entered=clock_read();

    if(k->on) {



        struct kui_wire_stream *w=toy_wire_stream();


        const struct kui_retail_gd *s=&r->shared.service;
        const uint32_t have=(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).verified-(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).first;



        const uint32_t owed=demand?s->count-r->engine.cursor.done:0u;
        const 
# 1110 "src/loader/toy_wire_ahead.inc" 3 4
             _Bool 
# 1110 "src/loader/toy_wire_ahead.inc"
                  waiting=owed>have;
        w->want=waiting?w->tail+(owed-have)*(2352u +2352u/16u):0u;




        if(!w->want && waiting)w->want=1u;

        if(!interrupt)kui_native_readahead_aux_context.config.ops->hook();
# 1127 "src/loader/toy_wire_ahead.inc"
        if(toy_wire_drain(r,interrupt && !waiting?TOY_WIRE_TICKS_INTERRUPT:TOY_WIRE_TICKS_FOREGROUND) &&
           k->on)++k->report.budget_ends;
# 1138 "src/loader/toy_wire_ahead.inc"
    }



    toy_wire_stand(r);


    if(!k->on && !(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error && toy_wire_room()) {
        const uint32_t seek_tick=read_hw(0xffd8000cUL,4u);
        toy_wire_seek(r);
        k->report.seek_ticks+=seek_tick-read_hw(0xffd8000cUL,4u);
    }



    kui_native_readahead_aux_context.stats.producer_blocks+=(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).verified-verified;
    (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).receiving=k->on || kui_native_readahead_aux_context.config.ops->busy() || stream->state>RA_PAUSED;
    if(!(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).receiving)(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).receive_token=0u;

    toy_wire_visit_time(k,r->engine.in_irq?KUI_TOY_WIRE_VISIT_SCI:KUI_TOY_WIRE_VISIT_GAME,entered);



    if(!r->engine.in_irq) {
        k->update_tick=entered.counter;
        k->clock_good=entered.valid;
    }

}



void kui_toy_wire_timer_callback(uint32_t event) {
    (void)event;
    if(kui_native_readahead_aux_context.initialized)
        (void)kui_native_readahead_aux_visit(KUI_NATIVE_RA_WIRE_TIMER,0u,kui_native_readahead_aux_context.config.region,0u);
}
# 82 "src/loader/toy_movie_ahead.inc" 2
# 96 "src/loader/toy_movie_ahead.inc"
extern void kui_wire_copy(uint8_t *out,const uint8_t *in,uint32_t bytes);

static void toy_wire_copy(uint8_t *out,const uint8_t *in,uint32_t bytes) {
    if(((uintptr_t)out|(uintptr_t)in|bytes)&3u)memcpy(out,in,bytes);
    else kui_wire_copy(out,in,bytes);
}


static void toy_ahead_write(void *unused,uint32_t offset,const uint8_t *data,uint32_t bytes) {





    (void)unused;
    const struct kui_retail_cursor *cursor=&(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).cursor;
    if((*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error)return;


    struct toy_wire_keep *k=toy_wire_keep();
    if(k->bad)return;

    const uint32_t lba=cursor->lba+cursor->done;
    const uint32_t part=cursor->offset;
    if(lba!=(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).verified || lba-(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).first>=AHEAD_SLOTS ||
       offset!=cursor->done*2352u +part || !bytes || bytes>2352u -part) {
        (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error=
# 122 "src/loader/toy_movie_ahead.inc" 3 4
               1
# 122 "src/loader/toy_movie_ahead.inc"
                   ;



        return;
    }
    uint8_t *raw=toy_ahead_sector(lba);

    toy_wire_copy(raw+part,data,bytes);




    toy_wire_note(k,part,data,bytes);
    if(k->lost_count>32u) {

        if(k->lost_count>k->report.most_lost)k->report.most_lost=k->lost_count;
        ++k->report.refused;
        k->lost_count=0u;
        k->bad=1u;
        return;
    }
    if(part+bytes!=2352u)return;


    const uint32_t check_tick=read_hw(0xffd8000cUL,4u);

    const 
# 149 "src/loader/toy_movie_ahead.inc" 3 4
         _Bool 
# 149 "src/loader/toy_movie_ahead.inc"
              good=toy_wire_sector(k,raw,lba);

    k->report.check_ticks+=check_tick-read_hw(0xffd8000cUL,4u);

    if(good)++(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).verified;
    else k->bad=1u;
# 164 "src/loader/toy_movie_ahead.inc"
}
# 176 "src/loader/toy_movie_ahead.inc"
static 
# 176 "src/loader/toy_movie_ahead.inc" 3 4
      _Bool 
# 176 "src/loader/toy_movie_ahead.inc"
           toy_ahead_clear(kui_retail_async_region_type *r) {



    toy_wire_halt(r,KUI_TOY_WIRE_STOP_CLOSE);

    if((*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).receiving) {
        if(r->engine.in_irq)return 
# 183 "src/loader/toy_movie_ahead.inc" 3 4
                                  0
# 183 "src/loader/toy_movie_ahead.inc"
                                       ;
        if(kui_native_readahead_aux_context.config.ops->stop()!=KUI_SCI_STREAM_OK || kui_native_readahead_aux_context.config.ops->busy())return 
# 184 "src/loader/toy_movie_ahead.inc" 3 4
                                                                                 0
# 184 "src/loader/toy_movie_ahead.inc"
                                                                                      ;
        if(!r->engine.active)kui_native_readahead_aux_context.config.ops->unhook();
    }
    (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).variant=0u;
    (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).receiving=
# 188 "src/loader/toy_movie_ahead.inc" 3 4
               0
# 188 "src/loader/toy_movie_ahead.inc"
                    ;
    (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).receive_token=0u;
    return 
# 190 "src/loader/toy_movie_ahead.inc" 3 4
          1
# 190 "src/loader/toy_movie_ahead.inc"
              ;
}

static 
# 193 "src/loader/toy_movie_ahead.inc" 3 4
      _Bool 
# 193 "src/loader/toy_movie_ahead.inc"
           toy_ahead_begin(const struct kui_retail_async *e,unsigned variant) {



    const uint32_t end=e->manifest->slots[e->cursor.track].track.end_lba;
    if(e->cursor.done || e->cursor.offset || !e->cursor.write ||






       kui_retail_cursor_begin(&(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).cursor,e->manifest,e->cursor.lba,end-e->cursor.lba,
           KUI_GAME_SECTOR_RAW,toy_ahead_write,



           
# 210 "src/loader/toy_movie_ahead.inc" 3 4
          ((void *)0)

           
# 212 "src/loader/toy_movie_ahead.inc"
          )!=KUI_GAME_OK)return 
# 212 "src/loader/toy_movie_ahead.inc" 3 4
                                0
# 212 "src/loader/toy_movie_ahead.inc"
                                     ;

    struct toy_wire_keep *k=toy_wire_keep();
    k->bad=k->stalls=k->solid=k->lost_count=k->block_lost_count=0u;

    k->loose=k->mend_count=0u;



    k->wait_token=0u;
# 232 "src/loader/toy_movie_ahead.inc"
    (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).variant=(uint8_t)(variant?variant:AHEAD_OTHER);



    (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).first=(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).verified=e->cursor.lba;
    (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).head=0u;
    (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error=
# 238 "src/loader/toy_movie_ahead.inc" 3 4
           0
# 238 "src/loader/toy_movie_ahead.inc"
                ;

    (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).retry=0u;

    return 
# 242 "src/loader/toy_movie_ahead.inc" 3 4
          1
# 242 "src/loader/toy_movie_ahead.inc"
              ;
}
# 438 "src/loader/toy_movie_ahead.inc"
static 
# 438 "src/loader/toy_movie_ahead.inc" 3 4
      _Bool 
# 438 "src/loader/toy_movie_ahead.inc"
           toy_ahead_publish(kui_retail_async_region_type *r) {
    struct kui_retail_async *e=&r->engine;
    const struct kui_retail_gd *s=&r->shared.service;
    struct kui_toy_wire_report *w=&toy_wire_keep()->report;
    const 
# 442 "src/loader/toy_movie_ahead.inc" 3 4
         _Bool 
# 442 "src/loader/toy_movie_ahead.inc"
              large=s->count>AHEAD_REQUEST_MAX;
    const uint32_t had=e->cursor.done,have=(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).verified-(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).first;
    uint32_t give=s->count-had;
    if(give>have) {
        if(!large)return 
# 446 "src/loader/toy_movie_ahead.inc" 3 4
                        0
# 446 "src/loader/toy_movie_ahead.inc"
                             ;
        give=have;
    }
    if(large && give>AHEAD_SLICE)give=AHEAD_SLICE;
    if(!give)return 
# 450 "src/loader/toy_movie_ahead.inc" 3 4
                   0
# 450 "src/loader/toy_movie_ahead.inc"
                        ;

    const uint32_t publish_tick=read_hw(0xffd8000cUL,4u);

    for(uint32_t i=0u;i<give && !e->failed;i++)
        e->cursor.write(e->cursor.context,(had+i)*2048u,
            toy_ahead_sector((*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).first+i)+16u,2048u);

    w->publish_ticks+=publish_tick-read_hw(0xffd8000cUL,4u);

    if(!e->failed) {
        (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).first+=give;
        (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).head+=give;
        if((*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).head>=AHEAD_SLOTS)(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).head-=AHEAD_SLOTS;
        e->cursor.done=had+give;
        if((*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).variant==AHEAD_OTHER)w->other_sectors+=give;
        else kui_native_readahead_aux_context.diagnostics.stage_result[KUI_NATIVE_RA_STAGE_NONE][((*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).variant-1u)/2u]+=give;

        if(e->cursor.done<s->count)return 
# 468 "src/loader/toy_movie_ahead.inc" 3 4
                                         0
# 468 "src/loader/toy_movie_ahead.inc"
                                              ;
        e->since=e->target;
        ++kui_native_readahead_aux_context.stats.hit_requests;
        if(large) {
            ++w->large_requests;
            w->large_sectors+=s->count;
        }
    }
    e->active=0u;
    return 
# 477 "src/loader/toy_movie_ahead.inc" 3 4
          1
# 477 "src/loader/toy_movie_ahead.inc"
              ;
}
# 487 "src/loader/toy_movie_ahead.inc"
static void toy_ahead_restart(kui_retail_async_region_type *r) {
    struct kui_retail_async *e=&r->engine;
    const struct kui_retail_gd *s=&r->shared.service;
    const kui_retail_cursor_write write=e->cursor.write;
    void *const context=e->cursor.context;
    ++toy_wire_keep()->report.large_returned;
    if(kui_retail_cursor_begin(&e->cursor,e->manifest,s->lba,s->count,
           KUI_GAME_SECTOR_MODE1,write,context)!=KUI_GAME_OK) {
        e->failed=KUI_GD_ERROR_IO;
        e->active=0u;
    }
}
# 535 "src/loader/toy_movie_ahead.inc"
static 
# 535 "src/loader/toy_movie_ahead.inc" 3 4
      _Bool 
# 535 "src/loader/toy_movie_ahead.inc"
           toy_ahead_fallback(kui_retail_async_region_type *r) {
    struct kui_retail_async *e=&r->engine;



    const 
# 540 "src/loader/toy_movie_ahead.inc" 3 4
         _Bool 
# 540 "src/loader/toy_movie_ahead.inc"
              begun=(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).variant && e->active && e->cursor.done &&
        r->shared.service.lba+e->cursor.done==(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).first;
    if(toy_ahead_clear(r)) {
        if(begun)toy_ahead_restart(r);
        return 
# 544 "src/loader/toy_movie_ahead.inc" 3 4
              0
# 544 "src/loader/toy_movie_ahead.inc"
                   ;
    }



    if(e->in_irq) {
        if(kui_native_readahead_aux_context.config.ops->busy())(void)kui_native_readahead_aux_context.config.ops->poll(
# 550 "src/loader/toy_movie_ahead.inc" 3 4
                                                        1
# 550 "src/loader/toy_movie_ahead.inc"
                                                            );
    } else if(e->active) {
# 560 "src/loader/toy_movie_ahead.inc"
        if(!kui_native_readahead_aux_context.config.ops->busy()) {
            (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).variant=0u;
            (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).receiving=
# 562 "src/loader/toy_movie_ahead.inc" 3 4
                       0
# 562 "src/loader/toy_movie_ahead.inc"
                            ;
            (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).receive_token=0u;

            if(begun)toy_ahead_restart(r);

            return 
# 567 "src/loader/toy_movie_ahead.inc" 3 4
                  0
# 567 "src/loader/toy_movie_ahead.inc"
                       ;
        }



        e->failed=KUI_GD_ERROR_IO;
        e->active=0u;
    }
    return 
# 575 "src/loader/toy_movie_ahead.inc" 3 4
          1
# 575 "src/loader/toy_movie_ahead.inc"
              ;
}
# 586 "src/loader/toy_movie_ahead.inc"
static 
# 586 "src/loader/toy_movie_ahead.inc" 3 4
      _Bool 
# 586 "src/loader/toy_movie_ahead.inc"
           toy_ahead_plain(const kui_retail_async_region_type *r) {
    const struct kui_retail_async *e=&r->engine;
    const struct kui_retail_gd *s=&r->shared.service;
    return (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).variant && !e->active &&
        e->native_loan_state==KUI_VMU_NATIVE_ASYNC_LOAN_IDLE &&
        r->shared.stream.state!=RA_RESUME &&

        !(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error && s->status==KUI_GD_COMPLETED &&



        (!s->command || s->command==KUI_GD_PIOREAD || s->command==KUI_GD_DMAREAD) &&
        e->opened && !r->shared.port.fault && r->shared.port.acquired;
}
# 616 "src/loader/toy_movie_ahead.inc"
static 
# 616 "src/loader/toy_movie_ahead.inc" 3 4
      _Bool 
# 616 "src/loader/toy_movie_ahead.inc"
           toy_ahead_foreign(const struct kui_retail_gd *s) {
    static const uint32_t asks[2]={
        1UL<<KUI_RETAIL_GD_GETTOC|1UL<<KUI_GD_GETTOC2|1UL<<KUI_GD_NOP|
            1UL<<KUI_RETAIL_GD_REQ_MODE,
        1UL<<(KUI_RETAIL_GD_GETSCD-32u)|1UL<<(KUI_RETAIL_GD_REQ_STAT-32u)|
            1UL<<(KUI_RETAIL_GD_GET_VERS-32u)};
    struct toy_wire_keep *k=toy_wire_keep();
    const uint32_t command=s->command;
    if(command>=64u)return 
# 624 "src/loader/toy_movie_ahead.inc" 3 4
                          1
# 624 "src/loader/toy_movie_ahead.inc"
                              ;
    const uint32_t bit=1UL<<(command&31u);
    k->report.command_seen[command>>5]|=bit;
    if(!(asks[command>>5]&bit))return 
# 627 "src/loader/toy_movie_ahead.inc" 3 4
                                     1
# 627 "src/loader/toy_movie_ahead.inc"
                                         ;
    if(k->query_token!=s->token) {
        k->query_token=s->token;
        ++k->report.queries;
    }
    return 
# 632 "src/loader/toy_movie_ahead.inc" 3 4
          0
# 632 "src/loader/toy_movie_ahead.inc"
               ;
}


static 
# 636 "src/loader/toy_movie_ahead.inc" 3 4
      _Bool 
# 636 "src/loader/toy_movie_ahead.inc"
           toy_movie_ahead(kui_retail_async_region_type *r,unsigned variant,
# 636 "src/loader/toy_movie_ahead.inc" 3 4
                                                                            _Bool 
# 636 "src/loader/toy_movie_ahead.inc"
                                                                                 selected,
    uint32_t wait) {
    struct kui_retail_async *e=&r->engine;
    const struct kui_retail_gd *s=&r->shared.service;
    const 
# 640 "src/loader/toy_movie_ahead.inc" 3 4
         _Bool 
# 640 "src/loader/toy_movie_ahead.inc"
              demand=e->active && s->pending;
    if(demand && e->failed)return toy_ahead_fallback(r);
    if((*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).variant && !demand && r->shared.stream.state==RA_RESUME &&
       (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).receive_token!=e->token)(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error=
# 643 "src/loader/toy_movie_ahead.inc" 3 4
                                        1
# 643 "src/loader/toy_movie_ahead.inc"
                                            ;




    const uint32_t had=demand?e->cursor.done:0u;
    const uint32_t at=s->lba+had,left=s->count-had;
    const 
# 650 "src/loader/toy_movie_ahead.inc" 3 4
         _Bool 
# 650 "src/loader/toy_movie_ahead.inc"
              warm=(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).variant && at==(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).first && left<=(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).verified-(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).first;







    const 
# 658 "src/loader/toy_movie_ahead.inc" 3 4
         _Bool 
# 658 "src/loader/toy_movie_ahead.inc"
              kick=r->shared.stream.toy_suite_kick && e->release.armed;






    selected=selected && s->token && !s->executing &&
        s->completed_bytes<=had*2048u &&
        e->cursor.manifest==e->manifest && e->cursor.lba==s->lba && e->cursor.count==s->count &&
        (!had || (left && s->count>AHEAD_REQUEST_MAX && (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).variant && at==(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).first)) &&
        !e->cursor.offset && e->cursor.write &&
# 679 "src/loader/toy_movie_ahead.inc"
        (!wait || kick || warm ||

         ((*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).variant && at==(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).first && !(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error && toy_wire_stay(s->token)))
# 696 "src/loader/toy_movie_ahead.inc"
        ;
# 715 "src/loader/toy_movie_ahead.inc"
    const 
# 715 "src/loader/toy_movie_ahead.inc" 3 4
         _Bool 
# 715 "src/loader/toy_movie_ahead.inc"
              idle=!demand && !s->pending && s->status!=KUI_GD_COMPLETED;



    const 
# 719 "src/loader/toy_movie_ahead.inc" 3 4
         _Bool 
# 719 "src/loader/toy_movie_ahead.inc"
              beyond=left>(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).cursor.lba+(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).cursor.count-(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).first;



    const 
# 723 "src/loader/toy_movie_ahead.inc" 3 4
         _Bool 
# 723 "src/loader/toy_movie_ahead.inc"
              foreign=(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).variant && s->command && s->command!=KUI_GD_PIOREAD &&
        s->command!=KUI_GD_DMAREAD && toy_ahead_foreign(s);
    if((*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).variant && ((*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error || idle || foreign ||




       (demand && (!selected || at!=(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).first || beyond)))) {






        if(demand)(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).failed_token=s->token;
# 746 "src/loader/toy_movie_ahead.inc"
        const unsigned why=
            (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error?KUI_TOY_WIRE_DROP_ERROR:idle?KUI_TOY_WIRE_DROP_IDLE:

            foreign?KUI_TOY_WIRE_DROP_COMMAND:




            wait && !kick && !warm && !beyond?KUI_TOY_WIRE_DROP_WAITING:
            KUI_TOY_WIRE_DROP_OTHER;







        if(toy_ahead_fallback(r))return 
# 763 "src/loader/toy_movie_ahead.inc" 3 4
                                       1
# 763 "src/loader/toy_movie_ahead.inc"
                                           ;
        ++toy_wire_keep()->report.drops[why];
    }
# 785 "src/loader/toy_movie_ahead.inc"
    if(!e->opened || r->shared.port.fault || !r->shared.port.acquired) {
        return toy_ahead_fallback(r);
    }
    if(!(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).variant) {
        if(!selected || !demand || s->token==(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).failed_token ||
           (kui_native_readahead_aux_context.resume.token==s->token && kui_native_readahead_aux_context.resume.state!=TOY_RESUME_IDLE))return 
# 790 "src/loader/toy_movie_ahead.inc" 3 4
                                                                               0
# 790 "src/loader/toy_movie_ahead.inc"
                                                                                    ;
# 801 "src/loader/toy_movie_ahead.inc"
        if(s->lba!=s->position_lba+1u || !e->release.armed || r->shared.stream.state>RA_RESUME)return 
# 801 "src/loader/toy_movie_ahead.inc" 3 4
                                                                                                     0
# 801 "src/loader/toy_movie_ahead.inc"
                                                                                                          ;

        if(kui_native_readahead_aux_context.config.ops->busy() || !toy_ahead_begin(e,variant)) {
            (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).failed_token=s->token;
            return 
# 805 "src/loader/toy_movie_ahead.inc" 3 4
                  0
# 805 "src/loader/toy_movie_ahead.inc"
                       ;
        }
        toy_resume_invalidate();

        if(variant)++kui_native_readahead_aux_context.diagnostics.stage_result[KUI_NATIVE_RA_STAGE_NONE][2u+(variant-1u)/2u];
        else ++toy_wire_keep()->report.other_windows;





    }
    if(selected && !(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error && toy_ahead_publish(r)) {






        if(!e->failed) {





            toy_ahead_pump(r,
# 830 "src/loader/toy_movie_ahead.inc" 3 4
                            0
# 830 "src/loader/toy_movie_ahead.inc"
                                 );
        }
        return 
# 832 "src/loader/toy_movie_ahead.inc" 3 4
              1
# 832 "src/loader/toy_movie_ahead.inc"
                  ;
    }
# 842 "src/loader/toy_movie_ahead.inc"
    if(demand || e->in_irq || kui_native_readahead_aux_context.current_event!=KUI_NATIVE_RA_DELIVER || toy_wire_idle_due())

    toy_ahead_pump(r,demand);
    if((*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error) {
        if(demand)(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).failed_token=s->token;
        ++kui_native_readahead_aux_context.stats.abandoned;
        return toy_ahead_fallback(r);
    }
    if(selected && toy_ahead_publish(r)) {
# 860 "src/loader/toy_movie_ahead.inc"
    }
    return 
# 861 "src/loader/toy_movie_ahead.inc" 3 4
          1
# 861 "src/loader/toy_movie_ahead.inc"
              ;
}



#undef AHEAD_ANY
#undef AHEAD_SEQ
#undef AHEAD_QUERY
#undef A
# 576 "src/loader/native_readahead_aux.c" 2

# 1 "src/loader/toy_cdda_aux_card.inc" 1
# 32 "src/loader/toy_cdda_aux_card.inc"
# 1 "include/kui/toy_cdda_card.h" 1


#define KUI_TOY_CDDA_CARD_H 
# 22 "include/kui/toy_cdda_card.h"
struct kui_toy_cdda_want {
    uint32_t generation;
    uint32_t track;
    uint32_t lba, end;
    
# 26 "include/kui/toy_cdda_card.h" 3 4
   _Bool 
# 26 "include/kui/toy_cdda_card.h"
        yield_ok;
};
enum kui_toy_cdda_card {
    KUI_TOY_CDDA_CARD_IDLE = 0u,
    KUI_TOY_CDDA_CARD_SEEKING = 1u,
    KUI_TOY_CDDA_CARD_STREAMING = 2u,
    KUI_TOY_CDDA_CARD_DONE = 3u,
    KUI_TOY_CDDA_CARD_REFUSED = 4u
};




#define KUI_TOY_CDDA_CARD_WINDOW_TICKS 2344u




typedef void (*kui_toy_cdda_take)(void *context, const uint8_t *bytes, uint32_t count, uint32_t offset);






uint32_t kui_toy_cdda_card_heartbeat(const struct kui_toy_cdda_want *want, uint32_t room,
    kui_toy_cdda_take take, void *context);




uint32_t kui_toy_cdda_track_of(uint32_t lba, uint32_t *start, uint32_t *end);
# 33 "src/loader/toy_cdda_aux_card.inc" 2





enum { TOY_CDDA_SEEK_FAILS=8u };


enum { TOY_CDDA_OWNS=1u,TOY_CDDA_SEEKS=2u };



static struct {
    struct kui_retail_cursor cursor;
    uint32_t generation;
    uint8_t state,busy,fails;
} toy_cdda;
#define CD toy_cdda


static void toy_cdda_reset(void) {
    memset(&toy_cdda,0,sizeof(toy_cdda));
}


static 
# 58 "src/loader/toy_cdda_aux_card.inc" 3 4
      _Bool 
# 58 "src/loader/toy_cdda_aux_card.inc"
           toy_cdda_wanted(const kui_retail_async_region_type *r) {
    const struct kui_retail_gd *s=&r->shared.service;
    return r->engine.active || s->executing ||
        (s->pending && (s->command==KUI_GD_PIOREAD || s->command==KUI_GD_DMAREAD));
}


static void toy_cdda_seen(struct kui_toy_cdda_mail *m) {
    if(!(toy_cdda.busy&TOY_CDDA_OWNS) || toy_wire_keep()->on)return;
    toy_cdda.busy=0u;
    if(toy_cdda.state==KUI_TOY_CDDA_CARD_STREAMING)toy_cdda.state=KUI_TOY_CDDA_CARD_SEEKING;
    ++m->external_halts;
}
# 79 "src/loader/toy_cdda_aux_card.inc"
static void toy_cdda_halt(kui_retail_async_region_type *r,uint32_t *counted) {
    struct kui_sci_stream_state *stream=&r->shared.stream;
    const unsigned busy=toy_cdda.busy;
    if(!busy)return;
    toy_cdda.busy=0u;
    ++*counted;
    if(busy&TOY_CDDA_SEEKS) {
        if(stream->state==AHEAD_TOKEN_WAIT && stream->position==toy_cdda.cursor.block)stream->state=RA_LOST;
        return;
    }
    if(toy_cdda.state==KUI_TOY_CDDA_CARD_STREAMING)toy_cdda.state=KUI_TOY_CDDA_CARD_SEEKING;


    if(!kui_wire_stop(toy_wire_stream()))r->shared.port.fault=
# 92 "src/loader/toy_cdda_aux_card.inc" 3 4
                                                             1
# 92 "src/loader/toy_cdda_aux_card.inc"
                                                                 ;
    stream->state=RA_LOST;
    stream->ready[0]=stream->ready[1]=0u;
    stream->kept=0u;
    stream->arrived=0u;
    toy_wire_keep()->on=0u;
}

static void toy_cdda_write(void *context,uint32_t offset,const uint8_t *bytes,uint32_t count) {
    struct kui_toy_cdda_mail *m=context;
    const uint32_t at=m->sink_bytes;
    if(at>1024u || count>1024u -at || offset!=m->sink_offset+at) {
        toy_cdda.state=KUI_TOY_CDDA_CARD_REFUSED;
        return;
    }
    memcpy(m->sink+at,bytes,count);
    m->sink_bytes=at+count;
}


static 
# 112 "src/loader/toy_cdda_aux_card.inc" 3 4
      _Bool 
# 112 "src/loader/toy_cdda_aux_card.inc"
           toy_cdda_feed(struct kui_toy_cdda_mail *m,const uint8_t *data) {
    if(kui_native_readahead_aux_context.config.ops->feed(&toy_cdda.cursor,data)!=KUI_GAME_OK || toy_cdda.state==KUI_TOY_CDDA_CARD_REFUSED) {
        toy_cdda.state=KUI_TOY_CDDA_CARD_REFUSED;
        m->why=KUI_TOY_CDDA_WHY_FEED;
        ++m->refused;
        return 
# 117 "src/loader/toy_cdda_aux_card.inc" 3 4
              0
# 117 "src/loader/toy_cdda_aux_card.inc"
                   ;
    }
    if(toy_cdda.cursor.done==toy_cdda.cursor.count) {
        toy_cdda.state=KUI_TOY_CDDA_CARD_DONE;
        return 
# 121 "src/loader/toy_cdda_aux_card.inc" 3 4
              0
# 121 "src/loader/toy_cdda_aux_card.inc"
                   ;
    }
    return 
# 123 "src/loader/toy_cdda_aux_card.inc" 3 4
          1
# 123 "src/loader/toy_cdda_aux_card.inc"
              ;
}




static uint32_t toy_cdda_segment(const kui_retail_async_region_type *r,struct kui_toy_cdda_mail *m) {
    const struct kui_retail_manifest *map=r->engine.manifest;
    const uint32_t index=m->want_track-1u,used=map->track_count+map->extent_count;
    if(index>=map->track_count || used>160)return KUI_TOY_CDDA_WHY_TRACK;
    const struct kui_retail_track *t=&map->slots[index].track;
    const uint32_t first=kui_retail_track_first_extent(t);
    if(t->control&(4u|0x80u|0x20u|0x40u))
        return KUI_TOY_CDDA_WHY_KIND;
    if(!t->extent_count)return KUI_TOY_CDDA_WHY_UNMAPPED;
    if(first<map->track_count || first>=used || t->extent_count>used-first)return KUI_TOY_CDDA_WHY_PIECES;
    if(m->want_lba<t->start_lba || m->want_end>t->end_lba || m->want_end<=m->want_lba)
        return KUI_TOY_CDDA_WHY_RANGE;
    return kui_retail_cursor_begin(&toy_cdda.cursor,map,m->want_lba,m->want_end-m->want_lba,
        KUI_GAME_SECTOR_RAW,toy_cdda_write,m)==KUI_GAME_OK?KUI_TOY_CDDA_WHY_NONE:KUI_TOY_CDDA_WHY_BEGIN;
}



static void toy_cdda_take_over(kui_retail_async_region_type *r,struct kui_toy_cdda_mail *m) {
    struct kui_wire_stream *w=toy_wire_stream();







    _Static_assert(
# 156 "src/loader/toy_cdda_aux_card.inc" 3 4
                  __builtin_offsetof (
# 156 "src/loader/toy_cdda_aux_card.inc"
                  kui_retail_async_region_type
# 156 "src/loader/toy_cdda_aux_card.inc" 3 4
                  , 
# 156 "src/loader/toy_cdda_aux_card.inc"
                  vector600
# 156 "src/loader/toy_cdda_aux_card.inc" 3 4
                  )
# 156 "src/loader/toy_cdda_aux_card.inc"
                                                                  +4u*12==
        0x530,"the region's three saved words");

    _Static_assert(0x534==0x530 +4u &&
        0x538==0x530 +8u &&
        13==12 +1u &&
        14==12 +2u,"the region's three saved words");
    kui_wire_route_hook(&toy_wire_keep()->report,r,kui_native_readahead_aux_context.config.ops->hook);



    if(!r->engine.hooked || r->engine.release.armed!=0x10u ||
       !kui_wire_start(w,&m->wire,(uint8_t *)kui_native_readahead_aux_context.config.data+(0x2d000UL -32768u),
           toy_resume_data()+((((AHEAD_SLOTS*2352u)+(uint32_t)sizeof(struct kui_wire_stream)+16383u)&~16383UL)+512u),r->shared.stream.sptr,
           (uint32_t)(uintptr_t)kui_toy_wire_timer_callback,
           r->vector600[14],
           r->vector600[13]



           ,&toy_wire_keep()->report.timers

           )) {
        if(!m->first_error && r->engine.hooked && r->engine.release.armed==0x10u) {
            m->first_error=w->error;
            m->first_detail=w->detail;
        }
        ++m->declined;
        return;
    }
# 195 "src/loader/toy_cdda_aux_card.inc"
    w->backoff=2048u;






    r->shared.stream.state=RA_DMA;
    toy_wire_keep()->on=1u;
    toy_cdda.busy=TOY_CDDA_OWNS;
    toy_cdda.state=KUI_TOY_CDDA_CARD_STREAMING;
}






static 
# 213 "src/loader/toy_cdda_aux_card.inc" 3 4
      _Bool 
# 213 "src/loader/toy_cdda_aux_card.inc"
           toy_cdda_seek(kui_retail_async_region_type *r,struct kui_toy_cdda_mail *m) {
    const struct kui_native_ra_low_ops *ops=kui_native_readahead_aux_context.config.ops;
    struct kui_sci_stream_state *stream=&r->shared.stream;
    
# 216 "src/loader/toy_cdda_aux_card.inc" 3 4
   _Bool 
# 216 "src/loader/toy_cdda_aux_card.inc"
        fed=
# 216 "src/loader/toy_cdda_aux_card.inc" 3 4
            0
# 216 "src/loader/toy_cdda_aux_card.inc"
                 ;
    if(stream->state!=RA_PAUSED || stream->position!=toy_cdda.cursor.block) {
        if(!m->seek_ok)return 
# 218 "src/loader/toy_cdda_aux_card.inc" 3 4
                             0
# 218 "src/loader/toy_cdda_aux_card.inc"
                                  ;
        m->seek_ok=0u;
        const uint32_t block=toy_cdda.cursor.block,tick=read_hw(0xffd8000cUL,4u);
        const uint8_t bounded=stream->token_bounded,budget=stream->token_budget;
        enum kui_sci_stream_result result=KUI_SCI_STREAM_OK;
        const uint8_t *data=ops->take(block,&result);
        if(!data && result==KUI_SCI_STREAM_PENDING) {
            stream->token_bounded=1u;
            stream->token_budget=64u;
            result=ops->fetch(block,AHEAD_TOKEN_LIMIT,
# 227 "src/loader/toy_cdda_aux_card.inc" 3 4
                                                     1
# 227 "src/loader/toy_cdda_aux_card.inc"
                                                         );
            if(result==KUI_SCI_STREAM_OK)data=ops->take(block,&result);
        }
        stream->token_bounded=bounded;
        stream->token_budget=budget;
        m->seek_ticks+=tick-read_hw(0xffd8000cUL,4u);
        toy_cdda.busy=!data && result==KUI_SCI_STREAM_PENDING?TOY_CDDA_SEEKS:0u;
        if(!data) {
            if(toy_cdda.busy)++m->seek_waits;
            else if(++toy_cdda.fails>=TOY_CDDA_SEEK_FAILS) {


                toy_cdda.state=KUI_TOY_CDDA_CARD_REFUSED;
                m->why=KUI_TOY_CDDA_WHY_CARD;
                ++m->refused;
            }
            return 
# 243 "src/loader/toy_cdda_aux_card.inc" 3 4
                  0
# 243 "src/loader/toy_cdda_aux_card.inc"
                       ;
        }
        toy_cdda.fails=0u;
        ++m->seek_blocks;
        fed=
# 247 "src/loader/toy_cdda_aux_card.inc" 3 4
           1
# 247 "src/loader/toy_cdda_aux_card.inc"
               ;
        if(!toy_cdda_feed(m,data) || stream->state!=RA_PAUSED || stream->position!=toy_cdda.cursor.block)
            return 
# 249 "src/loader/toy_cdda_aux_card.inc" 3 4
                  1
# 249 "src/loader/toy_cdda_aux_card.inc"
                      ;
    }
    toy_cdda_take_over(r,m);
    return fed;
}


static void __attribute__((__noinline__)) toy_cdda_fill(kui_retail_async_region_type *r) {
    struct kui_toy_cdda_mail *m=kui_native_readahead_aux_context.config.cdda_mail;
    if(!m || m->magic!=0x4b43444dUL)return;
    const struct kui_retail_async *e=&r->engine;
    m->card=KUI_TOY_CDDA_CARD_IDLE;
    toy_cdda_seen(m);
    if(m->want_generation!=toy_cdda.generation) {


        toy_cdda_halt(r,&m->other_halts);
        toy_cdda.generation=m->have_generation=m->want_generation;
        toy_cdda.state=KUI_TOY_CDDA_CARD_IDLE;
        toy_cdda.fails=0u;
        m->sink_offset=m->sink_bytes=0u;
        if(toy_cdda.generation) {
            m->why=toy_cdda_segment(r,m);
            if(m->why) {
                toy_cdda.state=KUI_TOY_CDDA_CARD_REFUSED;
                ++m->refused;
            } else toy_cdda.state=KUI_TOY_CDDA_CARD_SEEKING;
        }
    }
    if(toy_cdda.state!=KUI_TOY_CDDA_CARD_SEEKING && toy_cdda.state!=KUI_TOY_CDDA_CARD_STREAMING) {
        m->card=toy_cdda.state;
        return;
    }



    if(!m->want_blocks || toy_cdda_wanted(r) || e->in_irq || !e->opened || r->shared.port.fault ||
       !r->shared.port.acquired || r->shared.stream.toy_suite_active)return;
    unsigned blocks=0u;
    if(!(toy_cdda.busy&TOY_CDDA_OWNS)) {






        if((*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).variant) {
            if(!m->yield_ok || r->shared.service.pending || !toy_ahead_clear(r))return;
            ++m->yields;
        }







        if(kui_native_readahead_aux_context.config.ops->busy() || (r->shared.stream.state>RA_RESUME && !toy_cdda.busy))return;
        if(toy_cdda_seek(r,m))++blocks;
    }
    struct kui_wire_stream *w=toy_wire_stream();

    if(toy_cdda.busy&TOY_CDDA_OWNS)kui_native_readahead_aux_context.config.ops->hook();
    while(toy_cdda.busy&TOY_CDDA_OWNS) {


        kui_wire_service(w);
        if(w->state==KUI_WIRE_FAULT) {
            if(!m->first_error) {
                m->first_error=w->error;
                m->first_detail=w->detail;
            }
            toy_cdda_halt(r,&m->other_halts);
            break;
        }
        if(blocks>=m->want_blocks || m->sink_bytes>1024u -512u)break;
        struct kui_wire_block block;
        const enum kui_wire_parse parse=kui_wire_next(w,&block);
        if(parse==KUI_WIRE_NEED)break;
        if(parse!=KUI_WIRE_BLOCK || (block.kind!=KUI_WIRE_CLEAN && block.kind!=KUI_WIRE_REBUILT)) {



            ++m->rereads;
            toy_cdda_halt(r,&m->other_halts);
            break;
        }
        const uint32_t next=toy_cdda.cursor.block+1u;
        ++blocks;
        ++m->blocks;
        if(block.kind==KUI_WIRE_REBUILT)++m->rebuilt;

        if(!toy_cdda_feed(m,block.data) || toy_cdda.cursor.block!=next) {
            toy_cdda_halt(r,&m->other_halts);
            break;
        }
    }
    m->card=toy_cdda.state;
}


static 
# 350 "src/loader/toy_cdda_aux_card.inc" 3 4
      _Bool 
# 350 "src/loader/toy_cdda_aux_card.inc"
           __attribute__((__noinline__)) toy_cdda_claim(kui_retail_async_region_type *r) {
    struct kui_toy_cdda_mail *m=kui_native_readahead_aux_context.config.cdda_mail;
    toy_cdda_seen(m);
    if(toy_cdda_wanted(r)) {

        toy_cdda_halt(r,&m->data_halts);
        return 
# 356 "src/loader/toy_cdda_aux_card.inc" 3 4
              0
# 356 "src/loader/toy_cdda_aux_card.inc"
                   ;
    }
    if(!(toy_cdda.busy&TOY_CDDA_OWNS))return 
# 358 "src/loader/toy_cdda_aux_card.inc" 3 4
                                      0
# 358 "src/loader/toy_cdda_aux_card.inc"
                                           ;
    kui_wire_service(toy_wire_stream());
    return 
# 360 "src/loader/toy_cdda_aux_card.inc" 3 4
          1
# 360 "src/loader/toy_cdda_aux_card.inc"
              ;
}
# 578 "src/loader/native_readahead_aux.c" 2

extern uint32_t kui_native_readahead_aux_visit(uint32_t,uint32_t,
    kui_retail_async_region_type *,uint32_t);


void kui_toy_movie_ahead_update(uint32_t ctx,uint32_t entered) {
    if(!kui_native_readahead_aux_context.initialized || toy_present.owner!=ctx)return;
    toy_wire_update_seen(ctx,entered);
    if(toy_wire_update_due())
        (void)kui_native_readahead_aux_visit(KUI_NATIVE_RA_MOVIE_AHEAD,ctx,kui_native_readahead_aux_context.config.region,0u);
}
# 618 "src/loader/native_readahead_aux.c"
static void suite_demand(uint32_t wait,kui_retail_async_region_type *r) {

    const 
# 620 "src/loader/native_readahead_aux.c" 3 4
         _Bool 
# 620 "src/loader/native_readahead_aux.c"
              raw=suite_raw(r);
    unsigned variant=raw?suite_file(&r->shared.service):0u;
# 630 "src/loader/native_readahead_aux.c"
    if(r->engine.active && !r->engine.failed) {
        unsigned active=1u;



        r->shared.stream.toy_suite_active=variant &&
            r->shared.service.lba-kui_native_readahead_aux_context.config.movie_ranges[variant-1u].lba>=386u?active:0u;
    }




    
# 642 "src/loader/native_readahead_aux.c" 3 4
   _Bool 
# 642 "src/loader/native_readahead_aux.c"
        in_play=
# 642 "src/loader/native_readahead_aux.c" 3 4
                0
# 642 "src/loader/native_readahead_aux.c"
                     ;
    if(variant && r->engine.active && !r->engine.failed &&
       ((66 == 46) || (66 == 48 || (66 == 49 || (66 == 50 || (66 == 51 || (66 == 52) || (66 == 53 || (66 == 55 || (66 == 57 || (66 >= 60 && 66 <= 66)) || (66 == 58) || (66 == 59)) || (66 == 56)) || (66 == 54))))) || !r->engine.in_irq) &&
       ((66 == 48 || (66 == 49 || (66 == 50 || (66 == 51 || (66 == 52) || (66 == 53 || (66 == 55 || (66 == 57 || (66 >= 60 && 66 <= 66)) || (66 == 58) || (66 == 59)) || (66 == 56)) || (66 == 54)))))?
        kui_native_readahead_aux_context.config.toy_poll_owner && r->shared.stream.toy_suite_active:
        (r->shared.stream.toy_suite_active&2u))) {
        const volatile struct kui_toy_movie_exit_witness *w=&kui_native_readahead_aux_context.movie_exit[(variant-1u)/2u];
        in_play=(w->flags&(1|2))==
            1 && w->start_status==0x07dbu;
    }






    if(toy_movie_ahead(r,variant,raw,wait))return;
# 668 "src/loader/native_readahead_aux.c"
    if(toy_resume_deliver(wait,r,variant,in_play))return;
# 694 "src/loader/native_readahead_aux.c"
    const 
# 694 "src/loader/native_readahead_aux.c" 3 4
         _Bool 
# 694 "src/loader/native_readahead_aux.c"
              direct_pio=



        (66 == 43) &&
        (r->shared.stream.toy_suite_active&2u);




    if(variant && r->engine.active && !r->engine.failed &&
       r->shared.stream.toy_suite_active && !r->engine.in_irq &&
       (r->shared.stream.toy_suite_poll==1u ||
        (direct_pio && r->shared.stream.toy_suite_poll==2u))) {
        const struct ra_clock start=clock_read();
        const uint32_t blocks=r->engine.stats.call_blocks;
        const uint32_t polled=r->shared.stream.stats.polled;




        const uint32_t pio_limit=direct_pio?3u:1u;





        kui_native_readahead_aux_context.config.ops->deliver(0u);

        if(!start.valid)return;
        const uint32_t first=r->engine.stats.call_blocks;
        unsigned extra=0u;
        while(r->engine.active && !r->engine.failed &&
              r->engine.stats.call_blocks-blocks<TOY_REFILL_BLOCKS &&
              r->shared.stream.stats.polled-polled<pio_limit && extra<TOY_REFILL_EXTRA_LIMIT) {
            if(!toy_refill_time_left(start))break;
            ++extra;




            kui_native_readahead_aux_context.config.ops->deliver(0u);

        }
        if(extra && !(66 == 49 || (66 == 50 || (66 == 51 || (66 == 52) || (66 == 53 || (66 == 55 || (66 == 57 || (66 >= 60 && 66 <= 66)) || (66 == 58) || (66 == 59)) || (66 == 56)) || (66 == 54))))) {
            struct kui_toy_demand_movie_trace *movie=&kui_native_readahead_aux_context.demand.movie[(variant-1u)/2u];
            ++movie->slice_visits;
            movie->slice_blocks+=r->engine.stats.call_blocks-first;
        }
        return;
    }

    kui_native_readahead_aux_context.config.ops->deliver(wait);
}
# 1053 "src/loader/native_readahead_aux.c"
static uint32_t quiesce(kui_retail_async_region_type *r) {
    if(r->engine.active || r->engine.in_irq || r->shared.service.pending ||
       r->shared.service.executing)return 0u;

    kui_native_readahead_aux_context.quiesced=1u;




    if(!toy_ahead_clear(r))return 0u;

    return !kui_native_readahead_aux_context.config.ops->busy();
# 1079 "src/loader/native_readahead_aux.c"
}


static unsigned movie_variant(const struct kui_retail_gd *s) {
    if(!kui_native_readahead_aux_context.movie_mask || (s->command!=KUI_GD_PIOREAD && s->command!=KUI_GD_DMAREAD))return 0u;
    for(unsigned i=0;i<4u;i++) {
        const struct kui_toy_movie_range *range=&kui_native_readahead_aux_context.config.movie_ranges[i];
        if(range->count && s->lba<range->lba+range->count &&
           range->lba<s->lba+s->count)return i+1u;
    }
    return 0u;
}

static uint32_t toy_chunk_word(uint32_t address) {




    return *(const volatile uint32_t *)(uintptr_t)address;

}

#define TOY_NAME_WORD(a,b,c,d) ((uint32_t)(a) | (uint32_t)(b)<<8 | (uint32_t)(c)<<16 | (uint32_t)(d)<<24)

static unsigned __attribute__((__unused__)) toy_chunk_variant(uint32_t name) {
    unsigned rate;
    switch(toy_chunk_word(name)) {
    case ((uint32_t)('5') | (uint32_t)('0')<<8 | (uint32_t)('h')<<16 | (uint32_t)('z')<<24): rate=1u;break;
    case ((uint32_t)('6') | (uint32_t)('0')<<8 | (uint32_t)('h')<<16 | (uint32_t)('z')<<24): rate=2u;break;
    default: return 0u;
    }
    switch(toy_chunk_word(name+4u)) {
    case ((uint32_t)('_') | (uint32_t)('B')<<8 | (uint32_t)('u')<<16 | (uint32_t)('m')<<24):
        return toy_chunk_word(name+8u)==((uint32_t)('p') | (uint32_t)('e')<<8 | (uint32_t)('r')<<16 | (uint32_t)('_')<<24) &&
            toy_chunk_word(name+12u)==((uint32_t)('L') | (uint32_t)('R')<<8 | (uint32_t)('T')<<16 | (uint32_t)('F')<<24) &&
            toy_chunk_word(name+16u)==((uint32_t)('.') | (uint32_t)('a')<<8 | (uint32_t)('v')<<16 | (uint32_t)('i')<<24) &&
            !(toy_chunk_word(name+20u)&255u)?rate:0u;
    case ((uint32_t)('_') | (uint32_t)('I')<<8 | (uint32_t)('n')<<16 | (uint32_t)('t')<<24):
        return toy_chunk_word(name+8u)==((uint32_t)('r') | (uint32_t)('o')<<8 | (uint32_t)('_')<<16 | (uint32_t)('L')<<24) &&
            toy_chunk_word(name+12u)==((uint32_t)('R') | (uint32_t)('T')<<8 | (uint32_t)('F')<<16 | (uint32_t)('.')<<24) &&
            toy_chunk_word(name+16u)==((uint32_t)('a') | (uint32_t)('v')<<8 | (uint32_t)('i')<<16 | (uint32_t)('\0')<<24)?rate+2u:0u;
    default: return 0u;
    }
}
#undef TOY_NAME_WORD

static 
# 1125 "src/loader/native_readahead_aux.c" 3 4
      _Bool 
# 1125 "src/loader/native_readahead_aux.c"
           __attribute__((__unused__)) toy_chunk_pending(const struct kui_toy_movie_range *range) {
    const volatile struct kui_retail_gd *s=&kui_native_readahead_aux_context.config.region->shared.service;
    if(!s->pending)return 
# 1127 "src/loader/native_readahead_aux.c" 3 4
                         0
# 1127 "src/loader/native_readahead_aux.c"
                              ;
    const uint32_t token=s->token,command=s->command,lba=s->lba,count=s->count;
    const uint32_t offset=lba-range->lba;
    return (command==KUI_GD_PIOREAD || command==KUI_GD_DMAREAD) &&
        offset<range->count && count && count<=range->count-offset &&
        s->pending && s->token==token;
}



#define TOY_CHUNK_OBJECTS (!(KUI_TOY_WIRE_STREAM && KUI_TOY_WIRE_LEAN && KUI_TOY_WIRE_OPEN))




static 
# 1142 "src/loader/native_readahead_aux.c" 3 4
      _Bool 
# 1142 "src/loader/native_readahead_aux.c"
           toy_chunk_ram(uint32_t address,uint32_t bytes) {
    const uint32_t physical=address&0x1fffffffUL;
    return (address&0xdf000003UL)==0x8c000000UL &&
        physical>=0x0c010000UL && physical<=0x0d000000UL -bytes;
}
# 1194 "src/loader/native_readahead_aux.c"
enum {
    TOY_QUIET_LIMIT=1u, TOY_QUIET_RING, TOY_QUIET_REQUEST, TOY_QUIET_CONTEXT,
    TOY_QUIET_MAX_FRAME=30u, TOY_QUIET_MAX_SAMPLES=44100u,
    TOY_QUIET_MAX_TICKS=976562u, TOY_QUIET_MIN_USED=384u*1024u
};
# 1212 "src/loader/native_readahead_aux.c"

# 1212 "src/loader/native_readahead_aux.c" 3 4
_Bool 
# 1212 "src/loader/native_readahead_aux.c"
    kui_toy_movie_refill_defer(uint32_t avi,uint32_t file,uint32_t bytes) {
# 1221 "src/loader/native_readahead_aux.c"
    (void)avi;(void)file;(void)bytes;
    return 
# 1222 "src/loader/native_readahead_aux.c" 3 4
          0
# 1222 "src/loader/native_readahead_aux.c"
               ;
# 1258 "src/loader/native_readahead_aux.c"
}
# 1327 "src/loader/native_readahead_aux.c"
static void __attribute__((__unused__)) toy_chunk_onset(uint32_t ctx,unsigned movie,
# 1327 "src/loader/native_readahead_aux.c" 3 4
                                                                                   _Bool 
# 1327 "src/loader/native_readahead_aux.c"
                                                                                        pending) {
    const volatile struct kui_toy_movie_exit_witness *w=&kui_native_readahead_aux_context.movie_exit[movie];
    if((w->flags&(1|2))!=1 ||
       w->start_status!=0x07dbu)return;
    struct kui_toy_movie_onset_trace *onset=&kui_native_readahead_aux_context.onset[movie];
    const uint32_t outputs=toy_chunk_word(ctx+0xacu);
    const uint32_t frame=toy_chunk_word(ctx+0x1c0u)+1u;
# 1348 "src/loader/native_readahead_aux.c"
    if(outputs!=onset->last_out_count) {
        onset->last_out_frame=frame;
        onset->last_out_count=outputs;
    }
    const 
# 1352 "src/loader/native_readahead_aux.c" 3 4
         _Bool 
# 1352 "src/loader/native_readahead_aux.c"
              skip=!onset->skip_frame && toy_chunk_word(ctx+0x90u);
    const 
# 1353 "src/loader/native_readahead_aux.c" 3 4
         _Bool 
# 1353 "src/loader/native_readahead_aux.c"
              wait=pending && outputs && !onset->wait_frame;



    if(skip)onset->skip_frame=frame;
    if(wait)onset->wait_frame=frame;
# 1408 "src/loader/native_readahead_aux.c"
}



void kui_toy_movie_chunk_observe(uint32_t ctx,int32_t result) {




    (void)ctx;(void)result;
# 1442 "src/loader/native_readahead_aux.c"
}





static unsigned playback_variant(const struct kui_retail_gd *s) {
    unsigned variant=movie_variant(s);


    return variant && s->lba>=kui_native_readahead_aux_context.config.movie_ranges[variant-1u].lba+386u?variant:0u;
}
static unsigned playback_delivery(const kui_retail_async_region_type *r) {
    const struct kui_retail_gd *s=&r->shared.service;
    if(!(kui_native_readahead_aux_context.movie_mask&15u) || !r->engine.active || !s->pending || r->engine.token!=s->token)return 0u;
    if(s->token!=kui_native_readahead_aux_context.playback_token) {
        kui_native_readahead_aux_context.playback_token=s->token;
        kui_native_readahead_aux_context.playback_variant=playback_variant(s);
    }
    return kui_native_readahead_aux_context.playback_variant;
}
static void playback_complete(const struct kui_retail_gd *s,unsigned variant,
    struct ra_clock now,uint32_t elapsed) {
    if(s->lba<kui_native_readahead_aux_context.config.movie_ranges[variant-1u].lba+386u) {kui_native_readahead_aux_context.last_play_variant=0u;return;}
    unsigned movie=(variant-1u)/2u;
    struct kui_toy_playback_stats *p=&kui_native_readahead_aux_context.playback[movie];
    p->sectors+=s->count;
    p->end_lba=s->lba+s->count;
# 1482 "src/loader/native_readahead_aux.c"
    if(!now.valid || elapsed>=0x80000000UL) {
        ++p->bad_clock;kui_native_readahead_aux_context.last_play_variant=0u;return;
    }
    uint32_t bit=1u<<movie;
    if(!(kui_native_readahead_aux_context.playback_valid&bit)) {
        kui_native_readahead_aux_context.playback_valid|=bit;
        kui_native_readahead_aux_context.playback_started[movie]=now.counter+elapsed;
    }
    p->span=kui_native_readahead_aux_context.playback_started[movie]-now.counter;

    if(elapsed>p->longest)p->longest=elapsed;

    uint32_t gap=kui_native_readahead_aux_context.last_play_tick-now.counter;







    if(kui_native_readahead_aux_context.last_play_variant==variant && gap<0x80000000UL && gap>p->gap) {
        p->gap=gap;p->gap_lba=s->lba;
    }
    kui_native_readahead_aux_context.last_play_variant=variant;kui_native_readahead_aux_context.last_play_tick=now.counter;
}
static void playback_visit(unsigned variant,
# 1507 "src/loader/native_readahead_aux.c" 3 4
                                           _Bool 
# 1507 "src/loader/native_readahead_aux.c"
                                                irq,uint32_t wait,uint32_t blocks,
    uint32_t elapsed,
# 1508 "src/loader/native_readahead_aux.c" 3 4
                    _Bool 
# 1508 "src/loader/native_readahead_aux.c"
                         clock_valid) {
    struct kui_toy_playback_stats *p=&kui_native_readahead_aux_context.playback[(variant-1u)/2u];
    if(irq)p->sci_irq_blocks+=blocks;
    else p->foreground_blocks+=blocks;
    if(!clock_valid) {++p->bad_clock;return;}
    if(irq) {
        p->sci_irq+=elapsed;
        if(elapsed>p->sci_irq_max)p->sci_irq_max=elapsed;
    } else {
        p->foreground+=elapsed;
        if(wait)p->foreground_wait+=elapsed;
        if(elapsed>p->foreground_max)p->foreground_max=elapsed;
    }
}



static void movie_complete(const kui_retail_async_region_type *r) {
    const struct kui_retail_gd *s=&r->shared.service;
    if(!kui_native_readahead_aux_context.movie_mask || (s->command!=KUI_GD_PIOREAD && s->command!=KUI_GD_DMAREAD) ||
       (s->status!=KUI_GD_FAILED && s->status!=KUI_GD_COMPLETED))return;
    unsigned variant=movie_variant(s);
    if(!variant) {




        kui_native_readahead_aux_context.last_play_variant=0u;

        return;
    }




    kui_native_readahead_aux_context.movie_mask|=1u<<(variant+3u);
    if(s->status==KUI_GD_FAILED) {
# 1553 "src/loader/native_readahead_aux.c"
        ++kui_native_readahead_aux_context.playback[(variant-1u)/2u].failed;
        kui_native_readahead_aux_context.last_play_variant=0u;

        return;
    }



    struct ra_clock now=clock_read();
    uint32_t elapsed=r->engine.stats.hooks-now.counter;

    const unsigned movie=(variant-1u)/2u;
    struct kui_toy_movie_wait_trace *reading=&kui_native_readahead_aux_context.wait[movie];
    if(kui_native_readahead_aux_context.wait_token[movie] && s->token==kui_native_readahead_aux_context.wait_token[movie] && s->lba==reading->lba &&
       s->count==reading->sectors && r->engine.token==s->token && now.valid &&
       elapsed<=0x7fffffffL 
# 1568 "src/loader/native_readahead_aux.c"
                         && elapsed>=reading->age) {
        reading->to_complete=elapsed-reading->age;
        kui_native_readahead_aux_context.wait_token[movie]=0u;
    }


    playback_complete(s,variant,now,elapsed);
# 1589 "src/loader/native_readahead_aux.c"
}
# 1598 "src/loader/native_readahead_aux.c"
static uint32_t toy_poll_word(uint32_t address) {




    return *(const volatile uint32_t *)(uintptr_t)address;

}




static uint32_t toy_poll_context(uint32_t function,uint32_t frame) {
    if(!kui_native_readahead_aux_context.config.toy_poll_owner || (frame&0xdf000003UL)!=0x8c000000UL)return 0u;
    const uint32_t physical=frame&0x1fffffffUL;
    if(physical<0x0c008000UL || physical>0x0d000000UL -104u)return 0u;
    const uint32_t pr=toy_poll_word(frame+28u);
    uint32_t outer;
    if(function==KUI_GD_EXEC && pr==0x8c0bd55aUL &&
       toy_poll_word(frame+36u)==0x8c0b1fe6UL)
        outer=toy_poll_word(frame+40u);
    else if(function==KUI_GD_CHECK && pr==0x8c0bd374UL &&
            toy_poll_word(frame+52u)==0x8c0b145cUL)
        outer=toy_poll_word(frame+100u);
    else return 0u;
    switch(outer) {
    case 0x8c0b3b88UL: return 1u;
    case 0x8c097144UL: return 2u;
    case 0x8c09712aUL: return 3u;
    default: return 0u;
    }
}

uint32_t kui_native_readahead_aux_dispatch(uint32_t event,uint32_t arg,
    kui_retail_async_region_type *r,uint32_t reserved) {
    if(!kui_native_readahead_aux_context.initialized || r!=kui_native_readahead_aux_context.config.region ||

       (reserved && event!=KUI_NATIVE_RA_DEMAND_GD_ENTER) ||



       *kui_native_readahead_aux_context.config.ops->region_storage!=r) {
        ++kui_native_readahead_aux_context.stats.guard_faults;

        if(event==KUI_NATIVE_RA_DEMAND_GD_ENTER || event==KUI_NATIVE_RA_DEMAND_GD_LEAVE)return 0u;




        return event==KUI_NATIVE_RA_QUIESCE?0u:1u;
# 1668 "src/loader/native_readahead_aux.c"
    }



    if(kui_native_readahead_aux_context.config.cdda_player)
        (void)kui_native_readahead_aux_context.config.cdda_player(event,arg,r,kui_native_readahead_aux_context.config.ops);





    if(event==KUI_NATIVE_RA_DELIVER && toy_cdda.busy && toy_cdda_claim(r))return 1u;





    if(event==KUI_NATIVE_RA_DEMAND_GD_ENTER || event==KUI_NATIVE_RA_DEMAND_GD_LEAVE) {

        uint32_t poll=event==KUI_NATIVE_RA_DEMAND_GD_ENTER?toy_poll_context(arg,reserved):0u;
# 1700 "src/loader/native_readahead_aux.c"
        return poll==1u || poll==2u ? poll+1u : 0u;



    }
# 1731 "src/loader/native_readahead_aux.c"
    if(event==KUI_NATIVE_RA_MOVIE_COMPLETE && !arg) {

        if((*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).variant && (r->shared.service.error==KUI_GD_ERROR_CANCELLED ||
           r->shared.service.status==KUI_GD_NOT_FOUND)) {
            (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error=
# 1735 "src/loader/native_readahead_aux.c" 3 4
                               1
# 1735 "src/loader/native_readahead_aux.c"
                                   ;
            (void)toy_ahead_clear(r);
        }


        if(!r->shared.service.pending)toy_resume_invalidate();







        movie_complete(r);



        return 1u;
    }


    if(event==KUI_NATIVE_RA_MOVIE_AHEAD) {


        if(arg==toy_present.owner && (*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).variant &&
           r->engine.native_loan_state==KUI_VMU_NATIVE_ASYNC_LOAN_IDLE &&
           !r->engine.active && !r->shared.service.pending && !r->shared.service.executing &&
           !r->engine.in_irq && !kui_native_readahead_aux_context.quiesced) {



            kui_native_readahead_aux_context.current_event=event;

            (void)toy_movie_ahead(r,0u,
# 1768 "src/loader/native_readahead_aux.c" 3 4
                                      0
# 1768 "src/loader/native_readahead_aux.c"
                                           ,0u);
        }
        return 1u;
    }


    if(event==KUI_NATIVE_RA_WIRE_TIMER) {



        if(!arg)toy_wire_timer_visit();





        return 1u;
    }


    if(event==KUI_NATIVE_RA_DELIVER && !arg && toy_ahead_plain(r)) {






        if(!r->engine.in_irq && !toy_wire_idle_due())return 1u;
        toy_ahead_pump(r,
# 1796 "src/loader/native_readahead_aux.c" 3 4
                        0
# 1796 "src/loader/native_readahead_aux.c"
                             );
        if(!(*(__typeof__(kui_native_readahead_aux_context.movie_ahead_uncached) *) ((uintptr_t)&kui_native_readahead_aux_context.movie_ahead_uncached-0x20000000UL)).error)return 1u;
        ++kui_native_readahead_aux_context.stats.abandoned;
        if(toy_ahead_fallback(r))return 1u;
    }




    if(event<KUI_NATIVE_RA_DELIVER || event>KUI_NATIVE_RA_CAPTURE_START ||
       (event==KUI_NATIVE_RA_TICK?arg>1u:
        event!=KUI_NATIVE_RA_DELIVER && arg)) {
        ++kui_native_readahead_aux_context.stats.guard_faults;return 0u;
    }




    if(r->engine.native_loan_state!=KUI_VMU_NATIVE_ASYNC_LOAN_IDLE) {
        skipped(KUI_NATIVE_RA_SKIP_LOAN);
        return event==KUI_NATIVE_RA_QUIESCE?0u:1u;
    }
    if(event==KUI_NATIVE_RA_CAPTURE_START) {

        memset(&kui_native_readahead_aux_context.stats,0,sizeof(kui_native_readahead_aux_context.stats));

        toy_wire_reset(
# 1822 "src/loader/native_readahead_aux.c" 3 4
                      0
# 1822 "src/loader/native_readahead_aux.c"
                           );

        memset(&kui_native_readahead_aux_context.diagnostics,0,sizeof(kui_native_readahead_aux_context.diagnostics));return 1u;
    }
    kui_native_readahead_aux_context.current_event=event;


    uint32_t visit_context=event|((arg&0xffffUL)<<8)|((r->engine.in_irq&255u)<<24);

    unsigned playing=event==KUI_NATIVE_RA_DELIVER?playback_delivery(r):0u;

    
# 1833 "src/loader/native_readahead_aux.c" 3 4
   _Bool 
# 1833 "src/loader/native_readahead_aux.c"
        irq=(visit_context>>24)!=0u;



    uint32_t blocks=playing?(irq?r->engine.stats.irq_blocks:r->engine.stats.call_blocks):0u;

    struct ra_clock before=clock_read();uint32_t result=1u;
# 1870 "src/loader/native_readahead_aux.c"
    switch(event) {

    case KUI_NATIVE_RA_DELIVER:



        suite_demand(arg,r);
# 1889 "src/loader/native_readahead_aux.c"
        break;



    case KUI_NATIVE_RA_TICK:
        ++kui_native_readahead_aux_context.stats.heartbeat_visits;



        if(arg==0u)toy_cdda_fill(r);




        toy_wire_stand(r);




        break;
# 1922 "src/loader/native_readahead_aux.c"
    case KUI_NATIVE_RA_QUIESCE:
        result=quiesce(r);

        if(result)toy_resume_invalidate();

        break;



    case KUI_NATIVE_RA_RESUME:
        kui_native_readahead_aux_context.quiesced=0u;++kui_native_readahead_aux_context.stats.resumes;break;
    case KUI_NATIVE_RA_RESET:
        result=quiesce(r);
        if(result) {

            toy_resume_invalidate();


            kui_native_readahead_aux_context.playback_token=kui_native_readahead_aux_context.last_play_variant=0u;


            (void)kui_native_ra_cache_init(&kui_native_readahead_aux_context.cache,kui_native_readahead_aux_context.config.data,(360u * 512u));






            kui_native_readahead_aux_context.have_seed=kui_native_readahead_aux_context.have_hit=kui_native_readahead_aux_context.abandoned=0u;

            kui_native_readahead_aux_context.config.suite_seed.count[0]=kui_native_readahead_aux_context.config.suite_seed.count[1]=0u;



            kui_native_readahead_aux_context.have_completed=1u;kui_native_readahead_aux_context.completed_token=r->engine.token;
        }
        break;
    default:++kui_native_readahead_aux_context.stats.guard_faults;result=0u;break;
    }



    if(event==KUI_NATIVE_RA_DELIVER && !(visit_context>>24) && kui_native_readahead_aux_context.config.cdda_player)
        (void)kui_native_readahead_aux_context.config.cdda_player(0x101UL,arg,r,kui_native_readahead_aux_context.config.ops);

    struct ra_clock after=clock_read();uint32_t elapsed=before.counter-after.counter;


    if(event==KUI_NATIVE_RA_DELIVER && !(visit_context>>24) && before.valid && after.valid) {
        struct kui_toy_wire_report *w=&toy_wire_keep()->report;
        ++w->deliver_calls;
        w->deliver_ticks+=elapsed;

        if(elapsed>w->deliver_longest)w->deliver_longest=elapsed;

    }
# 2017 "src/loader/native_readahead_aux.c"
    if(playing)playback_visit(playing,irq,arg,
        (irq?r->engine.stats.irq_blocks:r->engine.stats.call_blocks)-blocks,
        elapsed,before.valid && after.valid && elapsed<0x80000000UL);

    if(!before.valid || !after.valid || elapsed>=0x80000000UL)++kui_native_readahead_aux_context.stats.clock_bad;
    else if(elapsed>kui_native_readahead_aux_context.stats.max_visit_ticks) {
        kui_native_readahead_aux_context.stats.max_visit_ticks=elapsed;
        kui_native_readahead_aux_context.diagnostics.stage_result[KUI_NATIVE_RA_STAGE_NONE][KUI_NATIVE_RA_AUX_MAX_CONTEXT]=
            visit_context;
    }
    return result;
}
