#include <iostream>
#include <thread>

import minec.net.connection;
import minec.player;

int main()
{
    minec::internal::initialize_asio();

    std::string server = "localhost";
    minec::player player(server, "test_bot");

    std::this_thread::sleep_for(std::chrono::operator ""ms(5000));
    std::cerr << "bye\n";
}