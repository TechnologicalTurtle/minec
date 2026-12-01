#pragma once

#include <boost/asio.hpp>

#include "packet.hpp"

namespace minec
{
    class player;
    struct packet_callback_list
    {
        std::array<void(*)(player*, int, packet_buffer), 2> status_callbacks;
        std::array<void(*)(player*, int, packet_buffer), 6> login_callbacks;
        std::array<void(*)(player*, int, packet_buffer), 21> configuration_callbacks;
        std::array<void(*)(player*, int, packet_buffer), 144> play_callbacks;
    };

    class connection: public std::enable_shared_from_this<connection>
    {
    private:
        boost::asio::ip::tcp::socket socket;

        packet_buffer incoming_data;

        size_t expected_packet_size = 0;
        packet_buffer new_packet;
        void handle_new_packet(size_t bytes_transferred);
        void handle_read(std::error_code ec, size_t bytes_transferred);
    public:
        size_t compression_threshold = -1;

        void send_packet(packet_buffer& packet, bool finalize = true);

        void start(const std::string& host_name);

        connection();
    };
    namespace internal
    {
        void initialize_asio();
    }
}