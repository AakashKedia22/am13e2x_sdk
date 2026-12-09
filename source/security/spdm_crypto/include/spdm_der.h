/* spdm_der.h — minimal DER walker for SubjectPublicKeyInfo.
 *
 * PSA has no DER key-import API, and pulling mbedTLS PK into this image would
 * cost ~15-20 KB of flash for two structures SPDM actually uses. So this
 * walks the exact shape RFC 7250 mandates and rejects everything else.
 *
 * Shape (uniform for EC and RSA):
 *   SEQUENCE {                      <- SubjectPublicKeyInfo
 *     SEQUENCE { OID, params }      <- AlgorithmIdentifier, skipped
 *     BIT STRING { 00, payload }
 *   }
 *
 * payload is an EC point (0x04||X||Y) or RSAPublicKey SEQUENCE{n,e}.
 *
 * Every length read is bounds-checked against the enclosing buffer. There is
 * no allocation and no recursion.
 */

#ifndef SPDM_DER_H
#define SPDM_DER_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define SPDM_DER_SEQUENCE    0x30
#define SPDM_DER_BIT_STRING  0x03

typedef struct {
    uint8_t        tag;
    const uint8_t *val;
    size_t         len;
    size_t         total;   /* header + value length */
} spdm_der_tlv;

/* Read one TLV at buf[0..buf_len). Returns false on truncation, indefinite
 * length, or multi-byte tags we do not support. */
static inline bool spdm_der_read(const uint8_t *buf, size_t buf_len,
                                 spdm_der_tlv *out)
{
    size_t idx = 0;
    size_t len = 0;
    uint8_t l;

    if (buf == NULL || out == NULL || buf_len < 2) {
        return false;
    }
    out->tag = buf[idx++];
    l = buf[idx++];

    if (l < 0x80) {
        len = l;
    } else {
        /* Long form: low 7 bits give the byte count of the length. */
        uint8_t n = (uint8_t)(l & 0x7F);
        uint8_t i;
        if (n == 0 || n > 4) {          /* indefinite or absurd */
            return false;
        }
        if (buf_len - idx < n) {
            return false;
        }
        for (i = 0; i < n; i++) {
            len = (len << 8) | buf[idx++];
        }
    }

    if (len > buf_len - idx) {          /* value runs past the buffer */
        return false;
    }
    out->val   = buf + idx;
    out->len   = len;
    out->total = idx + len;
    return true;
}

/* Extract the BIT STRING payload of a SubjectPublicKeyInfo. On success
 * *payload points at the algorithm-specific bytes (EC point or RSA SEQUENCE). */
static inline bool spdm_der_spki_payload(const uint8_t *der, size_t der_len,
                                         const uint8_t **payload,
                                         size_t *payload_len)
{
    spdm_der_tlv spki, alg, bits;

    if (payload == NULL || payload_len == NULL) {
        return false;
    }
    if (!spdm_der_read(der, der_len, &spki) || spki.tag != SPDM_DER_SEQUENCE) {
        return false;
    }
    /* AlgorithmIdentifier: parse only to skip it. */
    if (!spdm_der_read(spki.val, spki.len, &alg) ||
        alg.tag != SPDM_DER_SEQUENCE) {
        return false;
    }
    if (!spdm_der_read(spki.val + alg.total, spki.len - alg.total, &bits) ||
        bits.tag != SPDM_DER_BIT_STRING || bits.len < 1) {
        return false;
    }
    if (bits.val[0] != 0) {             /* unused-bits must be zero here */
        return false;
    }
    *payload     = bits.val + 1;
    *payload_len = bits.len - 1;
    return true;
}

/* Extract the AlgorithmIdentifier OID content bytes from a SubjectPublicKeyInfo.
 *
 * SPKI ::= SEQUENCE { AlgorithmIdentifier, BIT STRING }
 * AlgorithmIdentifier ::= SEQUENCE { OID, params }
 *
 * Needed because SLH-DSA public keys are only 32/48/64 bytes: that identifies
 * 128/192/256 but not the S/F or SHA2/SHAKE variant, so the OID is the only
 * unambiguous source for the parameter set. */
static inline bool spdm_der_spki_algo_oid(const uint8_t *der, size_t der_len,
                                          const uint8_t **oid, size_t *oid_len)
{
    spdm_der_tlv spki, alg, oidtlv;

    if (oid == NULL || oid_len == NULL) {
        return false;
    }
    if (!spdm_der_read(der, der_len, &spki) || spki.tag != SPDM_DER_SEQUENCE) {
        return false;
    }
    if (!spdm_der_read(spki.val, spki.len, &alg) ||
        alg.tag != SPDM_DER_SEQUENCE) {
        return false;
    }
    if (!spdm_der_read(alg.val, alg.len, &oidtlv) || oidtlv.tag != 0x06) {
        return false;
    }
    *oid     = oidtlv.val;
    *oid_len = oidtlv.len;
    return true;
}

/* Read exactly two INTEGERs (RSA modulus and exponent) from an
 * RSAPublicKey SEQUENCE payload. */
static inline bool spdm_der_rsa_pub(const uint8_t *payload, size_t payload_len,
                                    const uint8_t **n, size_t *n_len,
                                    const uint8_t **e, size_t *e_len)
{
    spdm_der_tlv seq, t1, t2;

    if (!spdm_der_read(payload, payload_len, &seq) ||
        seq.tag != SPDM_DER_SEQUENCE) {
        return false;
    }
    if (!spdm_der_read(seq.val, seq.len, &t1) || t1.tag != 0x02) {
        return false;
    }
    if (!spdm_der_read(seq.val + t1.total, seq.len - t1.total, &t2) ||
        t2.tag != 0x02) {
        return false;
    }
    /* Strip DER's leading 0x00 used to keep a positive INTEGER positive. */
    *n = t1.val; *n_len = t1.len;
    while (*n_len > 1 && (*n)[0] == 0x00) { (*n)++; (*n_len)--; }
    *e = t2.val; *e_len = t2.len;
    while (*e_len > 1 && (*e)[0] == 0x00) { (*e)++; (*e_len)--; }
    return true;
}

#endif /* SPDM_DER_H */
