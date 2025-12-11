#include "pinuuid.h"

#include <stdio.h>
#include <string.h>

#include "pinrad.h"

PINUUID_API pinuuid_err_t pinuuid_uuidv4_generate_str(char *out, size_t max_buf) {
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

	int written = snprintf(out,
		max_buf,
		"%02x%02x%02x%02x-%02x%02x-%02x%02x-%02x%02x-%02x%02x%02x%02x%02x%02x",
		bytes[0],
		bytes[1],
		bytes[2],
		bytes[3],
		bytes[4],
		bytes[5],
		bytes[6],
		bytes[7],
		bytes[8],
		bytes[9],
		bytes[10],
		bytes[11],
		bytes[12],
		bytes[13],
		bytes[14],
		bytes[15]);

	if (written != PINUUID_UUID_STR_LEN) {
		return PINUUID_ERR_INVALID_ARGS;
	}

	return PINUUID_ERR_NONE;
}
