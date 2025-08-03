#include "crypto.h"
#include <sstream>
#include <iomanip>

namespace Crypto {
    std::string encrypt(const std::string& data, const std::string& key) {
        std::string result = data;
        for (size_t i = 0; i < data.length(); i++) {
            result[i] = data[i] ^ key[i % key.length()];
        }
        return result;
    }

    std::string decrypt(const std::string& hex_data, const std::string& key) {
        std::string encrypted_data;
        for (size_t i = 0; i < hex_data.length(); i += 2) {
            std::string byteString = hex_data.substr(i, 2);
            char byte = (char)strtol(byteString.c_str(), nullptr, 16);
            encrypted_data += byte;
        }
        
        std::string result = encrypted_data;
        for (size_t i = 0; i < encrypted_data.length(); i++) {
            result[i] = encrypted_data[i] ^ key[i % key.length()];
        }
        return result;
    }

    std::string toHexString(const std::string& input) {
        std::stringstream ss;
        ss << std::hex << std::uppercase;
        for (unsigned char c : input) {
            ss << std::setw(2) << std::setfill('0') << static_cast<int>(c);
        }
        return ss.str();
    }
} 