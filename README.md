# APPL Serial Protocol

A fixed-length point-to-point protocol explored through an STM32F103 USB CDC firmware prototype and a C++/Win32 serial client. The nine-byte wire format uses an address or synchronization byte, six payload bytes, and packed high bits and CRC. The receiver restores the payload before checking the CRC-8/LTE table used in code.

## Source and build

- firmware/ has the CubeMX project, application source, USB device callbacks, linker script, and startup source. Provide STM32CubeF1 v1.8.5 HAL, CMSIS and the USB Device middleware before rebuilding. Preserve the handwritten application when regenerating CubeMX output.
- host/ has the Visual Studio solution and client. Select the local serial port before using the lab prototype.
- The archived APPL copies contained byte-identical copies of the checked source, so one source snapshot represents both.

An offline reconstruction checked 25,600 synthetic round trips across 128 addresses. That exercised framing and the CRC table independently of serial hardware. The original code warrants review of the receive ring, bounded host reads and USB busy handling. Patent drafts remain with the source archive.
