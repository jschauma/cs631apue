/* This file is part of the sample code and exercises
 * used by the class "Advanced Programming in the UNIX
 * Environment" taught by Jan Schaumann
 * <jschauma@netmeister.org> at Stevens Institute of
 * Technology.
 *
 * This file is in the public domain.
 *
 * You don't have to, but if you feel like
 * acknowledging where you got this code, you may
 * reference me by name, email address, or point
 * people to the course website:
 * https://stevens.netmeister.org/631/
 */

/* A simple program to illustrate how to generate a
 * password hash.  We show use of different hashing
 * algorithms together with the effect of using a
 * random salt.  Repeated invocations will thus
 * produce a different password hash for the same
 * input, but identical hashes for the static salt.
 *
 * Note: on macOS, crypt(3) _only_ supports DES and
 * will silently return DES encrypted data when you
 * specify a different algorithm.
 */
#include <openssl/rand.h>

#ifdef __sun
# include <crypt.h>
#endif

#include <err.h>
#include <errno.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_SALT_LEN       64

#define ARGON_SALT_LEN     16
#define BF_SALT_LEN        22
#define DES_SALT_LEN        2
#define MD5_SALT_LEN        8
#define SHA1_SALT_LEN       8
#define SHA2_SALT_LEN      16
#define SHA512_SALT_LEN    16
#define YES_SALT_LEN       16

#define ARGON_HASH_STRING  "$argon2id$v=19$m=4096,t=6,p=1$"
#define BF_HASH_STRING     "$2a$12$"
#define MD5_HASH_STRING    "$1$"
#define SHA1_HASH_STRING   "$sha1$64000$"
#define SHA2_HASH_STRING   "$5$"
#define SHA512_HASH_STRING "$6$"
#define YES_HASH_STRING    "$y$j9T$"

const char CHARSET[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
			"abcdefghijklmnopqrstuvwxyz"
			"0123456789";

void
genSalt(char *salt, int len) {
	unsigned char bytes[len];
	(void)memset(bytes, 0, sizeof(bytes));

	if (RAND_bytes(bytes, len) != 1) {
		err(EXIT_FAILURE, "Unable to generate random data: %s\n",
				strerror(errno));
		/* NOTREACHED */
	}

	for (int i=0; i<len; i++) {
		salt[i] = CHARSET[bytes[i] % (sizeof(CHARSET) - 1)];
	}
}

void
printHash(const char *pw, const char *hash_string, const char *name, int slen) {
	char salt[MAX_SALT_LEN] = { 0 };
	char *buf, *hash;
	int len;

	len = strlen(hash_string);
	(void)snprintf(salt, len+1, "%s", hash_string);
	buf = salt + len;
	genSalt(buf, slen);
	hash = crypt(pw, salt);
	/* Note: different crypt(3) implementations may return
	 * different strings to indicate an error.  See the manual
	 * page, and CVE-2026-123158 in particular. */
	if (hash == NULL) {
		hash = "(not supported)";
	}
	(void)printf("%-17s: %s\n", name, hash);
	(void)printf("\n");
}

int
main(int argc, char **argv) {
	char salt[MAX_SALT_LEN] = { 0 };

	if (argc != 2) {
		(void)fprintf(stderr, "Usage: %s string\n", argv[0]);
		exit(EXIT_FAILURE);
	}

	(void)printf("DES (static salt): %s\n", crypt(argv[1], "sa"));
	genSalt(salt, DES_SALT_LEN);
	(void)printf("DES (random salt): %s\n", crypt(argv[1], salt));
	(void)printf("\n");

	(void)printf("MD5 (static salt): %s\n", crypt(argv[1], "$1$salt"));

	printHash(argv[1], MD5_HASH_STRING, "MD5 (random salt)", MD5_SALT_LEN);
	printHash(argv[1], SHA1_HASH_STRING, "SHA1", SHA1_SALT_LEN);
	printHash(argv[1], SHA2_HASH_STRING, "SHA2", SHA2_SALT_LEN);
	printHash(argv[1], SHA512_HASH_STRING, "SHA512", SHA512_SALT_LEN);
	printHash(argv[1], BF_HASH_STRING, "Blowfish/bcrypt", BF_SALT_LEN);
	printHash(argv[1], ARGON_HASH_STRING, "Argon2Id", ARGON_SALT_LEN);
	printHash(argv[1], YES_HASH_STRING, "yescrypt", YES_SALT_LEN);

	exit(EXIT_SUCCESS);
}
