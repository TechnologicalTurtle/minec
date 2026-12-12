module;
#include <iostream>
#include <bitset>
#include <map>

#include <boost/asio.hpp>
//
export module minec.net.connection;
export import minec.net.packet;
import minec.net.compression;
import minec.net.encryption;

boost::asio::io_context io_context;
std::thread run_context([](){ io_context.run(); });
boost::asio::io_context::work idle_work(io_context);

boost::asio::ip::tcp::resolver url_resolver(io_context);
export namespace minec
{
    enum connection_status
    {
        STATUS, LOGIN, CONFIGURATION, PLAY
    };

    template <typename T_callback_class>
    struct packet_callback_list
    {
        std::array<void(T_callback_class::*)(packet_buffer), 2> status_callbacks{};
        std::array<void(T_callback_class::*)(packet_buffer), 6> login_callbacks{};
        std::array<void(T_callback_class::*)(packet_buffer), 21> configuration_callbacks{};
        std::array<void(T_callback_class::*)(packet_buffer), 144> play_callbacks{};

        void handle(connection_status connection_status, T_callback_class* connection_parent, int packet_id, const packet_buffer& packet) const
        {
            void(T_callback_class::*callback)(packet_buffer) = nullptr;

            switch (connection_status)
            {
                case STATUS:
                    std::cerr << "STATUS: ";
                    callback = status_callbacks[packet_id];
                    break;
                case LOGIN:
                    std::cerr << "LOGIN: ";
                    callback = login_callbacks[packet_id];
                    break;
                case CONFIGURATION:
                    std::cerr << "CONFIGURATION: ";
                    callback = configuration_callbacks[packet_id];
                    break;
                case PLAY:
                    std::cerr << "PLAY state: ";
                    callback = play_callbacks[packet_id];
                    break;
            }

            if (callback != nullptr)
                (*connection_parent.*callback)(packet);
            else
            {
                std::cerr << "packet " << packet_id << " not implemented!\n";
                /*for (const auto byte : packet.buffer)
                    std::cerr << std::bitset<8>(byte) << ' ';
                std::cerr << '\n';*/
            }
        }

        packet_callback_list()
        {
            status_callbacks.fill(nullptr);
            login_callbacks.fill(nullptr);
            configuration_callbacks.fill(nullptr);
            play_callbacks.fill(nullptr);
        }
        packet_callback_list(
            std::map<short, void(T_callback_class::*)(packet_buffer)> defined_status_callbacks,
            std::map<short, void(T_callback_class::*)(packet_buffer)> defined_login_callbacks,
            std::map<short, void(T_callback_class::*)(packet_buffer)> defined_configuration_callbacks,
            std::map<short, void(T_callback_class::*)(packet_buffer)> defined_play_callbacks
        ): packet_callback_list()
        {
            for (auto [id, func] : defined_status_callbacks)
                status_callbacks[id] = func;
            for (auto [id, func] : defined_login_callbacks)
                login_callbacks[id] = func;
            for (auto [id, func] : defined_configuration_callbacks)
                configuration_callbacks[id] = func;
            for (auto [id, func] : defined_play_callbacks)
                play_callbacks[id] = func;
        }
    };

    template <typename T_parent>
    class connection: public std::enable_shared_from_this<connection<T_parent>>
    {
    private:
        boost::asio::ip::tcp::socket socket;
        const packet_callback_list<T_parent>* packet_callbacks;

        packet_buffer incoming_data{};

        size_t expected_packet_size = 0;
        packet_buffer new_packet{};

        void handle_new_packet(size_t bytes_transferred)
        {
            if (expected_packet_size == 0)
                expected_packet_size = incoming_data.read_var_int();
            // there could be problem with packet's size

            // calculate size of incoming packet data
            size_t incoming = std::min(bytes_transferred-incoming_data.pointer, expected_packet_size);

            new_packet.buffer.insert(new_packet.buffer.end(),
                incoming_data.get_pointer(), incoming_data.get_pointer()+incoming);

            incoming_data.pointer += incoming; expected_packet_size -= incoming;

            if (expected_packet_size == 0)
            {
                new_packet.pointer = 0;
                if (compression_threshold != -1)
                {
                    uint8_t data_length_val_length = -1;
                    size_t data_length = new_packet.read_var_int(nullptr, &data_length_val_length);
                    new_packet.buffer.erase(new_packet.buffer.begin(), new_packet.buffer.begin() + data_length_val_length);
                    if (data_length != 0)
                    {
                        std::vector<uint8_t> compressed = new_packet.buffer;
                        new_packet.buffer.clear();
                        decompress(compressed, new_packet.buffer);
                    }
                    new_packet.pointer = 0;
                }
                packet_callbacks->handle(status, parent, new_packet.read_var_int(), new_packet);

                new_packet.buffer.clear();
            }
        }
        void handle_read(std::error_code ec, size_t bytes_transferred)
        {
            if (ec)
            {
                std::cerr << "HANDLE_READ CAUGHT ERROR: " << ec.message() << '\n';
                return;
            }

            incoming_data.pointer = 0;
            if (bytes_transferred > 0)
            {
                do
                {
                    handle_new_packet(bytes_transferred);
                } while (incoming_data.pointer < bytes_transferred);
            }
            socket.async_read_some(boost::asio::buffer(incoming_data.buffer.data(), incoming_data.buffer.size()),
            [self = this->shared_from_this()](const boost::system::error_code& error, size_t bytes_transferred) {
                self->handle_read(error, bytes_transferred);
            });
        }
    public:
        T_parent* parent;

        connection_status status = LOGIN;
        size_t compression_threshold = -1;

        void send_packet(packet_buffer& packet, bool finalize = true)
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
        void start(const std::string& host_name)
        {
            auto endpoints = url_resolver.resolve("localhost", "25565");
            boost::asio::connect(socket, endpoints);

            incoming_data.buffer.resize(512);

            socket.async_read_some(boost::asio::buffer(incoming_data.buffer.data(), incoming_data.buffer.size()),
                [self = this->shared_from_this()](const boost::system::error_code& error, size_t bytes_transferred) {
                    self->handle_read(error, bytes_transferred);
                });
        }

        connection(T_parent* parent, const packet_callback_list<T_parent>* callbacks)
            :socket(io_context), parent(parent), packet_callbacks(callbacks) {
        }
    };
    namespace internal
    {
        void initialize_asio()
        {
            run_context.detach();
        }
    }
}