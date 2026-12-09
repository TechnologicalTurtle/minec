#pragma once
#include <vector>
#include <cstdint>

#include <boost/asio.hpp>

#include "include/types.hpp"
#include "include/net/encryption.hpp"

namespace minec {
    class packet_buffer
    {
    private:
        void write(uint8_t val, size_t& where, bool insert);
    public:
        std::vector<uint8_t> buffer;
        size_t pointer = 0;
        std::vector<uint8_t>::const_iterator get_pointer();

        void write_some(boost::asio::ip::tcp::socket& socket, boost::system::error_code& ec);
        void prep_and_send(boost::asio::ip::tcp::socket& socket, boost::system::error_code& ec, size_t compression_threshold = -1);

        void finalize(size_t compression_threshold = -1);

        void write_var_int(unsigned int value, size_t where = -1);

        void write_byte_arr(const std::vector<uint8_t>& arr, size_t where = -1);
        void write_string(const std::string& str, size_t where = -1);

        template <typename T>
        void write_number(std::enable_if<true, T>::type value, size_t where = -1)
        {
            size_t icpy = where;
            for (int i = sizeof(T); i > 0; --i)
            {
                uint8_t current = value >> ((sizeof(T)-1)*8);
                value = value << 8;

                write(current, icpy, where != -1);
            }
        }

        // expects uuid to be 32-char long HEX-number f. e. "069a79f444e94726a5befca90e38aaf5"
        void write_uuid(const std::string& uuid, size_t where = -1);

        unsigned int read_var_int(bool* success = nullptr, uint8_t* size = nullptr);

        std::vector<uint8_t> read_byte_arr();
        std::string read_string();

        template <typename T>
        T read_number()
        {
            T value;
            size_t i = pointer;
            for (; i < pointer+sizeof(T); ++i)
            {
                value = (value << 8) | buffer[i];
            }
            pointer = i;
            return value;
        }
        vec3i read_position();

        static packet_buffer receive(boost::asio::ip::tcp::socket& socket, boost::system::error_code& ec, size_t compression_threshold = -1, bool encrypted = true, aes_encrypter* that_thing = nullptr);

        packet_buffer() = default;
        packet_buffer(unsigned int packet_id);
    };
}