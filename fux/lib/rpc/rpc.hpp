#pragma once
#include <stdint.h>
#include <stddef.h>

extern "C"
{
    #pragma pack(1)
    struct packet
    {
        uint8_t start;
        uint8_t type;
        uint8_t id;
        uint8_t data[32];
        uint16_t crc;
    };
    #pragma pack()

    typedef struct packet packet_t;
    extern void (*functions[])(void);
    extern uint16_t functions_len;
    typedef size_t (*dataflow)(uint8_t *data, uint16_t length);
}

class Transceiver{
    private:
    dataflow _flush,_receive;
    
    void (**_functions)(void);
    uint16_t _functions_len;
    bool _async = false;
    public:
    packet_t _rx,_tx;
    Transceiver(dataflow flush, dataflow receive, void (**_functions)(void), uint16_t &_functions_len, bool async = false);
    void recv(bool *subloop_success = nullptr);
    void send(bool datagram, uint8_t function);
    uint16_t pkt_hash(packet_t &pkt);
};