#include "TCA8418.h"


/*
Initialise process:

1. write 0x80 to configuration register (0x01) to enable auto-increment for R/W
2. send start again (to apply auto increment)
3. write 0x03 to keypad/gpio config register 1 (0x1D)
4. write 0x07 to keypad/gpio config register 2 (0x1E)
5. write 0x00 to keypad/gpio config register 3 (0x1F)

This configures all pins as GPI except our defined keypad rows and columns.

*/

/*
Read key event process + GPI:

1.
2.


*/