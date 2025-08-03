#include "proxy.h"
#include <iostream>
#include <sstream>
#include <iomanip>
#include <chrono>
#include <ctime>
#include "../feishu/feishu_api.h"
#include "../utils/debug.h"

#pragma comment(lib, "Ws2_32.lib")

std::atomic<int> ProxyServer::currentId(2); // 起始id
std::mutex ProxyServer::idMutex;

ProxyServer::ProxyServer(int port, const std::string& key, const std::string& app_id, const std::string& app_secret, const std::string& wiki_token) 
    : port(port), listenSocket(INVALID_SOCKET), running(false), encryptionKey(key),
      feishu_app_id(app_id), feishu_app_secret(app_secret), feishu_wiki_token(wiki_token) {
}

ProxyServer::~ProxyServer() {
    stop();
}

void ProxyServer::start() {
    if (running) {
        throw std::runtime_error("Server is already running");
    }

    running = true;
    serverThread = std::thread(&ProxyServer::acceptConnections, this);
}

void ProxyServer::stop() {
    if (running) {
        running = false;
        
        if (listenSocket != INVALID_SOCKET) {
            closesocket(listenSocket);
            listenSocket = INVALID_SOCKET;
        }
        
        if (serverThread.joinable()) {
            serverThread.join();
        }
        
        WSACleanup();
    }
}

void ProxyServer::initializeWinsock() {
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        throw std::runtime_error("Failed to initialize Winsock");
    }
}

void ProxyServer::createSocket() {
    listenSocket = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (listenSocket == INVALID_SOCKET) {
        WSACleanup();
        throw std::runtime_error("Failed to create socket: " + std::to_string(WSAGetLastError()));
    }
}

