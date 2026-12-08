#include "sync.h"
#include "main.h"
#include "stm32f446xx.h"
#include <stdint.h>
#define SYNC_RX_DELAY_US 0u // delay from sender reading its clock to node noticing
#define SYNC_APPLY_OFFSET 0

static uint8_t s_node_id;
static uint32_t s_offset_us = 0; //network time minus local time, but 0 for now


void sync_init(uint8_t node_id){
    s_node_id = node_id;
    s_offset_us =0;
}

uint32_t sync_local_us(void){
    return TIM2->CNT; // 1 tick is 1 us
}

uint32_t sync_now_us(void){

    return sync_local_us() + s_offset_us; // 1 tick is 1 us
}

int32_t sync_on_beacon(uint32_t ts, uint32_t rx_local){
    uint32_t net_at_rx = ts + SYNC_RX_DELAY_US; //senders time when receiver notices
    int32_t err = (int32_t)(net_at_rx - (rx_local + s_offset_us));
#if SYNC_APPLY_OFFSET
    s_offset_us = net_at_rx - rx_local;
#endif
    return err;

}