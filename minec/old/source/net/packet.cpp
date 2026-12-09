#include <boost/asio.hpp>

#include "include/net/packet.hpp"
#include "include/net/compression.hpp"

using namespace boost;
namespace minec
{
    std::vector<uint8_t>::const_iterator packet_buffer::get_pointer()
    {
        return buffer.begin() + pointer;
    }

    void packet_buffer::write(uint8_t val, size_t& where, bool insert)
    {
        if (insert)
        {
            buffer.insert(buffer.begin()+where, val);
            where++;
        }
        else
            buffer.push_back(val);
    }

    void packet_buffer::write_some(asio::ip::tcp::socket& socket, system::error_code& ec)
    {
        socket.write_some(asio::buffer(buffer.data(), buffer.size()), ec);
    }
    void packet_buffer::prep_and_send(asio::ip::tcp::socket& socket, system::error_code& ec, size_t compression_threshold)
    {
        finalize(compression_threshold);
        write_some(socket, ec);
    }

    void packet_buffer::finalize(size_t compression_threshold)
    {
        if (compression_threshold != -1)
        {
            size_t data_length = buffer.size();
            if (data_length >= compression_threshold)
            {
                std::vector<uint8_t> input = buffer;
                compress(input, buffer);
                write_var_int(data_length, 0);
            }
            else
                write_var_int(0, 0);
        }
        write_var_int(buffer.size(), 0);
    }

    void packet_buffer::write_var_int(unsigned int value, size_t where)
    {
        const bool insert = where != -1;
        if (value == 0) write(0, where, insert);
        for (int i = 0; i < 5 && value > 0; ++i)
        {
            // get last 7 bits of value
            uint8_t current = value & 127;
            // scrape them from value
            value >>= 7;
            // add non-end flag
            if (value > 0)
                current |= 128;
            write(current, where, insert);
        }
    }

    void packet_buffer::write_byte_arr(const std::vector<uint8_t>& arr, size_t where)
    {
        const bool insert = where != -1;
        // foo-len prefix
        write_var_int(arr.size(), where);

        // copy 'arr' to the 'buffer'
        for (const auto c : arr) write(c, where, insert);
    }
    void packet_buffer::write_string(const std::string& str, size_t where)
    {
        std::vector<unsigned char> serv(str.begin(), str.end());
        write_byte_arr(serv, where);
    }

    void packet_buffer::write_uuid(const std::string& uuid, size_t where)
    {
        const bool insert = where != -1;
        auto get_char_val = [](char in)
        {
            //        0           9
            if (in >= 48 && in <= 57)
                return in - 48;
            //        a           f
            if (in >= 97 && in <= 102)
                return in - 87;
            //        A           F
            if (in >= 65 && in <= 70)
                return in - 55;
            throw std::invalid_argument(std::string("got unexpected character '") + in + "' outside of {0,1,2,3,4,5,6,7,8,9,a,b,c,d,e,f,A,B,C,D,E,F}");
        };

        for (int i = 0; i < uuid.size(); i+=2) write(get_char_val(uuid[i])*16 + get_char_val(uuid[i+1]), where, insert);
    }

    unsigned int packet_buffer::read_var_int(bool* success, uint8_t* size)
    {
        unsigned int value = 0;
        int i = 0;
        for (; i < 5; ++i)
        {
            if (i >= buffer.size())
            {
                if (success != nullptr)
                    *success = false;
                else
                    throw std::out_of_range("var_int didn't end (at least before end of buffer && no 'success' variable was set)");
                return -1;
            }

            // load i-th byte of source
            const uint8_t current = buffer[pointer + i];

            // add that byte (without end flag) to beginning of value
            value |= (current & 127) << 7*i;
            if (!(current >> 7))
                break;
        }
        if (i >= 5)
        {
            if (success != nullptr)
                *success = false;
            else
                throw std::out_of_range("var_int was probably longer than maximum of 5 bytes (and no 'success' variable was set)");
            return -1;
        }
        if (size != nullptr) *size = i + 1;
        if (success != nullptr) *success = true;
        pointer = pointer + i + 1;
        return value;
    }

    std::vector<uint8_t> packet_buffer::read_byte_arr()
    {
        unsigned int len = read_var_int();

        std::vector<unsigned char> ret;
        ret.reserve(len);
        for (int i = 0; i < len; ++i)
        {
            if (i >= buffer.size()) throw std::out_of_range("byte array reportedly out of range");
            ret.push_back(buffer[pointer + i]);
        }

        pointer = pointer + len;
        return ret;
    }
    std::string packet_buffer::read_string()
    {
        std::vector<unsigned char> arr = read_byte_arr();
        return {arr.begin(), arr.end()};
    }
    vec3i packet_buffer::read_position()
    {
        auto raw_pos = read_number<unsigned long long>();
        return vec3i{static_cast<int>(raw_pos>>38), static_cast<int>(raw_pos<<52>>52), static_cast<int>(raw_pos<<26>>38)};
    }

    packet_buffer packet_buffer::receive(asio::ip::tcp::socket& socket, system::error_code& ec, size_t compression_threshold, bool encrypted, aes_encrypter* that_thing)
    {
        packet_buffer response;
        bool success = false; size_t expected_sz = -1;
        std::vector<uint8_t> new_byte(1);
        while (!success)
        {
            asio::read(socket, asio::buffer(&new_byte[new_byte.size()-1], 1), asio::transfer_exactly(1), ec);

            if (encrypted)
                response.buffer.push_back(that_thing->decrypt(new_byte)[0]);
            else
                response.buffer.push_back(new_byte[0]);

            expected_sz = response.read_var_int(&success);
            response.pointer = 0;
        }
        response.buffer.resize(expected_sz);
        asio::read(socket, asio::buffer(response.buffer.data(), response.buffer.size()), asio::transfer_exactly(expected_sz), ec);

        if (encrypted)
            response.buffer = that_thing->decrypt(response.buffer);

        if (compression_threshold != -1)
        {
            uint8_t data_length_val_length = -1;
            size_t data_length = response.read_var_int(nullptr, &data_length_val_length);
            response.buffer.erase(response.buffer.begin(), response.buffer.begin() + data_length_val_length);
            if (data_length != 0)
            {
                std::vector<uint8_t> compressed = response.buffer;
                response.buffer.clear();
                decompress(compressed, response.buffer);
            }
            response.pointer = 0;
        }

        return response;
    }

    packet_buffer::packet_buffer(unsigned int packet_id)
    {
        write_var_int(packet_id);
    }
}