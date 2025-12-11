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

int main(void) {
  test_invalid_args();
  test_uuid_format();

  printf("pinuuid tests passed\n");
  return 0;
}
