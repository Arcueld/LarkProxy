#pragma once

#include <string>
#include <vector>
#include <map>
#include <memory>
#include "../requests/requests.h"

class FeishuAPI {
private:
    std::string app_id;
    std::string app_secret;
    std::string access_token;
    std::string base_url;
    std::unique_ptr<HttpClient> http_client;
    
    // 获取访问令牌
    bool getAccessToken();
    
    // 构建请求头
    std::vector<std::string> buildHeaders(bool needAuth = true);
    
public:
    FeishuAPI(const std::string& app_id, const std::string& app_secret);
    ~FeishuAPI();
    
    // v2 写入接口，用户传入范围和二维 values
    bool writeToSpreadsheet(
        const std::string& spreadsheet_token,
        const std::string& sheet_id,
        const std::string& range,
        const std::vector<std::vector<std::string>>& values
    );

    // 通过wikitoken获取spreadsheet_token
    std::string getSpreadsheetTokenByWiki(const std::string& wikitoken);

    // 通过spreadsheet_token获取所有sheet的sheetId
    std::vector<std::string> getSheetIds(const std::string& spreadsheet_token);
    
    // 读取指定行的响应数据
    std::string getResponseData(const std::string& spreadsheet_token, const std::string& sheet_id, int row_id);

    bool clearSpreadsheetAndSetHeaders(const std::string& spreadsheet_token, const std::string& sheet_id);
}; 