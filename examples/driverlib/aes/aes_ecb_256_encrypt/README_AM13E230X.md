# AES ECB 256 Encrypt (Polling Mode)

This example demonstrates AES-256 encryption in ECB (Electronic Codebook) mode using polling operation.
The application configures the AES engine, loads a 256-bit encryption key, and encrypts a 128-bit block of plaintext data.
The transfer uses polling to wait for the AES engine to complete the encryption operation.

The example uses NIST SP 800-38A test vectors:

- **Key**: 256-bit encryption key
- **Plaintext**: 128-bit input block
- **Expected Ciphertext**: Known correct encrypted output

## External Connections

None
