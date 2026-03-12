# AES CBC 256 Encrypt & Decrypt (Polling Mode)

This example demonstrates AES-256 encryption and decryption in CBC (Cipher Block Chaining) mode using polling operation
The application configures the AES engine, loads a 256-bit encryption key and initialization vector (IV), encrypts
multiple blocks of plaintext data, and then decrypts the ciphertext back to plaintext.
The transfer uses polling to wait for the AES engine to complete each encryption/decryption operation.

The example uses NIST CAVP AES CBC test vectors:

- **Key**: 256-bit encryption key
- **IV**: 128-bit initialization vector
- **Plaintext**: 4 blocks (64 bytes) of input data
- **Expected Ciphertext**: Known correct encrypted output
- **Decrypted Plaintext**: Verified to match original plaintext

## External Connections

None
