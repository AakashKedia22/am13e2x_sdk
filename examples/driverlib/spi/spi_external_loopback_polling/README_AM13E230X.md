# SPI external loopback polling

This example demonstrates SPI communication using polling-based transmit and receive operations.
The application configures two SPI instances (controller and peripheral) and performs an external loopback test
where data sent from the controller instance is received by the peripheral instance.
The transfer uses polling methods to check for completion of transmit and receive operations.

## Example Usage

1. Connect the SPI pins as described in the External Connections table.
2. Build and run the example on the device.
3. The application initializes both SPI instances with:
   - Controller configured at 500 kbps bit rate
   - Both using SPI phase 1 (data sampled on trailing edge)
   - Polling-based operation
4. The controller sends test data to the peripheral.
5. The peripheral receives the data using polling methods.
6. The application verifies that the received data matches the transmitted data.
7. The console will display the result of the test, indicating success or failure.

This example demonstrates:

- SPI controller and peripheral configuration
- Polling-based SPI transfers
- External loopback validation of SPI communication

## External Connections

| Controller (UC3) | Peripheral (UC1) |
|------------------|------------------|
| SCLK (PB5)       | SCLK (PA9)       |
| MOSI (PB10)      | MOSI (PA30)      |
| MISO (PA20)      | MISO (PA28)      |
| CS0 (PA21)       | CS0 (PA31)       |
