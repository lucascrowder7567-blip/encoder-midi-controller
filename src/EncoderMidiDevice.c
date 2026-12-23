#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "pico/binary_info.h"


#include "quadrature_encoder.pio.h"
#include "bsp/board.h"
#include "tusb.h"

// led blink speeds for board staites
enum {
    BLINK_NOT_MOUNTED = 250,
    BLINK_MOUNTED = 1000,
    BLINK_SUSPENDED = 2500,
};

static uint32_t blink_interval_ms = BLINK_NOT_MOUNTED;
const uint LED_PIN = PICO_DEFAULT_LED_PIN;

//TODO set pin numbers

const uint8_t ROW_PINS[] = {0, 1, 2, 3};
const uint8_t COL_PINS[] = {4, 5};

#define NUM_ROWS 4
#define NUM_COLS 2

 int16_t poll_rate =1000;

void led_blinking_task(void);
void midi_task(uint8_t[], uint8_t[]);
void encoder_task(PIO, uint, uint8_t, uint *en);
void switch_task(uint *sw);



// switch matrix Initializeation
void matrix_init() {
    // Initialize row pins as outputs (drive them low or high)
    for (int r = 0; r < NUM_ROWS; r++) {
        gpio_init(ROW_PINS[r]);
        gpio_set_dir(ROW_PINS[r], GPIO_OUT);
        gpio_put(ROW_PINS[r], 0); // Start low
    }

    // Initialize column pins as inputs with pull-up resistors
    for (int c = 0; c < NUM_COLS; c++) {
        gpio_init(COL_PINS[c]);
        gpio_set_dir(COL_PINS[c], GPIO_IN);
        gpio_pull_up(COL_PINS[c]);
    }
}


int main(){
    
    //TODO set pin numbers
    // encoder a pins b pins must be the next pin
    const uint encoder1_a_pin = 2;
    const uint encoder2_a_pin = 4;
    const uint encoder3_a_pin = 6;
    const uint encoder4_a_pin = 8;

    PIO pio = pio0;

    pio_add_program(pio, &quadrature_encoder_program);

    uint sm1 = pio_claim_unused_sm(pio, true);
    uint sm2 = pio_claim_unused_sm(pio, true);
    uint sm3 = pio_claim_unused_sm(pio, true);
    uint sm4 = pio_claim_unused_sm(pio, true);
    uint sm_array[4] = {sm1, sm2, sm3, sm4};

    uint8_t en_array[4] = {64, 64, 64, 64};
    uint8_t sw_array[8] = {0};

    quadrature_encoder_program_init(pio, sm1, encoder1_a_pin, 0);
    quadrature_encoder_program_init(pio, sm2, encoder2_a_pin, 0);
    quadrature_encoder_program_init(pio, sm3, encoder3_a_pin, 0);
    quadrature_encoder_program_init(pio, sm4, encoder4_a_pin, 0);

    matrix_init();
    board_init();
    tusb_init();
    
    while (1) {
        
        tud_task();
        encoder_task(pio, sm_array, 4, en_array);
        switch_task(sw_array);
        midi_task(en_array, sw_array);


    }

}



//--------------------------------------------------------------------+
// Device callbacks
//--------------------------------------------------------------------+


void tud_mount_cb(void)
{
  blink_interval_ms = BLINK_MOUNTED;
}

// Invoked when device is unmounted
void tud_umount_cb(void)
{
  blink_interval_ms = BLINK_NOT_MOUNTED;
}

// Invoked when usb bus is suspended
// remote_wakeup_en : if host allow us  to perform remote wakeup
// Within 7ms, device must draw an average of current less than 2.5 mA from bus
void tud_suspend_cb(bool remote_wakeup_en)
{
  (void) remote_wakeup_en;
  blink_interval_ms = BLINK_SUSPENDED;
}

// Invoked when usb bus is resumed
void tud_resume_cb(void)
{
  blink_interval_ms = BLINK_MOUNTED;
}



//--------------------------------------------------------------------+
// ENCODER TASK
//--------------------------------------------------------------------+
void encoder_task(PIO pio, uint sm, uint8_t NUM_SM, uint *en){

    static uint32_t start_ms = 0;

    if (board_millis() - start_ms < poll_rate-15) return; // not enough time
    start_ms += poll_rate;

    for (int i =0; i < NUM_SM; i++){

        int32_t old_value = en[i];
        int32_t new_value = quadrature_encoder_get_count(pio, sm);
        int32_t delta = new_value - old_value;
        en[i] = 64 + delta;

    }
  
}



//--------------------------------------------------------------------+
// SWITCH TASK
//--------------------------------------------------------------------+
void switch_task(uint *sw){
    int8_t sw_num;
    for (int r = 0; r < NUM_ROWS; r++) {
        // Drive current row low
        gpio_put(ROW_PINS[r], 0);
        
        // Small delay for signal stabilization
        sleep_us(10);

        for (int c = 0; c < NUM_COLS; c++) {
            //turn the row and colom into the sitch number (r1 c1 = sw1)  (r1 c2 =sw2)  (r2 c1 = sw3) ext
            sw_num = 2*(r-1)+c;
            // Check if column is pulled low by the active row
            if (gpio_get(COL_PINS[c]) == 0) {
                sw[sw_num]=127;
            }else{ 
                sw[sw_num]=0;
            }

        }  
    }

}



//--------------------------------------------------------------------+
// MIDI TASK
//--------------------------------------------------------------------+
void midi_task(uint8_t en[] ,uint8_t sw[]){


    while (tud_midi_available()) {
    uint8_t packet[4];
    tud_midi_packet_read(packet);
    }


    static uint32_t start_ms = 0;
    
    static uint8_t old_en[4] = {64, 64, 64, 64};
    static uint8_t old_sw[8] = {0};

    // poll every 1000 ms 
    if (board_millis() - start_ms < poll_rate) return; // not enough time
    start_ms += poll_rate;

    uint8_t NUM_EN = 4;
    uint8_t NUM_SW = 8;
    uint8_t channel = 0;

    for(int i =0; i < NUM_EN; i++){
        if (en[i] != old_en[i]){
            uint8_t cc_num = i+19;
            uint8_t msg[3] = {
            (uint8_t)(0xB0 | (channel & 0x0F)), // Status: CC on channel (0-15)
            (uint8_t)(cc_num & 0x7F),           // Controller number (0-127)
            (uint8_t)(en[i] & 0x7F)
            };
            tud_midi_stream_write(0, msg, 3);
            old_en[i] = en[i];
        }

    }
    for(int i =0; i < NUM_SW; i++){
        if (sw[i] != old_sw[i]){
            uint8_t cc_num = i+23;
            uint8_t msg[3] = {
            (uint8_t)(0xB0 | (channel & 0x0F)), // Status: CC on channel (0-15)
            (uint8_t)(cc_num & 0x7F),           // Controller number (0-127)
            (uint8_t)(sw[i] & 0x7F)
            };

            tud_midi_stream_write(0, msg, 3);
            old_sw[i] = sw[i];
        }

    }

}



//--------------------------------------------------------------------+
// BLINKING TASK
//--------------------------------------------------------------------+
void led_blinking_task(void){

  static uint32_t start_ms = 0;
  static bool led_state = false;

  // Blink every interval ms
  if ( board_millis() - start_ms < blink_interval_ms) return; // not enough time
  start_ms += blink_interval_ms;

  board_led_write(led_state);
  led_state = 1 - led_state; // toggle
}
