#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/spi.h"
#include "hardware/i2c.h"

// SPI Defines
// We are going to use SPI 0, and allocate it to the following GPIO pins
// Pins can be changed, see the GPIO function select table in the datasheet for information on GPIO assignments
#define SPI_PORT spi0
#define PIN_MISO 16
#define PIN_CS   17
#define PIN_SCK  18
#define PIN_MOSI 19

// I2C defines
// This example will use I2C0 on GPIO8 (SDA) and GPIO9 (SCL) running at 400KHz.
// Pins can be changed, see the GPIO function select table in the datasheet for information on GPIO assignments
#define I2C_PORT i2c0
#define I2C_SDA 8
#define I2C_SCL 9


//we need a timer interrupt for DDS
//a thread for input handling
//and a main function that initializes everything

//FUTURE:
// functions to correspond to input
//  i.e. swoop, line, weeeeeee

//DDS parameters
#define two32 4294967296.0 
//CHECK DAC data sheet that this is the best rate
#define Fs 40000 //the rate of information sent to the DAC
#define WAIT {}
//DAC config bits -- CHECK DAC data sheet
#define DAC_config_chan_A 0b0011000000000000
#define DAC_config_chan_B 0b1011000000000000
// DAC output
volatile unsigned int DAC_data;
volatile SpiChannel spiChn = SPI_CHANNEL2; //this is maybe defined in the config file?

//DDS units -- should be CHANGED by functions, currently generates 440 Hz tone
volatile unsigned int phase_accum_main,
phase_incr_main = 440.0*two32/Fs;

#define SIN_TABLE_SIZE 256
volatile int sin_table[SIN_TABLE_SIZE];//[3]; //why second row of 3? -- only needed when trying different types of waves.

//DDS state flag
volatile int dds_state = 1;

//CHECK config header defines these -- otherwise, where from?
void __ISR(_TIMER_2_VECTOR,ipl2) Timer2Handler(void) {
    mT2ClearIntFlag();

    //DDS main step -- this happens here so the DAC gets data at the right time!
    //FUTURE: function is referenced here to give the appropriate accumulation based on key press.
    phase_accum_main += phase_incr_main;
    DAC_data = sin_table[phase_accum_main >> 24]; //24 bit shift is equivalent to mod 256!

    //time to talk to DAC -- we start on a low power stream
    mPORTBClearBits(BIT_4);
    if(dds_state==1) WriteSPI2(DAC_config_chan_A | ((DAC_data + 2048) & 0xfff)); //what does pipe do?
    else WriteSPI2(DAC_config_chan_A | ((int)(V_data) & 0xfff));
    while(SPI2STATbits.SPIBUSY) WAIT; //let transaction end
    mPORTBSetBits(BIT_4); //end on high power signal
}

int main()
{
    stdio_init_all();

    // SPI initialisation. This example will use SPI at 1MHz.
    spi_init(SPI_PORT, 1000*1000);
    gpio_set_function(PIN_MISO, GPIO_FUNC_SPI);
    gpio_set_function(PIN_CS,   GPIO_FUNC_SIO);
    gpio_set_function(PIN_SCK,  GPIO_FUNC_SPI);
    gpio_set_function(PIN_MOSI, GPIO_FUNC_SPI);
    
    // Chip select is active-low, so we'll initialise it to a driven-high state
    gpio_set_dir(PIN_CS, GPIO_OUT);
    gpio_put(PIN_CS, 1);
    // For more examples of SPI use see https://github.com/raspberrypi/pico-examples/tree/master/spi

    // I2C Initialisation. Using it at 400Khz.
    i2c_init(I2C_PORT, 400*1000);
    
    gpio_set_function(I2C_SDA, GPIO_FUNC_I2C);
    gpio_set_function(I2C_SCL, GPIO_FUNC_I2C);
    gpio_pull_up(I2C_SDA);
    gpio_pull_up(I2C_SCL);
    // For more examples of I2C use see https://github.com/raspberrypi/pico-examples/tree/master/i2c

    while (true) {
        printf("Hello, world!\n");
        sleep_ms(1000);
    }
}
