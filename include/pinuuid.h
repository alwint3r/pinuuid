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

/**
 * @brief Error code type for pinuuid operations
 */
typedef int32_t pinuuid_err_t;

/**
 * @brief No error occurred
 */
#define PINUUID_ERR_NONE 0

/**
 * @brief Base value for pinuuid error codes
 */
#define PINUUID_ERR_BASE (0x10000 + (0xFF * 4))

/**
 * @brief Invalid arguments provided to function
 */
#define PINUUID_ERR_INVALID_ARGS (PINUUID_ERR_BASE + 1)

/**
 * @brief Counter overflow in UUIDv7 monotonic counter mode
 * 
 * Returned when more than 4096 UUIDs are requested within the same millisecond
 * in PINUUID_V7_MONOTONIC_COUNTER mode.
 */
#define PINUUID_ERR_COUNTER_OVERFLOW (PINUUID_ERR_BASE + 2)

/**
 * @brief Length of UUID string without null terminator (36 characters)
 */
#define PINUUID_UUID_STR_LEN 36

/**
 * @brief Maximum size needed for UUID string buffer including null terminator (37 bytes)
 */
#define PINUUID_UUID_STR_MAX (PINUUID_UUID_STR_LEN + 1)

/**
 * @brief UUIDv7 generation modes
 * 
 * Different modes provide trade-offs between randomness, monotonicity, and performance.
 */
typedef enum {
	/**
	 * @brief Pure random mode (default)
	 * 
	 * Uses 48-bit timestamp + 74 bits of random data.
	 * - Maximum entropy
	 * - No ordering guarantees within same millisecond
	 * - Stateless, no locking required
	 * - Best for distributed systems where strict ordering isn't critical
	 */
	PINUUID_V7_RANDOM = 0,
	
	/**
	 * @brief Monotonic random mode
	 * 
	 * Uses 48-bit timestamp + monotonically increasing random value.
	 * - When generated within same millisecond, increments previous random value
	 * - Thread-safe with mutex protection
	 * - Guarantees strict ordering even within same millisecond
	 * - Best for high-throughput single-node systems
	 */
	PINUUID_V7_MONOTONIC_RANDOM = 1,
	
	/**
	 * @brief Monotonic counter mode
	 * 
	 * Uses 48-bit timestamp + 12-bit counter + 62 bits random.
	 * - Counter resets to 0 on new millisecond
	 * - Counter increments within same millisecond
	 * - Thread-safe with mutex protection
	 * - Supports up to 4096 UUIDs per millisecond
	 * - Best for database primary keys requiring strict monotonicity
	 */
	PINUUID_V7_MONOTONIC_COUNTER = 2
} pinuuid_v7_mode_t;

/**
 * @brief Generate a UUIDv4 string
 * 
 * Generates a version 4 UUID (random) according to RFC 4122.
 * UUIDv4 uses 122 bits of random data with 6 fixed bits for version and variant.
 * 
 * @param[out] out Buffer to store the generated UUID string
 * @param[in] max_buf Size of the output buffer (must be at least PINUUID_UUID_STR_MAX)
 * 
 * @return PINUUID_ERR_NONE on success, or an error code:
 *         - PINUUID_ERR_INVALID_ARGS if out is NULL or max_buf is too small
 *         - PINRAD error codes if random generation fails
 * 
 * @note The output buffer must be at least 37 bytes (PINUUID_UUID_STR_MAX)
 * @note The generated UUID follows format: xxxxxxxx-xxxx-4xxx-yxxx-xxxxxxxxxxxx
 *       where x is any hex digit and y is one of 8, 9, a, or b
 * 
 * Example:
 * @code
 * char uuid[PINUUID_UUID_STR_MAX];
 * pinuuid_err_t err = pinuuid_uuidv4_generate_str(uuid, sizeof(uuid));
 * if (err == PINUUID_ERR_NONE) {
 *     printf("Generated UUIDv4: %s\n", uuid);
 * }
 * @endcode
 */
