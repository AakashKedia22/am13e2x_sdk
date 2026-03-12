# AES CTR 256 Encrypt/Decrypt (Polling Mode)

This example demonstrates AES-256 encryption and decryption in CTR (Counter) mode using polling operation.
The application configures the AES engine, loads a 256-bit encryption key, and processes multiple blocks of data.
The transfer uses polling to wait for the AES engine to complete each block operation.

CTR mode converts a block cipher into a stream cipher by encrypting sequential counter values and XORing them with the
plaintext/ciphertext.

This mode has several advantages:

- Encryption and decryption use the same operation
- Blocks can be processed in parallel
- No padding required for non-block-aligned data
- Random access to encrypted blocks is possible

The example uses NIST CAVP AES CTR test vectors (test ID #65):

- **Key**: 256-bit encryption key (32 bytes)
- **Nonce**: 96-bit nonce value (12 bytes)
- **Counter**: 32-bit counter starting at 1 (4 bytes)
- **IV**: Nonce + Counter = 128 bits (16 bytes)
- **Data**: 80 bytes (5 blocks of 16 bytes each)
- **Expected Ciphertext**: Known correct encrypted output from NIST

The example performs:

1. Encryption: Plaintext → Ciphertext (verified against NIST golden data)
2. Decryption: Ciphertext → Plaintext (verified against original plaintext)

## External Connections

None
