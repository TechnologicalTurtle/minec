#include "include/net/encryption.hpp"

#include <openssl/evp.h>
#include <openssl/aes.h>
#include <openssl/x509.h>

namespace minec
{
    void aes_encrypter::init(const std::vector<uint8_t>& pub_key,
        const std::vector<uint8_t>& v_token, const std::vector<uint8_t>& raw_shared_secret,
        std::vector<uint8_t>& encrypted_shared_secret, std::vector<uint8_t>& encrypted_vtoken)
    {
        const unsigned char* pub_key_ptr = pub_key.data();

        RSA* rsa = d2i_RSA_PUBKEY(nullptr, &pub_key_ptr, static_cast<long>(pub_key.size()));

        int rsa_size = RSA_size(rsa);

        encrypted_shared_secret.resize(rsa_size);
        RSA_public_encrypt(16, raw_shared_secret.data(), encrypted_shared_secret.data(), rsa, RSA_PKCS1_PADDING);

        encrypted_vtoken.resize(rsa_size);
        RSA_public_encrypt(static_cast<int>(v_token.size()), v_token.data(), encrypted_vtoken.data(), rsa, RSA_PKCS1_PADDING);

        RSA_free(rsa);


        if (encryption_context != nullptr)
        {
            EVP_CIPHER_CTX_free(encryption_context);
            encryption_context = nullptr;
        }
        encryption_context = EVP_CIPHER_CTX_new();
        EVP_EncryptInit_ex(encryption_context, EVP_aes_128_cfb8(), nullptr, raw_shared_secret.data(), raw_shared_secret.data());

        if (decryption_context != nullptr)
        {
            EVP_CIPHER_CTX_free(decryption_context);
            decryption_context = nullptr;
        }
        decryption_context = EVP_CIPHER_CTX_new();
        EVP_DecryptInit_ex(decryption_context, EVP_aes_128_cfb8(), nullptr, raw_shared_secret.data(), raw_shared_secret.data());

        blocksize = EVP_CIPHER_block_size(EVP_aes_128_cfb8());
    }

    std::vector<uint8_t> aes_encrypter::encrypt(const std::vector<uint8_t>& input)
    {
        std::vector<uint8_t> output;
        int size = 0;

        output.resize(input.size() + blocksize);
        EVP_EncryptUpdate(encryption_context, output.data(), &size, input.data(), static_cast<int>(input.size()));
        output.resize(size);

        return output;
    }
    std::vector<uint8_t> aes_encrypter::decrypt(const std::vector<uint8_t>& input)
    {
        std::vector<uint8_t> output;
        int size = 0;

        output.resize(input.size() + blocksize);
        EVP_DecryptUpdate(decryption_context, output.data(), &size, input.data(), static_cast<int>(input.size()));
        output.resize(size);

        return output;
    }
}
