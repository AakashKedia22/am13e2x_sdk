/* spdm_rsa_der.h — minimal DER *writer* for PKCS#1 RSAPrivateKey.
 *
 * PSA imports RSA private keys only as DER RSAPrivateKey (RFC 8017), but
 * libspdm hands us bare big-numbers one at a time. This encodes exactly those
 * nine INTEGERs and nothing else.
 *
 * Deliberately not a general ASN.1 encoder: fixed field order, no set/optional
 * handling, no tags beyond INTEGER/SEQUENCE.
 */

#ifndef SPDM_RSA_DER_H
#define SPDM_RSA_DER_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <string.h>

/* Body bytes of a minimal positive INTEGER for bn[0..n): leading zeros
 * stripped, one 0x00 prepended if the top bit would otherwise look negative.
 * Pass out=NULL to size only. */
static inline size_t spdm_der_int_body(const uint8_t *bn, size_t n,
                                       uint8_t *out, size_t cap)
{
    size_t need, i = 0;

    if (bn == NULL || n == 0) {
        return 0;
    }
    while (n > 1 && bn[0] == 0x00) { bn++; n--; }
    need = n + ((bn[0] & 0x80) ? 1u : 0u);
    if (out == NULL) {
        return need;
    }
    if (cap < need) {
        return 0;
    }
    if (bn[0] & 0x80) {
        out[i++] = 0x00;
    }
    memcpy(out + i, bn, n);
    return need;
}

/* Number of bytes needed to encode a DER length. */
static inline size_t spdm_der_len_bytes(size_t len)
{
    if (len < 0x80)        { return 1; }
    if (len <= 0xFF)       { return 2; }
    if (len <= 0xFFFF)     { return 3; }
    if (len <= 0xFFFFFF)   { return 4; }
    return 5;
}

/* Write a DER length; returns bytes written. */
static inline size_t spdm_der_put_len(uint8_t *p, size_t len)
{
    if (len < 0x80) {
        p[0] = (uint8_t)len;
        return 1;
    }
    if (len <= 0xFF) {
        p[0] = 0x81; p[1] = (uint8_t)len;
        return 2;
    }
    if (len <= 0xFFFF) {
        p[0] = 0x82; p[1] = (uint8_t)(len >> 8); p[2] = (uint8_t)len;
        return 3;
    }
    p[0] = 0x83;
    p[1] = (uint8_t)(len >> 16); p[2] = (uint8_t)(len >> 8); p[3] = (uint8_t)len;
    return 4;
}

/* Total TLV size for an INTEGER with the given body length. */
static inline size_t spdm_der_int_tlv(size_t body_len)
{
    return 1 + spdm_der_len_bytes(body_len) + body_len;
}

#endif /* SPDM_RSA_DER_H */
