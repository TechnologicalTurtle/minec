module;
#include <vector>
#include <cstdint>
#include <string>
#include <stdexcept>
#include <boost/asio/ip/tcp.hpp>

// provides wrapper for vector<uint8_t> which allows you to easily read and write packets
export module minec.net.packet;
export import minec.types;
import minec.net.compression;
import minec.net.encryption;

export namespace minec
{
    // wrapper for vector<uint8_t> which allows you to easily read and write packets
    class packet_buffer
    {
    private:
        void write(uint8_t val, size_t& where, bool insert)
        {
            if (insert)
            {
                buffer.insert(buffer.begin()+where, val);
                where++;
            }
            else
                buffer.push_back(val);
        }
    public:
        std::vector<uint8_t> buffer;
        size_t pointer = 0;
        std::vector<uint8_t>::const_iterator get_pointer()
        {
            return buffer.begin() + pointer;
        }

        void finalize(size_t compression_threshold = -1)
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

        void write_var_int(unsigned int value, size_t where = -1)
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

        void write_byte_arr(const std::vector<uint8_t>& arr, size_t where = -1)
        {
            const bool insert = where != -1;
            // foo-len prefix
            write_var_int(arr.size(), where);

            // copy 'arr' to the 'buffer'
            for (const auto c : arr) write(c, where, insert);
        }
        void write_string(const std::string& str, size_t where = -1)
        {
            std::vector<unsigned char> serv(str.begin(), str.end());
            write_byte_arr(serv, where);
        }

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
        void write_uuid(const std::string& uuid, size_t where = -1)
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

        unsigned int read_var_int(bool* success = nullptr, uint8_t* size = nullptr)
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

        std::vector<uint8_t> read_byte_arr()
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
        std::string read_string()
        {
            std::vector<unsigned char> arr = read_byte_arr();
            return {arr.begin(), arr.end()};
        }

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
        vec3i read_position()
        {
            auto raw_pos = read_number<unsigned long long>();
            return vec3i{static_cast<int>(raw_pos>>38), static_cast<int>(raw_pos<<52>>52), static_cast<int>(raw_pos<<26>>38)};
        }

        packet_buffer() = default;
        packet_buffer(unsigned int packet_id)
        {
            write_var_int(packet_id);
        }
    };
}