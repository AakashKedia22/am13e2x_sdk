/* spdm_backend_internal.h — wolfSSL backend internals, not part of the
 * libspdm contract.
 *
 * The RNG lives in spdm_rng.c. EC key generation and ECDSA/RSA signing all
 * need the same DRBG, and a second WC_RNG instance costs ~1 KB of RAM on a
 * 128 KB part, so they share this one instead.
 */

#ifndef SPDM_BACKEND_INTERNAL_H
#define SPDM_BACKEND_INTERNAL_H

#include <wolfssl/wolfcrypt/random.h>

/* Returns the initialised shared DRBG, or NULL if seeding failed. */
WC_RNG *spdm_wolfssl_rng(void);

#endif /* SPDM_BACKEND_INTERNAL_H */
