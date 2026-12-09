module;
#include <cstdint>
#include <vector>
#include <string>
#include <iostream>

#include <zlib.h>

// Unit adding basic zlib compression functionality
export module minec.net.compression;

#define COMPRESSION_CHUNK 255

std::string get_zlib_error(int err)
{
    switch (err)
    {
        case Z_OK:
            return "zlib_error: no error";
        case Z_STREAM_ERROR:
            return "zlib_error: invalid compression level";
        case Z_DATA_ERROR:
            return "zlib_error: invalid or incomplete deflate data";
        case Z_MEM_ERROR:
            return "zlib_error: out of memory";
        case Z_VERSION_ERROR:
        case Z_NEED_DICT:
            err = Z_DATA_ERROR;
        default:
            return "zlib_error: unknown error " + std::to_string(err);
    }
}
export namespace minec
{
    bool compress(std::vector<uint8_t>& input, std::vector<uint8_t>& compressed)
    {
        int err;
        z_stream strm;

        // initialize compression
        strm.zalloc = Z_NULL;
        strm.zfree = Z_NULL;
        strm.opaque = Z_NULL;
        err = deflateInit(&strm, Z_DEFAULT_COMPRESSION);
        if (err != Z_OK)
        {
            std::cerr << get_zlib_error(err) << '\n';
            return false;
        }

        // compress
        strm.avail_in = input.size();
        strm.next_in = &input[0];

        do
        {
            strm.avail_out = COMPRESSION_CHUNK;
            compressed.resize(compressed.size() + COMPRESSION_CHUNK);
            strm.next_out = &compressed[compressed.size() - COMPRESSION_CHUNK];

            // deflates CHUNK of bytes from strm;
            // Z_FINISH is used as we call deflate only once
            err = deflate(&strm, Z_FINISH);
            if (err == Z_STREAM_ERROR)
            {
                std::cerr << get_zlib_error(err) << '\n';
                return false;
            }
        } while (strm.avail_out == 0);
        deflateEnd(&strm);
        compressed.resize(compressed.size() - strm.avail_out);
        return true;
    }
    bool decompress(std::vector<uint8_t>& compressed, std::vector<uint8_t>& decompressed)
    {
        int err;
        z_stream strm;

        // initialize decompression
        strm.zalloc = Z_NULL;
        strm.zfree = Z_NULL;
        strm.opaque = Z_NULL;
        err = inflateInit(&strm);
        if (err != Z_OK)
        {
            std::cerr << get_zlib_error(err) << '\n';
            return false;
        }

        // decompress
        strm.avail_in = compressed.size();
        strm.next_in = &compressed[0];

        do {
            strm.avail_out = COMPRESSION_CHUNK;
            decompressed.resize(decompressed.size() + COMPRESSION_CHUNK);
            strm.next_out = &decompressed[decompressed.size()-COMPRESSION_CHUNK];
            err = inflate(&strm, Z_NO_FLUSH);
            if (err == Z_STREAM_ERROR)
            {
                std::cerr << get_zlib_error(err) << '\n';
                return false;
            }
            switch (err)
            {
                case Z_NEED_DICT:
                    err = Z_DATA_ERROR;
                case Z_DATA_ERROR:
                case Z_MEM_ERROR:
                    (void)inflateEnd(&strm);
                    std::cerr << get_zlib_error(err) << '\n';
                    return false;
                default:
                    break;
            }
        } while (strm.avail_out == 0);
        inflateEnd(&strm);
        decompressed.resize(decompressed.size() - strm.avail_out);

        return true;
    }
}