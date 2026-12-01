#pragma once
#include <cstdint>
#include <vector>

#define COMPRESSION_CHUNK 255
bool compress(std::vector<uint8_t>& input, std::vector<uint8_t>& compressed);
bool decompress(std::vector<uint8_t>& compressed, std::vector<uint8_t>& decompressed);
