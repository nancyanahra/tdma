#ifndef SYNC_H
#define SYNC_H

#include <stdint.h>


// network time (microseconds), wraps back to 0 every 71.6 min
uint32_t sync_now_us(void);

void sync_init(uint8_t node_id);
//local clock (tim2) without offset
uint32_t sync_local_us(void);

// called when a beacon arrives, where ts is the senders time in the packet
// rx local = local clock when noticed
// returns how wrong the network time was before the correction in us
int32_t sync_on_beacon(uint32_t ts, uint32_t rx_local);

#endif /* SYNC_H */