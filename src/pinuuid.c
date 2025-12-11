#include "pinuuid.h"

#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#include <synchapi.h>
#include <windows.h>
#else
#include <pthread.h>
#include <time.h>
#endif

#include "pinrad.h"

#ifdef _WIN32
static uint64_t get_timestamp_ms(void) {
  FILETIME ft;
  ULARGE_INTEGER uli;
  GetSystemTimeAsFileTime(&ft);
  uli.LowPart = ft.dwLowDateTime;
  uli.HighPart = ft.dwHighDateTime;
  return uli.QuadPart / 10000ULL - 11644473600000ULL;
}
#else
static uint64_t get_timestamp_ms(void) {
  struct timespec ts;
  if (clock_gettime(CLOCK_REALTIME, &ts) != 0) {
    return 0;
  }
  return (uint64_t)ts.tv_sec * 1000 + (uint64_t)ts.tv_nsec / 1000000;
}
#endif

#ifdef _WIN32
static CRITICAL_SECTION g_v7_lock;
static INIT_ONCE g_v7_init = INIT_ONCE_STATIC_INIT;
static BOOL CALLBACK init_v7_lock(PINIT_ONCE InitOnce, PVOID Parameter,
                                  PVOID *Context) {
  (void)InitOnce;
  (void)Parameter;
  (void)Context;
  InitializeCriticalSection(&g_v7_lock);
  return TRUE;
}
#else
static pthread_mutex_t g_v7_lock = PTHREAD_MUTEX_INITIALIZER;
#endif

static uint64_t g_v7_last_timestamp = 0;
static uint32_t g_v7_counter = 0;
static uint64_t g_v7_last_random = 0;

PINUUID_API pinuuid_err_t pinuuid_uuidv4_generate_str(char *out,
                                                      size_t max_buf) {
  if (out == NULL || max_buf < PINUUID_UUID_STR_MAX) {
    return PINUUID_ERR_INVALID_ARGS;
  }

  uint8_t bytes[16];

  uint64_t first = 0;
  uint64_t second = 0;

  pinrad_err_t rand_err = pinrad_random_generate(&first);
  if (rand_err != PINRAD_ERR_NONE) {
    return (pinuuid_err_t)rand_err;
  }

  rand_err = pinrad_random_generate(&second);
  if (rand_err != PINRAD_ERR_NONE) {
    return (pinuuid_err_t)rand_err;
  }

  memcpy(bytes, &first, sizeof(first));
  memcpy(bytes + 8, &second, sizeof(second));

  bytes[6] = (uint8_t)((bytes[6] & 0x0F) | 0x40);
  bytes[8] = (uint8_t)((bytes[8] & 0x3F) | 0x80);

  int written = snprintf(
      out, max_buf,
      "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
      bytes[0], bytes[1], bytes[2], bytes[3], bytes[4], bytes[5], bytes[6],
      bytes[7], bytes[8], bytes[9], bytes[10], bytes[11], bytes[12], bytes[13],
      bytes[14], bytes[15]);

  if (written != PINUUID_UUID_STR_LEN) {
    return PINUUID_ERR_INVALID_ARGS;
  }

  return PINUUID_ERR_NONE;
}

