#pragma once

#include <string>
#include <vector>
#include <thread>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <functional>
#include <atomic>
#include <stdexcept>
#include <mutex>
#include "../crypto/crypto.h"

class ProxyServer {
private:
    int port;
    SOCKET listenSocket;
    std::atomic<bool> running;
    std::thread serverThread;
    std::string encryptionKey;
    static std::atomic<int> currentId; // 当前ID
    static std::mutex idMutex; 
    
    // 飞书API配置
    std::string feishu_app_id;
    std::string feishu_app_secret;
    std::string feishu_wiki_token;
    std::string spreadsheet_token;
    std::string sheet_id;

    void initializeWinsock();
    void createSocket();
    void bindSocket();
    void listenForConnections();
    void acceptConnections();
    void handleClient(SOCKET clientSocket);
    bool initializeFeishuAPI();
    
public:
    ProxyServer(int port = 8080, 
                const std::string& key = "LarkProxyKey 14581ddf-fa04-475e-a124-fd42800bd043",
                const std::string& app_id = "",
                const std::string& app_secret = "",
                const std::string& wiki_token = "");
    ~ProxyServer();

    void start();
    void stop();
    
    std::thread& getServerThread() { return serverThread; }
}; 