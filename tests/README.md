# Host-side tests

Run from any working directory:

```sh
./tests/run_host_tests.sh
```

The suite builds two host executables with GCC:

- `test_grbl_comm`: private queue bounds, bounded G-code formatting (including
  float precision and invalid/oversized input), ordered batches, request IDs and
  results, ACK success/error, delayed ACK during fresh Run/Hold status, bounded 30-second motion/M5 ACK windows, TX/ACK timeout recovery, no blind retry, Alarm
  unlock handling, queued-JOG cancellation, reset invalidation, and preservation
  of the idempotent `M5` laser-off cleanup command.
- `test_parse_ack`: `$130-$132` parsing, zero versus unread values, NaN rejection,
  ACK/error/ALARM classification, status/MPos reassembly across fragmented RX,
  `[GC:...]` parsing, and complete-line discard after RX line overflow.

The manager and parser tests have also been run with AddressSanitizer and
UndefinedBehaviorSanitizer.

The JOB scene tests additionally exercise G-code preview parsing (UTF-8 BOM,
comments, G90/G91, G20/G21, G92, G91.1, and XY bounds) and acknowledged SD-file
streaming, including the `$32` laser-mode gate and final `M5` / `G90` cleanup.

These are host tests with mocked UART/time/controller dependencies. They do not
exercise STM32 registers, TXE/TC interrupt timing, FatFs latency, physical UART
wiring, FluidNC/grblHAL behavior, or the PlatformIO ARM linker/build.
