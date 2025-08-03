#pragma once

#include <string>

namespace LarkProxy {

    //   port: 代理端口
    //   app_id: 飞书App ID
    //   app_secret: 飞书App Secret  
    //   wiki_token: 飞书Wiki Token
    //   encryption_key: 加密密钥（可选）

    bool startProxyServer(
        int port,
        const std::string& app_id,
        const std::string& app_secret,
        const std::string& wiki_token,
        const std::string& encryption_key = "LarkProxyKey 14581ddf-fa04-475e-a124-fd42800bd043"
    );

} // namespace LarkProxy 