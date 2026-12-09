#include "include/minec.hpp"
#include <iostream>
#include <bitset>

#include <boost/asio.hpp>

#include "include/net/connection.hpp"
using namespace boost;
int main()
{
    std::string server = "localhost";

    minec::internal::initialize_asio();
    auto connection = std::make_shared<minec::connection>(minec::connection());
    connection->start(server);

    // OUT
    minec::packet_buffer handshake(0x00);
    handshake.write_var_int(777); // protocol version
    handshake.write_string(server); // server address
    handshake.write_number<short>(25565); // port (25565 as usual)
    handshake.write_var_int(2); // intention LOGIN

    minec::packet_buffer login_start(0x00);
    login_start.write_string("test_bot"); // username
    login_start.write_uuid("4fed868c680c4fc28006e12e577c688d"); // uuid

    connection->send_packet(handshake);
    connection->send_packet(login_start);

    std::this_thread::sleep_for(std::chrono::operator ""ms(5000));
    std::cerr << "bye\n";
}