PINUUID_API pinuuid_err_t pinuuid_uuidv7_generate_str_ex(
    char *out, size_t max_buf, pinuuid_v7_mode_t mode) {
  if (out == NULL || max_buf < PINUUID_UUID_STR_MAX) {
    return PINUUID_ERR_INVALID_ARGS;
  }

  uint8_t bytes[16];

  uint64_t timestamp_ms = get_timestamp_ms();
  if (timestamp_ms == 0) {
    return PINUUID_ERR_INVALID_ARGS;
  }

  bytes[0] = (uint8_t)(timestamp_ms >> 40);
  bytes[1] = (uint8_t)(timestamp_ms >> 32);
  bytes[2] = (uint8_t)(timestamp_ms >> 24);
  bytes[3] = (uint8_t)(timestamp_ms >> 16);
  bytes[4] = (uint8_t)(timestamp_ms >> 8);
  bytes[5] = (uint8_t)(timestamp_ms);

  uint64_t rand_a = 0;
  uint64_t rand_b = 0;

  if (mode == PINUUID_V7_RANDOM) {
    pinrad_err_t rand_err = pinrad_random_generate(&rand_a);
    if (rand_err != PINRAD_ERR_NONE) {
      return (pinuuid_err_t)rand_err;
    }

    rand_err = pinrad_random_generate(&rand_b);
    if (rand_err != PINRAD_ERR_NONE) {
      return (pinuuid_err_t)rand_err;
    }

    bytes[6] = (uint8_t)(rand_a >> 56);
    bytes[7] = (uint8_t)(rand_a >> 48);
    bytes[8] = (uint8_t)(rand_a >> 40);
    bytes[9] = (uint8_t)(rand_a >> 32);
    bytes[10] = (uint8_t)(rand_a >> 24);
    bytes[11] = (uint8_t)(rand_a >> 16);
    bytes[12] = (uint8_t)(rand_a >> 8);
    bytes[13] = (uint8_t)(rand_a);
    bytes[14] = (uint8_t)(rand_b >> 8);
    bytes[15] = (uint8_t)(rand_b);
  } else if (mode == PINUUID_V7_MONOTONIC_RANDOM) {
#ifdef _WIN32
    InitOnceExecuteOnce(&g_v7_init, init_v7_lock, NULL, NULL);
    EnterCriticalSection(&g_v7_lock);
#else
    pthread_mutex_lock(&g_v7_lock);
#endif

    if (timestamp_ms > g_v7_last_timestamp) {
      g_v7_last_timestamp = timestamp_ms;
      pinrad_err_t rand_err = pinrad_random_generate(&rand_a);
      if (rand_err != PINRAD_ERR_NONE) {
#ifdef _WIN32
        LeaveCriticalSection(&g_v7_lock);
#else
        pthread_mutex_unlock(&g_v7_lock);
#endif
        return (pinuuid_err_t)rand_err;
      }
      g_v7_last_random = rand_a;
    } else {
      g_v7_last_random++;
      rand_a = g_v7_last_random;
    }

#ifdef _WIN32
    LeaveCriticalSection(&g_v7_lock);
#else
    pthread_mutex_unlock(&g_v7_lock);
#endif

    pinrad_err_t rand_err = pinrad_random_generate(&rand_b);
    if (rand_err != PINRAD_ERR_NONE) {
      return (pinuuid_err_t)rand_err;
    }

    bytes[6] = (uint8_t)(rand_a >> 56);
    bytes[7] = (uint8_t)(rand_a >> 48);
    bytes[8] = (uint8_t)(rand_a >> 40);
    bytes[9] = (uint8_t)(rand_a >> 32);
    bytes[10] = (uint8_t)(rand_a >> 24);
    bytes[11] = (uint8_t)(rand_a >> 16);
    bytes[12] = (uint8_t)(rand_a >> 8);
    bytes[13] = (uint8_t)(rand_a);
    bytes[14] = (uint8_t)(rand_b >> 8);
    bytes[15] = (uint8_t)(rand_b);
  } else if (mode == PINUUID_V7_MONOTONIC_COUNTER) {
#ifdef _WIN32
    InitOnceExecuteOnce(&g_v7_init, init_v7_lock, NULL, NULL);
    EnterCriticalSection(&g_v7_lock);
#else
    pthread_mutex_lock(&g_v7_lock);
#endif

    pinuuid_err_t err = PINUUID_ERR_NONE;
    uint32_t counter = 0;

    if (timestamp_ms > g_v7_last_timestamp) {
      g_v7_last_timestamp = timestamp_ms;
      g_v7_counter = 0;
      counter = 0;
    } else {
      if (g_v7_counter >= 0xFFF) {
        err = PINUUID_ERR_COUNTER_OVERFLOW;
      } else {
        g_v7_counter++;
        counter = g_v7_counter;
      }
    }

#ifdef _WIN32
    LeaveCriticalSection(&g_v7_lock);
#else
    pthread_mutex_unlock(&g_v7_lock);
#endif

    if (err != PINUUID_ERR_NONE) {
      return err;
    }

    pinrad_err_t rand_err = pinrad_random_generate(&rand_b);
    if (rand_err != PINRAD_ERR_NONE) {
      return (pinuuid_err_t)rand_err;
    }

    bytes[6] = (uint8_t)((counter >> 8) & 0x0F);
    bytes[7] = (uint8_t)(counter & 0xFF);
    bytes[8] = (uint8_t)(rand_b >> 56);
    bytes[9] = (uint8_t)(rand_b >> 48);
    bytes[10] = (uint8_t)(rand_b >> 40);
    bytes[11] = (uint8_t)(rand_b >> 32);
    bytes[12] = (uint8_t)(rand_b >> 24);
    bytes[13] = (uint8_t)(rand_b >> 16);
    bytes[14] = (uint8_t)(rand_b >> 8);
    bytes[15] = (uint8_t)(rand_b);
  } else {
    return PINUUID_ERR_INVALID_ARGS;
  }

  bytes[6] = (uint8_t)((bytes[6] & 0x0F) | 0x70);
  bytes[8] = (uint8_t)((bytes[8] & 0x3F) | 0x80);

  int written = snprintf(
      out, max_buf,
      "%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
      bytes[0], bytes[1], bytes[2], bytes[3], bytes[4], bytes[5], bytes[6],
      bytes[7], bytes[8], bytes[9], bytes[10], bytes[11], bytes[12], bytes[13],
      bytes[14], bytes[15]);

  if (written != PINUUID_UUID_STR_LEN) {
    return PINUUID_ERR_INVALID_ARGS;
  }

  return PINUUID_ERR_NONE;
}

PINUUID_API pinuuid_err_t pinuuid_uuidv7_generate_str(char *out,
                                                      size_t max_buf) {
  return pinuuid_uuidv7_generate_str_ex(out, max_buf, PINUUID_V7_RANDOM);
}
