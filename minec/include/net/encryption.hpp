#pragma once
#include <string>
#include <vector>

#include <openssl/evp.h>

namespace minec {
    struct RSA_encryption_keys
    {
        RSA* private_key;
        std::string public_key;
        std::string public_key_signature;
    };

    class aes_encrypter
    {
    public:
        EVP_CIPHER_CTX* encryption_context = nullptr;
        EVP_CIPHER_CTX* decryption_context = nullptr;

        unsigned int blocksize = 0;
    public:
        void init(const std::vector<uint8_t>& pub_key,
            const std::vector<uint8_t>& v_token, const std::vector<uint8_t>& raw_shared_secret,
            std::vector<uint8_t>& encrypted_shared_secret, std::vector<uint8_t>& encrypted_vtoken);

        std::vector<uint8_t> encrypt(const std::vector<uint8_t>& input);
        std::vector<uint8_t> decrypt(const std::vector<uint8_t>& input);
    };
}
