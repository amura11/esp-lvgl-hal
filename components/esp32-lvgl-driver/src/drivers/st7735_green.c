#include "transports/spi_transport.h"
#include "driver_internal.h"
#include "drivers/st7735_common.h"
#include "drivers/st7735_green.h"

struct init_params_t {
    uint8_t memory_control;
} __attribute__((packed));

#define PARAM_MEMORY_CONTROL_INDEX offsetof(struct init_params_t, memory_control)
#define PARAM_MEMORY_CONTROL_SIZE       sizeof(((struct init_params_t*)0)->memory_control)

static const uint8_t init_script[] = {
    SCRIPT_LENGTH(25),

    COMMAND(ST7735_SWRESET), // Software reset
    DELAY(150),
    COMMAND(ST7735_SLPOUT), // Out of sleep mode
    DELAY(500),
    COMMAND(ST7735_FRMCTR1, 0x01, 0x2C, 0x2D),                   // Frame rate control - normal mode: [Rate = fosc/(1x2+40) * (LINE+2C+2D)]
    COMMAND(ST7735_FRMCTR2, 0x01, 0x2C, 0x2D),                   // Frame rate control - idle mode: [Rate = fosc/(1x2+40) * (LINE+2C+2D)]
    COMMAND(ST7735_FRMCTR3, 0x01, 0x2C, 0x2D, 0x01, 0x2C, 0x2D), // Frame rate control - partial mode: [3|Dot inversion mode, 3|Line inversion mode]
    COMMAND(ST7735_INVCTR, 0x07),                                // Inversion control: [None]
    COMMAND(ST7735_PWCTR1, 0xA2, 0x02, 0x84),                    // Power control: [??, -4.6V, Auto Mode]
    COMMAND(ST7735_PWCTR2, 0xC5),                                // Power control: [VGH25 = 2.4C VGSEL = -10 VGH = 3 * AVDD]
    COMMAND(ST7735_PWCTR3, 0x0A, 0x00),                          // Power control: [Opamp current small, Boost frequency]
    COMMAND(ST7735_PWCTR4, 0x8A, 0x2A),                          // Power control: [BCLK/2, Opamp current small & Medium low]
    COMMAND(ST7735_PWCTR5, 0x8A, 0xEE),                          // Power control: [??, ??]
    COMMAND(ST7735_VMCTR1, 0x0E),                                // Power control: [??]
    COMMAND(ST7735_INVOFF),                                      // Don't invert display
    PARAMS(ST7735_MADCTL, PARAM_MEMORY_CONTROL_INDEX, PARAM_MEMORY_CONTROL_SIZE),                                // Get the MADCTL value from the parameters
    COMMAND(ST7735_COLMOD, 0x05),                                // Color mode: [16-bit Color]
    COMMAND(ST7735_CASET, 0x00, 0x00, 0x00, 0x7F),               // Column address set: [2| x-start = 0, 2|x-end = 127]
    COMMAND(ST7735_RASET, 0x00, 0x00, 0x00, 0x7F),               // Row address set: [2| x-start = 0, 2|x-end = 159]
    COMMAND(ST7735_GMCTRP1, 0x02, 0x1c, 0x07, 0x12, 0x37, 0x32, 0x29, 0x2d, 0x29, 0x25, 0x2B, 0x39, 0x00, 0x01, 0x03, 0x10),
    COMMAND(ST7735_GMCTRN1, 0x03, 0x1d, 0x07, 0x06, 0x2E, 0x2C, 0x29, 0x2D, 0x2E, 0x2E, 0x37, 0x3F, 0x00, 0x00, 0x02, 0x10),
    COMMAND(ST7735_NORON),
    DELAY(10),
    COMMAND(ST7735_DISPON),
    DELAY(100),
};

eld_display_driver_t eld_st7735_green_create_driver(const eld_spi_transport_t *transport)
{

}