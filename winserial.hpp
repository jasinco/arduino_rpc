#pragma once
#include <iostream>
#include <asio.hpp>

const char *COM_PORT = "COM3";

asio::io_context ioctx;
asio::serial_port port(ioctx);
void init_com()
{
    port.open(COM_PORT);
   port.set_option(asio::serial_port_base::baud_rate(74880));
   port.set_option(asio::serial_port_base::character_size(8));
   port.set_option(asio::serial_port_base::parity(asio::serial_port_base::parity::none));
   port.set_option(asio::serial_port_base::stop_bits(asio::serial_port_base::stop_bits::one));
   port.set_option(asio::serial_port_base::flow_control(asio::serial_port_base::flow_control::none));
}