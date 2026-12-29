#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "mic.pio.h"
#include "pcm.h"
#include "tusb.h"

enum { BCLK=10, SD=12, RATE=16000, N=256 };
static int16_t ring[N];
static unsigned head, tail;
static bool ready;

static void capture_init(PIO p, uint sm) {
    uint offset = pio_add_program(p, &mic_program);
    pio_sm_config c = mic_program_get_default_config(offset);
    sm_config_set_sideset_pins(&c, BCLK);
    sm_config_set_in_pins(&c, SD);
    sm_config_set_in_shift(&c, false, true, 32);
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_RX);
    uint32_t div256 = (clock_get_hz(clk_sys)+RATE/2)/RATE;
    sm_config_set_clkdiv_int_frac(&c, div256 >> 8, div256 & 255);
    for (uint i=BCLK; i<=SD; i++) pio_gpio_init(p,i);
    gpio_pull_down(SD);
    pio_sm_set_consecutive_pindirs(p,sm,BCLK,2,true);
    pio_sm_set_consecutive_pindirs(p,sm,SD,1,false);
    pio_sm_init(p,sm,offset,&c);
    pio_sm_set_enabled(p,sm,true);
}

// TinyUSB invokes this from tud_task(), on the same core as capture.
unsigned fill_packet(int16_t *packet) {
    unsigned used = head-tail;
    if (used > 96) { tail=head-48; used=48; }
    if (used >= 48) ready=true;
    if (used < 15) ready=false;
    unsigned count = !ready ? 16 : used>56 ? 17 : used<40 ? 15 : 16;
    for(unsigned i=0;i<count;i++) packet[i]=0;
    if (ready)
        for(unsigned i=0;i<count;i++) packet[i]=ring[tail++ % N];
    return 2*count;
}

int main(void) {
    uint sm=pio_claim_unused_sm(pio0,true);
    capture_init(pio0,sm);
    tusb_init();
    while (true) {
        while (!pio_sm_is_rx_fifo_empty(pio0,sm)) {
            if(head-tail==N) ++tail;
            ring[head++ % N]=pcm(pio_sm_get(pio0,sm));
        }
        tud_task();
    }
}
