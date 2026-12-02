#pragma once

// SixM Shared Library Export Macros
// Mirrors FiveM's citizenfx exports pattern

#if defined(_WIN32) || defined(__CYGWIN__)
    #ifdef SIXM_SHARED_EXPORTS
        #define SIXM_SHARED_API __declspec(dllexport)
    #else
        #define SIXM_SHARED_API __declspec(dllimport)
    #endif
    #define SIXM_SHARED_LOCAL
#else
    #if __GNUC__ >= 4
        #define SIXM_SHARED_API __attribute__((visibility("default")))
        #define SIXM_SHARED_LOCAL __attribute__((visibility("hidden")))
    #else
        #define SIXM_SHARED_API
        #define SIXM_SHARED_LOCAL
    #endif
#endif

// Deprecated macro
#if defined(_MSC_VER)
    #define SIXM_DEPRECATED __declspec(deprecated)
#elif defined(__GNUC__)
    #define SIXM_DEPRECATED __attribute__((deprecated))
#else
    #define SIXM_DEPRECATED
#endif

// Likely/Unlikely hints
#if defined(__GNUC__) || defined(__clang__)
    #define SIXM_LIKELY(x)   __builtin_expect(!!(x), 1)
    #define SIXM_UNLIKELY(x) __builtin_expect(!!(x), 0)
#else
    #define SIXM_LIKELY(x)   (x)
    #define SIXM_UNLIKELY(x) (x)
#endif

// Force inline
#if defined(_MSC_VER)
    #define SIXM_FORCE_INLINE __forceinline
#elif defined(__GNUC__) || defined(__clang__)
    #define SIXM_FORCE_INLINE __attribute__((always_inline)) inline
#else
    #define SIXM_FORCE_INLINE inline
#endif

// No discard
#if __cplusplus >= 201703L
    #define SIXM_NODISCARD [[nodiscard]]
#else
    #define SIXM_NODISCARD
#endif

// Fallthrough
#if __cplusplus >= 201703L
    #define SIXM_FALLTHROUGH [[fallthrough]]
#else
    #define SIXM_FALLTHROUGH
#endif