#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// clang-format off
#if defined(_WIN32) || defined(_WIN64) || defined(__CYGWIN__)
	#if defined(PINUUID_DLL)
		#if defined(PINUUID_DLL_EXPORTS)
			#define PINUUID_API __declspec(dllexport)
		#else
			#define PINUUID_API __declspec(dllimport)
		#endif
	#else
		#define PINUUID_API
	#endif
#elif defined(PINUUID_DLL) && defined(__GNUC__) && __GNUC__ >= 4
	#define PINUUID_API __attribute__((visibility("default")))
#else
	#define PINUUID_API
#endif
//clang-format on

typedef int32_t pinuuid_err_t;

#define PINUUID_ERR_NONE 0
#define PINUUID_ERR_BASE (0x10000 + (0xFF * 4))
#define PINUUID_ERR_INVALID_ARGS (PINUUID_ERR_BASE + 1)
#define PINUUID_UUID_STR_LEN 36
#define PINUUID_UUID_STR_MAX (PINUUID_UUID_STR_LEN + 1)

PINUUID_API pinuuid_err_t pinuuid_uuidv4_generate_str(char *out, size_t max_buf);

#ifdef __cplusplus
}
#endif
