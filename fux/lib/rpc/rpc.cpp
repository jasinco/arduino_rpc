#include "rpc.hpp"
#include <string.h>

#ifdef _HOST_
#include "stdio.h"
#endif


/*
A STREAM type Reponse packet
pad status a byte like(0x0 ack,0xff resend), and use mean to decide 
*/

uint16_t crc16 (const uint8_t * data, size_t length)
{
    //https://arxiv.org/abs/1009.5949
    uint16_t A=0, crc = 0;
    for (size_t i = 0; i < length; i++)
    {
        A = (crc >> 8) ^ data[i];
        crc = (A << 2) ^ (A << 1) ^ A ^ (crc << 8);
    }
    return crc;
}

Transceiver::Transceiver(dataflow flush, dataflow receive, void (**functions)(void),uint16_t &functions_len,bool async):_flush(flush),_receive(receive),_functions(functions),_functions_len(functions_len),_async(async){
    _tx.start = 0xaa;
    memset(_tx.data, 0, 32 * sizeof(uint8_t));
}
void Transceiver::recv(bool *subloop_success){
    if (!_async){
        _receive((uint8_t *)&_rx, sizeof(_rx));
    }

    // handle byte shift
    uint8_t *shift = (uint8_t*)memchr(&_rx, 0xaa, sizeof(_rx));
    uint8_t diff = shift - (uint8_t *)&_rx;
    if (diff!=0 && shift != NULL){
        memmove(&_rx, shift, sizeof(_rx) - diff);
        #ifdef _HOST_
        printf("rx:%p 0xaa:%p diff:%d recvptr:%p\n", &_rx,shift, diff, shift+ sizeof(_rx) - diff);
        for (uint8_t i = 0; i< sizeof(packet_t)/sizeof(uint8_t);i++){
            printf("%2x ", ((uint8_t *)&_rx)[i]);
        }
        printf("\n");
        #endif
        _receive((uint8_t*)&_rx + sizeof(_rx) - diff, diff);
        #ifdef _HOST_
        for (uint8_t i = 0; i< sizeof(packet_t)/sizeof(uint8_t);i++){
            printf("%2x ", ((uint8_t *)&_rx)[i]);
        }
        printf("\n");
        #endif
    }
    bool crc_check = _rx.crc == pkt_hash(_rx);
    
    // stream crc check and resend tech
    if (!(_rx.type & 0x80)){
        if (subloop_success){
            *subloop_success = _rx.crc == pkt_hash(_rx);
            return;
        }
        if (crc_check){
            _async = false;
            static uint8_t resend_mech = 0xff;
            for (uint_fast8_t i =0;i<3;i++){
                _flush(&resend_mech,1);
                recv(&crc_check);
                if (crc_check){
                    break;
                }
            }
            _async = true;
        }  
        // stream success response
        static uint8_t success = 0x0;
        _flush(&success,1);
    }
    if (crc_check && (_rx.type &0x7f) < _functions_len){
        _functions[_rx.type & 0x7f]();
    }
}

void Transceiver::send(bool datagram, uint8_t function)
{
    _tx.type = datagram << 7 | (function & 0x7f);
    _tx.id+=1;
    _tx.crc = pkt_hash(_tx);
    _flush((uint8_t*)&_tx, sizeof(_tx));
    if (!datagram){
        for(uint_fast8_t i =0;i<3;i++){
            uint8_t response = 0;
            _receive(&response,1);
            if (__builtin_popcount(response)>=4){
                _flush((uint8_t*)&_tx, sizeof(_tx));
            }else{
                break;
            }
        }
    }
}

uint16_t  Transceiver::pkt_hash(packet_t &pkt){
    return crc16((uint8_t*)&pkt, sizeof(packet_t) - sizeof(uint16_t));
}