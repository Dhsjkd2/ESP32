#include "stusb4710.h"

const uint8_t PDO_25W[4] = {
    0x00, // byte 0 (LSB)
    0x90, // byte 1
    0x41, // byte 2
    0x1F  // byte 3 (MSB)
};
const uint8_t PDO_15W[4] = {
    0x00,
    0x90,
    0xc1,
    0x12
};