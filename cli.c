#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include "lucifer.h"

#define BLOCK_SIZE 16

static void usage(const char *prog) {
	fprintf(stderr,
		"Usage: %s (-e|-d) -k <key> [-i infile] [-o outfile]\n"
		"\n"
		"Options:\n"
		"  -e              Encrypt (PKCS#7 padding)\n"
		"  -d              Decrypt (strip PKCS#7 padding)\n"
		"  -k <key>        16-byte key: 32 hex chars or raw string (exactly 16 bytes)\n"
		"  -i <infile>     Input file (default: stdin)\n"
		"  -o <outfile>    Output file (default: stdout)\n",
		prog);
}

static int hex_to_bytes(const char *hex, unsigned char *out, size_t out_len) {
	size_t n = strlen(hex);
	size_t i;
	if (n != out_len * 2) return -1;
	for (i = 0; i < out_len; i++) {
		char c1 = hex[2 * i];
		char c2 = hex[2 * i + 1];
		int v1 = (c1 >= '0' && c1 <= '9') ? c1 - '0' : (c1 >= 'a' && c1 <= 'f') ? c1 - 'a' + 10 : (c1 >= 'A' && c1 <= 'F') ? c1 - 'A' + 10 : -1;
		int v2 = (c2 >= '0' && c2 <= '9') ? c2 - '0' : (c2 >= 'a' && c2 <= 'f') ? c2 - 'a' + 10 : (c2 >= 'A' && c2 <= 'F') ? c2 - 'A' + 10 : -1;
		if (v1 < 0 || v2 < 0) return -1;
		out[i] = (unsigned char)((v1 << 4) | v2);
	}
	return 0;
}

static FILE *open_or_stdio(const char *path, const char *mode, int is_input) {
	if (!path || strcmp(path, "-") == 0) {
		return is_input ? stdin : stdout;
	}
	FILE *f = fopen(path, mode);
	if (!f) {
		fprintf(stderr, "error: cannot open %s '%s': %s\n", is_input ? "input" : "output", path, strerror(errno));
	}
	return f;
}

static int do_encrypt(FILE *in, FILE *out, const unsigned char key[BLOCK_SIZE]) {
	unsigned char buf[BLOCK_SIZE];
	unsigned char block[BLOCK_SIZE];
	size_t readn;
	loadkey((unsigned char *)key, 1); /* DE == 1 for encrypt */
	for (;;) {
		readn = fread(buf, 1, BLOCK_SIZE, in);
		if (readn == BLOCK_SIZE) {
			memcpy(block, buf, BLOCK_SIZE);
			lucifer(block);
			if (fwrite(block, 1, BLOCK_SIZE, out) != BLOCK_SIZE) return -1;
		} else {
			unsigned char pad = (unsigned char)(BLOCK_SIZE - (unsigned char)readn);
			memcpy(block, buf, readn);
			memset(block + readn, pad, BLOCK_SIZE - readn);
			lucifer(block);
			if (fwrite(block, 1, BLOCK_SIZE, out) != BLOCK_SIZE) return -1;
			break;
		}
	}
	return 0;
}

static int do_decrypt(FILE *in, FILE *out, const unsigned char key[BLOCK_SIZE]) {
	unsigned char block[BLOCK_SIZE];
	unsigned char prev[BLOCK_SIZE];
	size_t readn;
	size_t nextn;
	unsigned i;
	long pos_before_last = -1;
	loadkey((unsigned char *)key, 0); /* anything != DE for decrypt path */

	/* We'll decrypt block-by-block, but need to handle padding on the final block. */
	for (;;) {
		pos_before_last = ftell(in);
		readn = fread(block, 1, BLOCK_SIZE, in);
		if (readn == 0) {
			/* Empty file? invalid */
			return -1;
		}
		if (readn < BLOCK_SIZE) {
			/* ciphertext must be multiple of block size */
			return -1;
		}

		/* Peek next block to know if this is last */
		nextn = fread(prev, 1, BLOCK_SIZE, in);
		if (nextn == BLOCK_SIZE) {
			/* Not last block */
			/* Seek back one block for next iteration */
			if (fseek(in, pos_before_last + (long)BLOCK_SIZE, SEEK_SET) != 0) return -1;
			lucifer(block);
			if (fwrite(block, 1, BLOCK_SIZE, out) != BLOCK_SIZE) return -1;
		} else {
			/* Last block */
			lucifer(block);
			{
				unsigned char pad = block[BLOCK_SIZE - 1];
				if (pad == 0 || pad > BLOCK_SIZE) return -1;
				for (i = 0; i < pad; i++) {
					if (block[BLOCK_SIZE - 1 - i] != pad) return -1;
				}
				{
					size_t write_len = BLOCK_SIZE - pad;
					if (write_len > 0) {
						if (fwrite(block, 1, write_len, out) != write_len) return -1;
					}
				}
			}
			break;
		}
	}
	return 0;
}

int main(int argc, char **argv) {
	const char *in_path = NULL;
	const char *out_path = NULL;
	const char *key_arg = NULL;
	int mode_encrypt = -1; /* 1 encrypt, 0 decrypt */
	int i;

	for (i = 1; i < argc; i++) {
		if (strcmp(argv[i], "-e") == 0) mode_encrypt = 1;
		else if (strcmp(argv[i], "-d") == 0) mode_encrypt = 0;
		else if (strcmp(argv[i], "-k") == 0 && i + 1 < argc) key_arg = argv[++i];
		else if (strcmp(argv[i], "-i") == 0 && i + 1 < argc) in_path = argv[++i];
		else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) out_path = argv[++i];
		else {
			usage(argv[0]);
			return 2;
		}
	}

	if (mode_encrypt == -1 || !key_arg) {
		usage(argv[0]);
		return 2;
	}

	{
		unsigned char key[BLOCK_SIZE];
		FILE *in;
		FILE *out;
		int rc = 0;
		memset(key, 0, sizeof(key));

		if (strlen(key_arg) == BLOCK_SIZE * 2) {
			if (hex_to_bytes(key_arg, key, BLOCK_SIZE) != 0) {
				fprintf(stderr, "error: invalid hex key (must be 32 hex chars)\n");
				return 2;
			}
		} else if (strlen(key_arg) == BLOCK_SIZE) {
			memcpy(key, key_arg, BLOCK_SIZE);
		} else {
			fprintf(stderr, "error: key must be 32 hex chars or 16-byte string\n");
			return 2;
		}

		in = open_or_stdio(in_path, "rb", 1);
		if (!in) return 1;
		out = open_or_stdio(out_path, "wb", 0);
		if (!out) { if (in != stdin) fclose(in); return 1; }

		if (mode_encrypt == 1) rc = do_encrypt(in, out, key);
		else rc = do_decrypt(in, out, key);

		if (in != stdin) fclose(in);
		if (out != stdout) fclose(out);

		if (rc != 0) {
			fprintf(stderr, "error: operation failed\n");
			return 1;
		}
	}
	return 0;
}


