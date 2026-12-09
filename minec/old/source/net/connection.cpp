#include "include/net/connection.hpp"

#include <iostream>
#include <bitset>
#include <zlib.h>

static boost::asio::io_context io_context;
static std::thread run_context([](){ io_context.run(); });
static boost::asio::io_context::work idle_work(io_context);

static boost::asio::ip::tcp::resolver url_resolver(io_context);

namespace minec
{
    void connection::handle_new_packet(size_t bytes_transferred)
    {
        if (expected_packet_size == 0)
            expected_packet_size = incoming_data.read_var_int();
            // there could be problem with packet's size

        // calculate size of incoming packet data
        size_t incoming = std::min(bytes_transferred-incoming_data.pointer, expected_packet_size);

        std::cerr << "<" << incoming_data.pointer << " - " << incoming_data.pointer+incoming << ">\n";
        new_packet.buffer.insert(new_packet.buffer.end(),
            incoming_data.get_pointer(), incoming_data.get_pointer()+incoming);

        incoming_data.pointer += incoming; expected_packet_size -= incoming;

        if (expected_packet_size == 0)
        {
            std::cerr << "NEW PACKED FINISHED LOADING: (" << new_packet.buffer.size() << ")\n\t";
            for (const auto aaa : new_packet.buffer)
                std::cerr << std::bitset<8>(aaa) << ' ';
            std::cerr << '\n';
            new_packet.buffer.clear();
        }
    }

    void connection::handle_read(std::error_code ec, size_t bytes_transferred)
    {
        if (ec)
        {
            std::cerr << "HANDLE_READ CAUGHT ERROR: " << ec.message() << '\n';
            return;
        }

        incoming_data.pointer = 0;
        if (bytes_transferred > 0)
        {
            std::cerr << "NEW DATA (" << bytes_transferred << ")\n";
            do
            {
                handle_new_packet(bytes_transferred);
            } while (incoming_data.pointer < bytes_transferred);
        }
        socket.async_read_some(boost::asio::buffer(incoming_data.buffer.data(), incoming_data.buffer.size()),
        [self = shared_from_this()](const boost::system::error_code& error, size_t bytes_transferred) {
            self->handle_read(error, bytes_transferred);
        });
    }

    void connection::send_packet(packet_buffer& packet, bool finalize)
    {
        if (finalize) packet.finalize(compression_threshold);
        socket.async_write_some(boost::asio::buffer(packet.buffer.data(), packet.buffer.size()),
            [](std::error_code err, size_t written_bytes) {
                if (err)
                {
                    std::cerr << "FAILED TO WRITE PACKET_BUFFER; " << err.message() << '\n';
                }
            });
    }

    void connection::start(const std::string& host_name)
    {
        boost::system::error_code ec;
        boost::asio::connect(socket, url_resolver.resolve(host_name, "25565"));
        if (ec)
        {
            std::cerr << "BAD BAD BAD\n";
            throw std::exception();
        }

        shared_from_this();
        incoming_data.buffer.resize(512);
        socket.async_read_some(boost::asio::buffer(incoming_data.buffer.data(), incoming_data.buffer.size()),
            [self = shared_from_this()](const boost::system::error_code& error, size_t bytes_transferred) {
                self->handle_read(error, bytes_transferred);
            });
    }
    connection::connection()
        :socket(io_context) {
    }

    void internal::initialize_asio()
    {
        run_context.detach();
    }
}