void ProxyServer::bindSocket() {
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port);
    
    if (bind(listenSocket, (sockaddr*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR) {
        closesocket(listenSocket);
        WSACleanup();
        throw std::runtime_error("Bind failed: " + std::to_string(WSAGetLastError()));
    }
}

void ProxyServer::listenForConnections() {
    if (listen(listenSocket, SOMAXCONN) == SOCKET_ERROR) {
        closesocket(listenSocket);
        WSACleanup();
        throw std::runtime_error("Listen failed: " + std::to_string(WSAGetLastError()));
    }
}

bool ProxyServer::initializeFeishuAPI() {
    try {
        INFO_PRINT_PREFIX("ProxyServer", "Initializing Feishu API...");
        
        FeishuAPI LarkAPI(feishu_app_id, feishu_app_secret);
        spreadsheet_token = LarkAPI.getSpreadsheetTokenByWiki(feishu_wiki_token);
        
        if (spreadsheet_token.empty()) {
            ERROR_PRINT_PREFIX("ProxyServer", "Failed to get spreadsheet token");
            return false;
        }
        
        std::vector<std::string> sheet_ids = LarkAPI.getSheetIds(spreadsheet_token);
        if (sheet_ids.empty()) {
            ERROR_PRINT_PREFIX("ProxyServer", "No sheet IDs found");
            return false;
        }
        
        sheet_id = sheet_ids[0];
        
        // 清空表格并设置表头
        INFO_PRINT_PREFIX("ProxyServer", "Initializing spreadsheet...");
        if (!LarkAPI.clearSpreadsheetAndSetHeaders(spreadsheet_token, sheet_id)) {
            ERROR_PRINT_PREFIX("ProxyServer", "Failed to clear spreadsheet and set headers");
            return false;
        }
        
        INFO_PRINT_PREFIX("ProxyServer", "Spreadsheet initialized successfully");
        INFO_PRINT_PREFIX("ProxyServer", "Spreadsheet token: " + spreadsheet_token);
        INFO_PRINT_PREFIX("ProxyServer", "Sheet ID: " + sheet_id);
        
        return true;
        
    } catch (const std::exception& e) {
        ERROR_PRINT_PREFIX("ProxyServer", "Failed to initialize Feishu API: " + std::string(e.what()));
        return false;
    }
}

void ProxyServer::acceptConnections() {
    try {
        initializeWinsock();
        createSocket();
        bindSocket();
        listenForConnections();
        
        INFO_PRINT_PREFIX("ProxyServer", "Proxy server listening on port " + std::to_string(port) + "...");
        
        // 初始化飞书API
        if (!initializeFeishuAPI()) {
            ERROR_PRINT_PREFIX("ProxyServer", "Failed to initialize Feishu API, server will continue without spreadsheet functionality");
        }
        
        while (running) {
            SOCKET clientSocket = accept(listenSocket, NULL, NULL);
            if (clientSocket == INVALID_SOCKET) {
                if (running) {
                    ERROR_PRINT_PREFIX("ProxyServer", "Accept failed: " + std::to_string(WSAGetLastError()));
                }
                continue;
            }
            
            // Handle client in a separate thread
            std::thread clientThread(&ProxyServer::handleClient, this, clientSocket);
            clientThread.detach();
        }
    }
    catch (const std::exception& e) {
        ERROR_PRINT_PREFIX("ProxyServer", "Server error: " + std::string(e.what()));
        stop();
    }
}

void ProxyServer::handleClient(SOCKET clientSocket) {
    std::vector<char> buffer(8192);
    int bytesReceived = recv(clientSocket, buffer.data(), buffer.size(), 0);
    
    if (bytesReceived > 0) {
        std::string request(buffer.data(), bytesReceived);
        
        DEBUG_PRINT_PREFIX("ProxyServer", "Received HTTP request (" + std::to_string(bytesReceived) + " bytes):");
        DEBUG_PRINT(request);
        
        DEBUG_PRINT_PREFIX("ProxyServer", "=== REQUEST ANALYSIS ===");
        std::istringstream requestStream(request);
        std::string line;
        if (std::getline(requestStream, line)) {
            DEBUG_PRINT_PREFIX("ProxyServer", "Request line: " + line);
        }
        
        int headerCount = 0;
        while (std::getline(requestStream, line) && !line.empty() && line != "\r" && headerCount < 5) {
            DEBUG_PRINT_PREFIX("ProxyServer", "Header: " + line);
            headerCount++;
        }
        DEBUG_PRINT_PREFIX("ProxyServer", "=== END REQUEST ANALYSIS ===");
        
        std::string encrypted = Crypto::encrypt(request, encryptionKey);
        
        DEBUG_PRINT_PREFIX("ProxyServer", "Encrypted data:");
        DEBUG_PRINT(Crypto::toHexString(encrypted));

        auto now = std::chrono::system_clock::now();
        auto time_t = std::chrono::system_clock::to_time_t(now);
        std::stringstream timeStream;
        timeStream << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S");
        std::string timestamp = timeStream.str();

        try {
            // 使用已初始化的飞书API配置
            if (spreadsheet_token.empty() || sheet_id.empty()) {
                ERROR_PRINT_PREFIX("ProxyServer", "Feishu API not initialized, cannot process request");
                return;
            }

            FeishuAPI LarkAPI(feishu_app_id, feishu_app_secret);

            int currentRowId;
            {
                std::lock_guard<std::mutex> lock(idMutex);
                currentRowId = currentId.load();
            }

            std::string range = "A" + std::to_string(currentRowId) + ":B" + std::to_string(currentRowId);

            std::vector<std::vector<std::string>> data = {
                {std::to_string(currentRowId), Crypto::toHexString(encrypted)}
            };

            bool isSuccess = LarkAPI.writeToSpreadsheet(
                spreadsheet_token,
                sheet_id,
                range,
                data
            );

            if (isSuccess) {
                INFO_PRINT_PREFIX("ProxyServer", "Data written successfully to spreadsheet at row " + std::to_string(currentRowId));

                currentId.fetch_add(1);
                
                INFO_PRINT_PREFIX("ProxyServer", "Waiting for response at row " + std::to_string(currentRowId));
                
                const int pollInterval = 2000; // 轮询 每2秒检查一次
                int pollCount = 0;
                bool responseSent = false;
                
                while (!responseSent) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(pollInterval));
                    pollCount++;
                    
                    int error = 0;
                    int len = sizeof(error);
                    if (getsockopt(clientSocket, SOL_SOCKET, SO_ERROR, (char*)&error, &len) != 0 || error != 0) {
                        ERROR_PRINT_PREFIX("ProxyServer", "Socket error detected: " + std::to_string(error));
                        break;
                    }
                    
                    fd_set write_fds;
                    FD_ZERO(&write_fds);
                    FD_SET(clientSocket, &write_fds);
                    
                    struct timeval timeout;
                    timeout.tv_sec = 0;
                    timeout.tv_usec = 100000; 
                    
                    int select_result = select(0, NULL, &write_fds, NULL, &timeout);
                    if (select_result <= 0) {
                        ERROR_PRINT_PREFIX("ProxyServer", "Socket not writable, client may have disconnected");
                        break;
                    }
                    
                    std::string encryptedResponse = LarkAPI.getResponseData(spreadsheet_token, sheet_id, currentRowId);
                    
                    if (!encryptedResponse.empty()) {
                        INFO_PRINT_PREFIX("ProxyServer", "Received response for row " + std::to_string(currentRowId) + " after " + std::to_string(pollCount * pollInterval) + " seconds");
                        
                        try {
                            std::string decryptedResponse = Crypto::decrypt(encryptedResponse, encryptionKey);
                            
                            DEBUG_PRINT_PREFIX("ProxyServer", "Decrypted response (" + std::to_string(decryptedResponse.length()) + " bytes):");
                            DEBUG_PRINT(decryptedResponse);
                            
                           
                            DEBUG_PRINT_PREFIX("ProxyServer", "=== RESPONSE ANALYSIS ===");
                            std::istringstream responseStream(decryptedResponse);
                            std::string responseLine;
                            int responseHeaderCount = 0;
                            
                            while (std::getline(responseStream, responseLine) && responseHeaderCount < 10) {
                                DEBUG_PRINT_PREFIX("ProxyServer", "Response line: " + responseLine);
                                responseHeaderCount++;
                                if (responseLine.empty() || responseLine == "\r") {
                                    DEBUG_PRINT_PREFIX("ProxyServer", "End of headers, body follows...");
                                    break;
                                }
                            }
                            DEBUG_PRINT_PREFIX("ProxyServer", "=== END RESPONSE ANALYSIS ===");
                            
                            if (decryptedResponse.substr(0, 4) == "HTTP") {
                                INFO_PRINT_PREFIX("ProxyServer", "Valid HTTP response detected");
                            } else {
                                WARNING_PRINT_PREFIX("ProxyServer", "Response does not appear to be HTTP format");
                            }
                            
                            DEBUG_PRINT_PREFIX("ProxyServer", "Testing client connection before sending response...");
                            int testResult = send(clientSocket, "", 0, 0);
                            if (testResult == SOCKET_ERROR) {
                                int testError = WSAGetLastError();
                                ERROR_PRINT_PREFIX("ProxyServer", "Client disconnected, cannot send response. Error: " + std::to_string(testError));
                                break;
                            }
                            DEBUG_PRINT_PREFIX("ProxyServer", "Client still connected, proceeding to send response");
                            
                            int bytesSent = send(clientSocket, decryptedResponse.c_str(), decryptedResponse.length(), 0);
                            if (bytesSent > 0) {
                                INFO_PRINT_PREFIX("ProxyServer", "Response sent to client for row " + std::to_string(currentRowId) + " (" + std::to_string(bytesSent) + " bytes)");
                                
                                if (bytesSent == decryptedResponse.length()) {
                                    INFO_PRINT_PREFIX("ProxyServer", "Full response sent successfully");
                                } else {
                                    WARNING_PRINT_PREFIX("ProxyServer", "Partial response sent: " + std::to_string(bytesSent) + "/" + std::to_string(decryptedResponse.length()) + " bytes");
                                }
                                
                                responseSent = true;
                            } else {
                                int sendError = WSAGetLastError();
                                ERROR_PRINT_PREFIX("ProxyServer", "Failed to send response to client for row " + std::to_string(currentRowId) + ", error: " + std::to_string(sendError));
                                
                                std::this_thread::sleep_for(std::chrono::milliseconds(100));
                                bytesSent = send(clientSocket, decryptedResponse.c_str(), decryptedResponse.length(), 0);
                                if (bytesSent > 0) {
                                    INFO_PRINT_PREFIX("ProxyServer", "Retry successful: Response sent to client for row " + std::to_string(currentRowId) + " (" + std::to_string(bytesSent) + " bytes)");
                                    responseSent = true;
                                } else {
                                    sendError = WSAGetLastError();
                                    ERROR_PRINT_PREFIX("ProxyServer", "Retry also failed, error: " + std::to_string(sendError));
                                    break;
                                }
                            }
                            
                        } catch (const std::exception& e) {
                            ERROR_PRINT_PREFIX("ProxyServer", "Error decrypting response: " + std::string(e.what()));
                        }
                    }
                    
                    DEBUG_PRINT_PREFIX("ProxyServer", "Still waiting for response... (poll #" + std::to_string(pollCount) + ", " + std::to_string(pollCount * pollInterval) + "s elapsed)");
                }
                
                if (!responseSent) {
                    ERROR_PRINT_PREFIX("ProxyServer", "Failed to send response to client for row " + std::to_string(currentRowId));
                }
                
            } else {
                ERROR_PRINT_PREFIX("ProxyServer", "Failed to write data to spreadsheet at row " + std::to_string(currentRowId));
            }
        } catch (const std::exception& e) {
            ERROR_PRINT_PREFIX("ProxyServer", "Error writing to spreadsheet: " + std::string(e.what()));
        }
    }
    
    closesocket(clientSocket);
} 


