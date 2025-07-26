#include "stusb4710.h"

const uint8_t PDO_25W[4] = {
    0xF4, // byte 0 (LSB)
    0x01, // byte 1
    0x19, // byte 2
    0x04  // byte 3 (MSB)
};
