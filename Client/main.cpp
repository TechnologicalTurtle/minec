#include <bitset>
#include <iostream>
import minec.net.packet;

int main()
{
    minec::packet_buffer packet(0x0);
    packet.write_string("aaaAAAaAa");
    for (auto aaa : packet.buffer) {
        std::cerr << std::bitset<8>(aaa) << ' ';
    }
}