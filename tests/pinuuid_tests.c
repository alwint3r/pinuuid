#include "pinuuid.h"

#include <assert.h>
#include <ctype.h>
#include <stdio.h>
#include <string.h>

static void test_invalid_args(void) {
  char buf[PINUUID_UUID_STR_MAX] = {0};
  (void)buf;

  assert(pinuuid_uuidv4_generate_str(NULL, PINUUID_UUID_STR_MAX) ==
         PINUUID_ERR_INVALID_ARGS);

  char small[10];
  assert(pinuuid_uuidv4_generate_str(small, sizeof(small)) ==
         PINUUID_ERR_INVALID_ARGS);
}

static void test_uuid_format(void) {
  char uuid[PINUUID_UUID_STR_MAX];
  int err = pinuuid_uuidv4_generate_str(uuid, sizeof(uuid));
  assert(err == PINUUID_ERR_NONE);
  assert(strlen(uuid) == PINUUID_UUID_STR_LEN);
  printf("UUID: %s\n", uuid);

  const int hyphen_positions[] = {8, 13, 18, 23};
  for (size_t i = 0; i < sizeof(hyphen_positions) / sizeof(hyphen_positions[0]);
       ++i) {
    assert(uuid[hyphen_positions[i]] == '-');
  }

  for (int i = 0; i < PINUUID_UUID_STR_LEN; ++i) {
    if (uuid[i] == '-') {
      continue;
    }
    assert(isxdigit((unsigned char)uuid[i]) != 0);
  }

  assert(uuid[14] == '4');

  char variant = (char)tolower((unsigned char)uuid[19]);
  assert(variant == '8' || variant == '9' || variant == 'a' || variant == 'b');
}

static void test_uuidv7_format(void) {
  char uuid[PINUUID_UUID_STR_MAX];
  int err = pinuuid_uuidv7_generate_str(uuid, sizeof(uuid));
  assert(err == PINUUID_ERR_NONE);
  assert(strlen(uuid) == PINUUID_UUID_STR_LEN);
  printf("UUIDv7: %s\n", uuid);

  const int hyphen_positions[] = {8, 13, 18, 23};
  for (size_t i = 0; i < sizeof(hyphen_positions) / sizeof(hyphen_positions[0]);
       ++i) {
    assert(uuid[hyphen_positions[i]] == '-');
  }

  for (int i = 0; i < PINUUID_UUID_STR_LEN; ++i) {
    if (uuid[i] == '-') {
      continue;
    }
    assert(isxdigit((unsigned char)uuid[i]) != 0);
  }

  assert(uuid[14] == '7');

  char variant = (char)tolower((unsigned char)uuid[19]);
  assert(variant == '8' || variant == '9' || variant == 'a' || variant == 'b');
}

static void test_uuidv7_ordering(void) {
  char uuid1[PINUUID_UUID_STR_MAX];
  char uuid2[PINUUID_UUID_STR_MAX];

  int err = pinuuid_uuidv7_generate_str(uuid1, sizeof(uuid1));
  assert(err == PINUUID_ERR_NONE);

  err = pinuuid_uuidv7_generate_str(uuid2, sizeof(uuid2));
  assert(err == PINUUID_ERR_NONE);

  assert(strcmp(uuid1, uuid2) != 0);
}

