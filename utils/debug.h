#pragma once

#include <iostream>
#include <string>
#include <vector> 

#ifdef _DEBUG
    #define DEBUG_MODE 1
#else
    #define DEBUG_MODE 0
#endif

class DebugPrint {
public:
    static void debug(const std::string& message) {
        if (DEBUG_MODE) {
            std::cout << "[DEBUG] " << message << std::endl;
        }
    }
    
    static void debug(const std::string& prefix, const std::string& message) {
        if (DEBUG_MODE) {
            std::cout << "[DEBUG][" << prefix << "] " << message << std::endl;
        }
    }
    
    static void error(const std::string& message) {
        if (DEBUG_MODE) {
            std::cerr << "[ERROR] " << message << std::endl;
        }
    }
    
    static void error(const std::string& prefix, const std::string& message) {
        if (DEBUG_MODE) {
            std::cerr << "[ERROR][" << prefix << "] " << message << std::endl;
        }
    }
    
    static void warning(const std::string& message) {
        if (DEBUG_MODE) {
            std::cout << "[WARNING] " << message << std::endl;
        }
    }
    
    static void warning(const std::string& prefix, const std::string& message) {
        if (DEBUG_MODE) {
            std::cout << "[WARNING][" << prefix << "] " << message << std::endl;
        }
    }
    
    static void info(const std::string& message) {
        if (DEBUG_MODE) {
            std::cout << "[INFO] " << message << std::endl;
        }
    }
    
    static void info(const std::string& prefix, const std::string& message) {
        if (DEBUG_MODE) {
            std::cout << "[INFO][" << prefix << "] " << message << std::endl;
        }
    }
    
    
    static void request(const std::string& url, const std::vector<std::string>& headers, const std::string& body) {
        if (DEBUG_MODE) {
            std::cout << "[DEBUG][REQUEST] URL: " << url << std::endl;
            std::cout << "[DEBUG][REQUEST] Headers:" << std::endl;
            for (const auto& h : headers) {
                std::cout << "  " << h << std::endl;
            }
            std::cout << "[DEBUG][REQUEST] Body: " << body << std::endl;
        }
    }
};

#define DEBUG_PRINT(msg) DebugPrint::debug(msg)
#define DEBUG_PRINT_PREFIX(prefix, msg) DebugPrint::debug(prefix, msg)
#define ERROR_PRINT(msg) DebugPrint::error(msg)
#define ERROR_PRINT_PREFIX(prefix, msg) DebugPrint::error(prefix, msg)
#define INFO_PRINT(msg) DebugPrint::info(msg)
#define INFO_PRINT_PREFIX(prefix, msg) DebugPrint::info(prefix, msg) 
#define WARNING_PRINT(msg) DebugPrint::warning(msg)
#define WARNING_PRINT_PREFIX(prefix, msg) DebugPrint::warning(prefix, msg) 