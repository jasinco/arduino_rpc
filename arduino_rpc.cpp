#include <iostream>
#include "rpc.hpp"
#include "winserial.hpp"
#include <stdio.h>

#define PROJECT_NAME "arduino_rpc"

void reset(){
    std::cout << "reset" <<std::endl;
}

typedef void (*fptr)(void);
fptr functions[] = {
    reset
};
uint16_t functions_len = sizeof(functions)/sizeof(fptr);

uint16_t all_acc = 0;
uint16_t wrong_acc = 0;
uint8_t previous_id = 0;

size_t rpc_sync_tx(uint8_t *data, uint16_t length){
    if (length == 1 && (*data)==0xff){
        std::cout << "Resend"<<std::endl;
    }
    return port.write_some(asio::buffer(data, length));
}
size_t rpc_sync_rx(uint8_t *data, uint16_t length){
    if (length < 37){
        std::cout << "Shift" << std::endl;
    }
    return port.read_some(asio::buffer(data, length));
}

Transceiver txrx(rpc_sync_tx, rpc_sync_rx, functions, functions_len, true );

void rpc_read_handler(
  const asio::error_code& error, // Result of operation.
  std::size_t bytes_transferred // Number of bytes read.
){
    if (error){
        std::cout << error.value() << "  "<< error.message();
    port.async_read_some(asio::buffer(&txrx._rx, sizeof(packet_t)), rpc_read_handler);
    }
    printf("RPCRecv %2x %2x %2x\n", txrx._rx.type, txrx._rx.id, txrx._rx.crc);
    txrx.recv();
    all_acc += 1;
    wrong_acc = txrx.pkt_hash(txrx._rx) == txrx._rx.crc?wrong_acc:wrong_acc+1;
    if (txrx._rx.type ==0 || txrx.pkt_hash(txrx._rx) != txrx._rx.crc){
            printf("\n");
        for (uint8_t i = 0; i< sizeof(packet_t)/sizeof(uint8_t);i++){
            printf("%x ", ((uint8_t *)&txrx._rx)[i]);
        }
            printf("\n");
    }

    if (all_acc == 0x100*3){
            printf("online percent: %lf %lld", (all_acc-wrong_acc)/(double)all_acc, wrong_acc);
    }else
    port.async_read_some(asio::buffer(&txrx._rx, sizeof(packet_t)), rpc_read_handler);
}


int main(int argc, char **argv) {
    try{
        init_com();
    }catch(asio::system_error err){
        std::cout <<err.what();
    }
    if (argc != 1) {
        std::cout << argv[0] << " takes no arguments.\n";
        return 1;
    }
    std::cout << "Opened COM Suc" <<std::endl;
    asio::signal_set signals(ioctx,SIGINT, SIGTERM);
    signals.async_wait(
        [&](std::error_code /*ec*/, int /*signo*/)
        {
            printf("online percent: %lf %lld", (all_acc-wrong_acc)/(double)all_acc, wrong_acc);
          ioctx.stop();
        });

    port.async_read_some(asio::buffer(&txrx._rx, sizeof(packet_t)), rpc_read_handler);
    ioctx.run();
    return 0;
}
