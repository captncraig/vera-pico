#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "hardware/structs/sio.h"
#include <stdio.h>

// GPIO 0-7: D0-D7 (bidirectional data bus)
// GPIO 8-12: A0-A4 (address bus, output)
// GPIO 13: WE (output, active-low)
// GPIO 14: OE (output, active-low)
// GPIO 15: RESB (output, active-low)
// GPIO 16: IRQ (input, active-low from card)

#define PIN_WE     13
#define PIN_OE     14
#define PIN_RESB   15
#define PIN_IRQ    16

// add or remove to simulate a phi2 cycle time. 
#define PHI_SLEEP  __asm volatile("nop\nnop\nnop\nnop")

#define DATA_MASK  0x000000FFu
#define ADDR_MASK  0x00001F00u
#define WE_BIT     (1u << PIN_WE)
#define OE_BIT     (1u << PIN_OE)
#define RESB_BIT   (1u << PIN_RESB)
#define IRQ_BIT    (1u << PIN_IRQ)

static void bus_init(void) {
    // Data bus: inputs by default (only driven during writes)
    for (int i = 0; i < 8; i++) {
        gpio_init(i);
        gpio_set_dir(i, GPIO_IN);
    }
    // Address bus: outputs
    for (int i = 8; i < 13; i++) {
        gpio_init(i);
        gpio_set_dir(i, GPIO_OUT);
    }
    // Control outputs: WE, OE, RESB — idle high
    gpio_init(PIN_WE);   gpio_set_dir(PIN_WE,   GPIO_OUT); gpio_put(PIN_WE,   1);
    gpio_init(PIN_OE);   gpio_set_dir(PIN_OE,   GPIO_OUT); gpio_put(PIN_OE,   1);
    gpio_init(PIN_RESB); gpio_set_dir(PIN_RESB, GPIO_OUT); gpio_put(PIN_RESB, 1);
    // IRQ: input with pull-up (active-low)
    gpio_init(PIN_IRQ);  gpio_set_dir(PIN_IRQ,  GPIO_IN);  gpio_pull_up(PIN_IRQ);
}

static inline void bus_write(uint8_t addr, uint8_t data) {
    sio_hw->gpio_out = (sio_hw->gpio_out & ~(ADDR_MASK | DATA_MASK))
                     | ((uint32_t)(addr & 0x1F) << 8)
                     | data;
    sio_hw->gpio_oe_set = DATA_MASK;
    sio_hw->gpio_clr = WE_BIT;
    PHI_SLEEP;
    sio_hw->gpio_set = WE_BIT;
    sio_hw->gpio_oe_clr = DATA_MASK;
}

static inline uint8_t bus_read(uint8_t addr) {
    sio_hw->gpio_out = (sio_hw->gpio_out & ~ADDR_MASK)
                     | ((uint32_t)(addr & 0x1F) << 8);
    sio_hw->gpio_clr = OE_BIT;
    PHI_SLEEP;
    uint8_t data = (uint8_t)(sio_hw->gpio_in & DATA_MASK);
    sio_hw->gpio_set = OE_BIT;
    return data;
}

static inline void vera_reset(bool asserted) {
    if (asserted)
        sio_hw->gpio_clr = RESB_BIT;
    else
        sio_hw->gpio_set = RESB_BIT;
}

static inline bool vera_irq(void) {
    return !(sio_hw->gpio_in & IRQ_BIT);
}

#define ADDRxL 0x00
#define ADDRxM 0x01
#define ADDRxH 0x02
#define DATA0 0x03
#define DATA1 0x04
#define CTRL 0x05
#define IEN 0x06
#define ISR 0x07
#define IRQLINEL 0x08
#define SCANLINEL 0x08

#define DCSEL(x) (((x) << 1) & 0x7e)

// dcsel=63
#define DC_VER0 0x09
#define DC_VER1 0x0a
#define DC_VER2 0x0b
#define DC_VER3 0x0c

int main() {
    stdio_init_all();

    // Wait for USB serial to connect
    while (!stdio_usb_connected()) tight_loop_contents();

    bus_init();
    vera_reset(true);
    sleep_ms(10);
    vera_reset(false);
    sleep_ms(10);

    bus_write(CTRL, DCSEL(63));
    uint8_t ver0 = bus_read(DC_VER0);
    uint8_t ver1 = bus_read(DC_VER1);
    uint8_t ver2 = bus_read(DC_VER2);
    uint8_t ver3 = bus_read(DC_VER3);

    printf("VERA version: %c%d.%d.%d\n", ver0, ver1, ver2, ver3);

    while (true) {
        tight_loop_contents();
    }
}