PINUUID_API pinuuid_err_t pinuuid_uuidv4_generate_str(char *out, size_t max_buf);

/**
 * @brief Generate a UUIDv7 string with default mode
 * 
 * Generates a version 7 UUID (timestamp-based, sortable) according to RFC 9562.
 * This function uses PINUUID_V7_RANDOM mode by default.
 * 
 * UUIDv7 provides:
 * - 48-bit Unix timestamp in milliseconds (sortable)
 * - 74 bits of randomness
 * - Natural database index ordering
 * 
 * @param[out] out Buffer to store the generated UUID string
 * @param[in] max_buf Size of the output buffer (must be at least PINUUID_UUID_STR_MAX)
 * 
 * @return PINUUID_ERR_NONE on success, or an error code:
 *         - PINUUID_ERR_INVALID_ARGS if out is NULL or max_buf is too small
 *         - PINRAD error codes if random generation fails
 * 
 * @note The output buffer must be at least 37 bytes (PINUUID_UUID_STR_MAX)
 * @note The generated UUID follows format: xxxxxxxx-xxxx-7xxx-yxxx-xxxxxxxxxxxx
 *       where x is any hex digit and y is one of 8, 9, a, or b
 * @note For monotonic ordering guarantees, use pinuuid_uuidv7_generate_str_ex()
 * 
 * @see pinuuid_uuidv7_generate_str_ex for advanced mode control
 * 
 * Example:
 * @code
 * char uuid[PINUUID_UUID_STR_MAX];
 * pinuuid_err_t err = pinuuid_uuidv7_generate_str(uuid, sizeof(uuid));
 * if (err == PINUUID_ERR_NONE) {
 *     printf("Generated UUIDv7: %s\n", uuid);
 * }
 * @endcode
 */
PINUUID_API pinuuid_err_t pinuuid_uuidv7_generate_str(char *out, size_t max_buf);

/**
 * @brief Generate a UUIDv7 string with specified mode
 * 
 * Generates a version 7 UUID (timestamp-based, sortable) according to RFC 9562
 * with configurable generation mode for different use cases.
 * 
 * @param[out] out Buffer to store the generated UUID string
 * @param[in] max_buf Size of the output buffer (must be at least PINUUID_UUID_STR_MAX)
 * @param[in] mode Generation mode (PINUUID_V7_RANDOM, PINUUID_V7_MONOTONIC_RANDOM, 
 *                 or PINUUID_V7_MONOTONIC_COUNTER)
 * 
 * @return PINUUID_ERR_NONE on success, or an error code:
 *         - PINUUID_ERR_INVALID_ARGS if out is NULL, max_buf is too small, or mode is invalid
 *         - PINUUID_ERR_COUNTER_OVERFLOW if monotonic counter mode exceeds 4096 UUIDs per millisecond
 *         - PINRAD error codes if random generation fails
 * 
 * @note The output buffer must be at least 37 bytes (PINUUID_UUID_STR_MAX)
 * @note Monotonic modes use internal state protected by mutex for thread safety
 * @note Monotonic counter mode supports up to 4096 UUIDs per millisecond and returns 
 *       PINUUID_ERR_COUNTER_OVERFLOW if this limit is exceeded
 * @note All modes generate RFC 9562 compliant UUIDs with version 7 and variant bits set
 * 
 * @see pinuuid_v7_mode_t for detailed description of each mode
 * 
 * Example:
 * @code
 * char uuid[PINUUID_UUID_STR_MAX];
 * // Generate with strict monotonic ordering
 * pinuuid_err_t err = pinuuid_uuidv7_generate_str_ex(uuid, sizeof(uuid), 
 *                                                     PINUUID_V7_MONOTONIC_COUNTER);
 * if (err == PINUUID_ERR_NONE) {
 *     printf("Generated UUIDv7: %s\n", uuid);
 * }
 * @endcode
 */
PINUUID_API pinuuid_err_t pinuuid_uuidv7_generate_str_ex(char *out, size_t max_buf, pinuuid_v7_mode_t mode);

#ifdef __cplusplus
}
#endif
