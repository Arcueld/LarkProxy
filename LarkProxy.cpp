#include "requests/requests.h"
#include "proxy/proxy.h"
#include "feishu/feishu_api.h"
#include "utils/debug.h"
#include "LarkProxy.h"
#include <iostream>
#include <string>
#include <thread>



bool LarkProxy::startProxyServer(int port,
    const std::string& app_id,
    const std::string& app_secret,
    const std::string& wiki_token,
    const std::string& encryption_key) {
    try {
        ProxyServer proxy(port, encryption_key, app_id, app_secret, wiki_token);
        proxy.start();
        proxy.getServerThread().join();

        return true;
    }
    catch (const std::exception& e) {
        return false;
    }
}

#ifndef LARKPROXY_EXPORTS


int main(int argc, char* argv[]) {
    // 默认配置
    int port = 18080; 
    std::string app_id = "";
    std::string app_secret = "";
    std::string wiki_token = "";
    std::string encryption_key = "LarkProxyKey 14581ddf-fa04-475e-a124-fd42800bd043";
    
    // 解析命令行参数
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];
        
        if (arg == "--help" || arg == "-h") {
            std::cout << "LarkProxy - HTTP Proxy with Feishu Integration\n";
            std::cout << "Usage: LarkProxy [options]\n\n";
            std::cout << "Options:\n";
            std::cout << "  --port <port>              Proxy port (default: 18080)\n";
            std::cout << "  --app-id <app_id>          Feishu App ID (required)\n";
            std::cout << "  --app-secret <secret>      Feishu App Secret (required)\n";
            std::cout << "  --wiki-token <token>       Feishu Wiki Token (required)\n";
            std::cout << "  --encryption-key <key>     Encryption key (default: LarkProxyKey 14581ddf-fa04-475e-a124-fd42800bd043)\n";
            std::cout << "  --help, -h                 Show this help message\n\n";
            std::cout << "Example:\n";
            std::cout << "  LarkProxy --app-id your_app_id --app-secret your_secret --wiki-token your_token\n";
            std::cout << "  LarkProxy --port 8080 --app-id your_app_id --app-secret your_secret --wiki-token your_token --encryption-key your_key\n";
            return 0;
        }
        else if (arg == "--port" && i + 1 < argc) {
            port = std::stoi(argv[++i]);
        }
        else if (arg == "--app-id" && i + 1 < argc) {
            app_id = argv[++i];
        }
        else if (arg == "--app-secret" && i + 1 < argc) {
            app_secret = argv[++i];
        }
        else if (arg == "--wiki-token" && i + 1 < argc) {
            wiki_token = argv[++i];
        }
        else if (arg == "--encryption-key" && i + 1 < argc) {
            encryption_key = argv[++i];
        }
        else {
            std::cerr << "Unknown option: " << arg << std::endl;
            std::cerr << "Use --help for usage information" << std::endl;
            return 1;
        }
    }
    
    // 检查必需参数
    if (app_id.empty() || app_secret.empty() || wiki_token.empty()) {
        std::cerr << "Error: --app-id, --app-secret, and --wiki-token are required parameters" << std::endl;
        std::cerr << "Use --help for usage information" << std::endl;
        return 1;
    }
    
    INFO_PRINT_PREFIX("Main", "Starting proxy server with configuration:");
    INFO_PRINT_PREFIX("Main", "Port: " + std::to_string(port));
    INFO_PRINT_PREFIX("Main", "App ID: " + app_id);
    INFO_PRINT_PREFIX("Main", "Wiki Token: " + wiki_token);
    INFO_PRINT_PREFIX("Main", "Encryption Key: " + encryption_key);
    
    ProxyServer proxy(port, encryption_key, app_id, app_secret, wiki_token);
    
    
    try {
        INFO_PRINT_PREFIX("Main", "Starting proxy server on port " + std::to_string(port) + "...");
        proxy.start();
        
        INFO_PRINT_PREFIX("Main", "Server running in background...");
        

        proxy.getServerThread().join();
    }
    catch (const std::exception& e) {
        ERROR_PRINT_PREFIX("Main", "Error: " + std::string(e.what()));
        return 1;
    }
    
    return 0;
}

#endif // LARKPROXY_EXPORTS