static void test_uuidv7_modes(void) {
  char uuid_random[PINUUID_UUID_STR_MAX];
  char uuid_mono_rand[PINUUID_UUID_STR_MAX];
  char uuid_mono_counter[PINUUID_UUID_STR_MAX];

  int err = pinuuid_uuidv7_generate_str_ex(uuid_random, sizeof(uuid_random),
                                           PINUUID_V7_RANDOM);
  assert(err == PINUUID_ERR_NONE);
  assert(strlen(uuid_random) == PINUUID_UUID_STR_LEN);
  assert(uuid_random[14] == '7');
  printf("UUIDv7 Random: %s\n", uuid_random);

  err = pinuuid_uuidv7_generate_str_ex(uuid_mono_rand, sizeof(uuid_mono_rand),
                                       PINUUID_V7_MONOTONIC_RANDOM);
  assert(err == PINUUID_ERR_NONE);
  assert(strlen(uuid_mono_rand) == PINUUID_UUID_STR_LEN);
  assert(uuid_mono_rand[14] == '7');
  printf("UUIDv7 Monotonic Random: %s\n", uuid_mono_rand);

  err = pinuuid_uuidv7_generate_str_ex(uuid_mono_counter,
                                       sizeof(uuid_mono_counter),
                                       PINUUID_V7_MONOTONIC_COUNTER);
  assert(err == PINUUID_ERR_NONE);
  assert(strlen(uuid_mono_counter) == PINUUID_UUID_STR_LEN);
  assert(uuid_mono_counter[14] == '7');
  printf("UUIDv7 Monotonic Counter: %s\n", uuid_mono_counter);
}

static void test_uuidv7_monotonic_ordering(void) {
  char uuid1[PINUUID_UUID_STR_MAX];
  char uuid2[PINUUID_UUID_STR_MAX];
  char uuid3[PINUUID_UUID_STR_MAX];

  int err = pinuuid_uuidv7_generate_str_ex(uuid1, sizeof(uuid1),
                                           PINUUID_V7_MONOTONIC_RANDOM);
  assert(err == PINUUID_ERR_NONE);

  err = pinuuid_uuidv7_generate_str_ex(uuid2, sizeof(uuid2),
                                       PINUUID_V7_MONOTONIC_RANDOM);
  assert(err == PINUUID_ERR_NONE);

  err = pinuuid_uuidv7_generate_str_ex(uuid3, sizeof(uuid3),
                                       PINUUID_V7_MONOTONIC_RANDOM);
  assert(err == PINUUID_ERR_NONE);

  assert(strcmp(uuid1, uuid2) <= 0);
  assert(strcmp(uuid2, uuid3) <= 0);
}

static void test_uuidv7_counter_overflow(void) {
  char uuid[PINUUID_UUID_STR_MAX];

  for (int i = 0; i < 4096; i++) {
    int err = pinuuid_uuidv7_generate_str_ex(uuid, sizeof(uuid),
                                             PINUUID_V7_MONOTONIC_COUNTER);
    assert(err == PINUUID_ERR_NONE);
  }

  int err = pinuuid_uuidv7_generate_str_ex(uuid, sizeof(uuid),
                                           PINUUID_V7_MONOTONIC_COUNTER);
  if (err == PINUUID_ERR_COUNTER_OVERFLOW) {
    printf("Counter overflow correctly detected after 4096 UUIDs in same "
           "millisecond\n");
  } else if (err == PINUUID_ERR_NONE) {
    printf("New millisecond started, counter reset (expected behavior)\n");
  } else {
    assert(0);
  }
}

static void test_uuidv7_counter_uniqueness(void) {
  char uuids[300][PINUUID_UUID_STR_MAX];

  for (int i = 0; i < 300; i++) {
    int err = pinuuid_uuidv7_generate_str_ex(uuids[i], sizeof(uuids[i]),
                                             PINUUID_V7_MONOTONIC_COUNTER);
    assert(err == PINUUID_ERR_NONE);
  }

  for (int i = 0; i < 299; i++) {
    for (int j = i + 1; j < 300; j++) {
      if (strcmp(uuids[i], uuids[j]) == 0) {
        printf("Duplicate found at indices %d and %d: %s\n", i, j, uuids[i]);
        assert(0);
      }
    }
    assert(strcmp(uuids[i], uuids[i + 1]) < 0);
  }

  printf("Counter uniqueness test: 300 UUIDs all unique and monotonic\n");
}

int main(void) {
  test_invalid_args();
  test_uuid_format();
  test_uuidv7_format();
  test_uuidv7_ordering();
  test_uuidv7_modes();
  test_uuidv7_monotonic_ordering();
  test_uuidv7_counter_overflow();
  test_uuidv7_counter_uniqueness();

  printf("pinuuid tests passed\n");
  return 0;
}
