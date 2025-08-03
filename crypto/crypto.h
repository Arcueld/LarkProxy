#pragma once

#include <string>

namespace Crypto {
    std::string encrypt(const std::string& data, const std::string& key);
    
    std::string decrypt(const std::string& hex_data, const std::string& key);
    
    std::string toHexString(const std::string& input);
} 