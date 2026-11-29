#ifndef PACKET_H
#define PACKET_H

#include <stdint.h>
#include <string.h>

#define PKT_BEACON 1u

typedef struct {
    uint8_t type; // beacon or otherwise
    uint8_t src; // source, who tx this packet
    uint8_t origin; // who created the packet
    uint8_t seq; // origin's sequence numbers
    uint8_t data[4]; // timestamp in the sync phase
} pkt_t;

//check during compilations
_Static_assert(sizeof(pkt_t) == 8, "pkt_t must be 8 bytes");

// timestamp (us) stored in data[4], memcpy avoids alignment problem

static inline void pkt_set_time(pkt_t *p, uint32_t t){
    memcpy(p->data, &t, 4);
}
static inline uint32_t pkt_get_time(const pkt_t *p) {
    uint32_t t;
    memcpy(&t, p->data, 4);
    return t;
}

#define NRF24_PAYLOAD_LEN ((uint8_t)sizeof(pkt_t))


#endif