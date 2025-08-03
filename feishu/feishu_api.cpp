#include "feishu_api.h"
#include <iostream>
#include <sstream>
#include <thread>
#include <chrono>
#include <rapidjson/document.h>
#include <rapidjson/writer.h>
#include <rapidjson/stringbuffer.h>
#include "../utils/debug.h"


FeishuAPI::FeishuAPI(const std::string& app_id, const std::string& app_secret)
    : app_id(app_id), app_secret(app_secret), base_url("https://open.feishu.cn/open-apis") {
    http_client = std::make_unique<HttpClient>();

    const int max_retries = 3;
    int attempt = 0;
    bool success = false;
    while (attempt < max_retries) {
        if (getAccessToken()) {
            success = true;
            break;
        } else {
            ERROR_PRINT_PREFIX("FeishuAPI", "Failed to get access token, retrying (" + std::to_string(attempt+1) + "/" + std::to_string(max_retries) + ")...");
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
        ++attempt;
    }
    if (!success) {
        throw std::runtime_error("Failed to get access token after retries");
    }
}

FeishuAPI::~FeishuAPI() = default;

bool FeishuAPI::getAccessToken() {
    std::string url = base_url + "/auth/v3/tenant_access_token/internal";
    // 构建请求体
    rapidjson::Document request_body(rapidjson::kObjectType);
    auto& allocator = request_body.GetAllocator();
    request_body.AddMember("app_id", rapidjson::Value(app_id.c_str(), allocator), allocator);
    request_body.AddMember("app_secret", rapidjson::Value(app_secret.c_str(), allocator), allocator);
    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    request_body.Accept(writer);
    std::string body = buffer.GetString();
    // 设置请求头
    std::vector<std::string> headers = {
        "Content-Type: application/json; charset=utf-8"
    };
    // 发送请求
    std::string response = http_client->sendRequest(url, "POST", body, headers);
    // 解析响应
    rapidjson::Document response_json;
    response_json.Parse(response.c_str());
    if (response_json.HasParseError()) {
        ERROR_PRINT("Error parsing response: rapidjson parse error");
        return false;
    }
    if (response_json.HasMember("code") && response_json["code"].IsInt() && response_json["code"].GetInt() == 0) {
        if (response_json.HasMember("tenant_access_token") && response_json["tenant_access_token"].IsString()) {
            access_token = response_json["tenant_access_token"].GetString();
            INFO_PRINT_PREFIX("FeishuAPI", "Successfully obtained access token");
            return true;
        }
    } else {
        ERROR_PRINT_PREFIX("FeishuAPI", "Failed to get access token: " + response);
        return false;
    }
    return false;
}

std::vector<std::string> FeishuAPI::buildHeaders(bool needAuth) {
    std::vector<std::string> headers = {
        "Content-Type: application/json; charset=utf-8"
    };
    if (needAuth && !access_token.empty()) {
        headers.push_back("Authorization: Bearer " + access_token);
    }
    return headers;
}

std::string FeishuAPI::getSpreadsheetTokenByWiki(const std::string& wikitoken) {
    std::string url = base_url + "/wiki/v2/spaces/get_node?obj_type=wiki&token=" + wikitoken;
    std::vector<std::string> headers = buildHeaders();
    std::string response = http_client->sendRequest(url, "GET", "", headers);

    rapidjson::Document response_json;
    response_json.Parse(response.c_str());
    if (response_json.HasParseError()) {
        ERROR_PRINT("Error parsing response: rapidjson parse error");
        return "";
    }
    if (response_json.HasMember("code") && response_json["code"].IsInt() && response_json["code"].GetInt() == 0) {
        if (response_json.HasMember("data") && response_json["data"].IsObject()) {
            const auto& data = response_json["data"];
            if (data.HasMember("node") && data["node"].IsObject()) {
                const auto& node = data["node"];
                if (node.HasMember("obj_token") && node["obj_token"].IsString()) {
                    return node["obj_token"].GetString();
                }
            }
        }
    } else {
        ERROR_PRINT_PREFIX("FeishuAPI", "Failed to get spreadsheet_token by wiki: " + response);
    }
    return "";
}

std::vector<std::string> FeishuAPI::getSheetIds(const std::string& spreadsheet_token) {
    std::vector<std::string> result;
    std::string url = base_url + "/sheets/v3/spreadsheets/" + spreadsheet_token + "/sheets/query";
    std::vector<std::string> headers = buildHeaders();
    std::string response = http_client->sendRequest(url, "GET", "", headers);

    rapidjson::Document response_json;
    response_json.Parse(response.c_str());
    if (response_json.HasParseError()) {
        ERROR_PRINT("Error parsing response: rapidjson parse error");
        return result;
    }
    if (response_json.HasMember("code") && response_json["code"].IsInt() && response_json["code"].GetInt() == 0) {
        if (response_json.HasMember("data") && response_json["data"].IsObject()) {
            const auto& data = response_json["data"];
            if (data.HasMember("sheets") && data["sheets"].IsArray()) {
                for (auto& sheet : data["sheets"].GetArray()) {
                    if (sheet.HasMember("sheet_id") && sheet["sheet_id"].IsString()) {
                        result.push_back(sheet["sheet_id"].GetString());
                    }
                }
            }
        }
    } else {
        ERROR_PRINT_PREFIX("FeishuAPI", "Failed to get sheet ids: " + response);
    }
    return result;
}

bool FeishuAPI::writeToSpreadsheet(
    const std::string& spreadsheet_token,
    const std::string& sheet_id,
    const std::string& range,
    const std::vector<std::vector<std::string>>& values
) {
    std::string url = base_url + "/sheets/v2/spreadsheets/" + spreadsheet_token + "/values";
    rapidjson::Document request_body(rapidjson::kObjectType);
    auto& allocator = request_body.GetAllocator();

    rapidjson::Value valueRange(rapidjson::kObjectType);

    std::string full_range = sheet_id + "!" + range;
    valueRange.AddMember("range", rapidjson::Value(full_range.c_str(), allocator), allocator);

    rapidjson::Value valuesArr(rapidjson::kArrayType);
    for (const auto& row : values) {
        rapidjson::Value json_row(rapidjson::kArrayType);
        for (const auto& cell : row) {
            json_row.PushBack(rapidjson::Value(cell.c_str(), allocator), allocator);
        }
        valuesArr.PushBack(json_row, allocator);
    }
    valueRange.AddMember("values", valuesArr, allocator);

    request_body.AddMember("valueRange", valueRange, allocator);

    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    request_body.Accept(writer);
    std::string body = buffer.GetString();

    std::vector<std::string> headers = buildHeaders();

    // 输出请求包
    DebugPrint::request(url, headers, body);

    std::string response = http_client->sendRequest(url, "PUT", body, headers);

    rapidjson::Document response_json;
    response_json.Parse(response.c_str());
    if (response_json.HasParseError()) {
        ERROR_PRINT("Error parsing response: rapidjson parse error");
        return false;
    }
    if (response_json.HasMember("msg") && response_json["msg"].IsString()) {
        return std::string(response_json["msg"].GetString()) == "success";
    }
    return false;
}

std::string FeishuAPI::getResponseData(const std::string& spreadsheet_token, const std::string& sheet_id, int row_id) {
    std::string range = "C" + std::to_string(row_id) + ":C" + std::to_string(row_id);
    std::string url = base_url + "/sheets/v2/spreadsheets/" + spreadsheet_token + "/values/" + sheet_id + "!" + range;
    
    std::vector<std::string> headers = buildHeaders();
    std::string response = http_client->sendRequest(url, "GET", "", headers);

    rapidjson::Document response_json;
    response_json.Parse(response.c_str());
    if (response_json.HasParseError()) {
        std::cerr << "Error parsing response: rapidjson parse error" << std::endl;
        return "";
    }
    
    // 调试输出：显示完整的响应结构
    DEBUG_PRINT_PREFIX("FeishuAPI", "Raw response for row " + std::to_string(row_id) + ": " + response);
    
    if (response_json.HasMember("code") && response_json["code"].IsInt() && response_json["code"].GetInt() == 0) {
        if (response_json.HasMember("data") && response_json["data"].IsObject()) {
            const auto& data = response_json["data"];
            if (data.HasMember("valueRange") && data["valueRange"].IsObject()) {
                const auto& valueRange = data["valueRange"];
                if (valueRange.HasMember("values") && valueRange["values"].IsArray()) {
                    const auto& values = valueRange["values"];
                    DEBUG_PRINT_PREFIX("FeishuAPI", "Values array size: " + std::to_string(values.Size()));
                    
                    if (values.Size() > 0 && values[0].IsArray() && values[0].Size() > 0) {
                        DEBUG_PRINT_PREFIX("FeishuAPI", "First row size: " + std::to_string(values[0].Size()));
                        
                        // 检查第一个元素是否为字符串类型
                        if (values[0][0].IsString()) {
                            std::string result = values[0][0].GetString();
                            DEBUG_PRINT_PREFIX("FeishuAPI", "Successfully extracted response data, length: " + std::to_string(result.length()));
                            return result;
                        } else {
                            std::cerr << "Response data is not a string type, actual type: " << values[0][0].GetType() << std::endl;
                        }
                    } else {
                        DEBUG_PRINT_PREFIX("FeishuAPI", "No data found in values array");
                    }
                }
            }
        }
    } else {
        std::cerr << "Failed to get response data: " << response << std::endl;
    }
    return "";
}

bool FeishuAPI::clearSpreadsheetAndSetHeaders(const std::string& spreadsheet_token, const std::string& sheet_id) {
    try {
        INFO_PRINT_PREFIX("FeishuAPI", "Starting to clear spreadsheet and set headers...");
        
        // 清空整个表格 - 写入空值到A1:C100
        std::string clearRange = "A1:C100";
        std::vector<std::vector<std::string>> emptyData;
        
        // 创建100行空数据
        for (int i = 0; i < 100; i++) {
            std::vector<std::string> row;
            for (int j = 0; j < 3; j++) {  // A-C列
                row.push_back("");  // 空字符串
            }
            emptyData.push_back(row);
        }
        
        DEBUG_PRINT_PREFIX("FeishuAPI", "Attempting to clear range: " + clearRange);
        bool clearSuccess = writeToSpreadsheet(spreadsheet_token, sheet_id, clearRange, emptyData);
        
        if (!clearSuccess) {
            ERROR_PRINT_PREFIX("FeishuAPI", "Failed to clear spreadsheet");
            return false;
        }
        
        DEBUG_PRINT_PREFIX("FeishuAPI", "Successfully cleared spreadsheet");
        
        // 设置表头
        std::string headerRange = "A1:C1";
        std::vector<std::vector<std::string>> headerData = {
            {"id", "requests", "response"}
        };
        
        DEBUG_PRINT_PREFIX("FeishuAPI", "Setting headers: " + headerRange);
        bool headerSuccess = writeToSpreadsheet(spreadsheet_token, sheet_id, headerRange, headerData);
        
        if (headerSuccess) {
            INFO_PRINT_PREFIX("FeishuAPI", "Successfully cleared spreadsheet and set headers");
            return true;
        } else {
            ERROR_PRINT_PREFIX("FeishuAPI", "Failed to set headers");
            return false;
        }
        
    } catch (const std::exception& e) {
        ERROR_PRINT_PREFIX("FeishuAPI", "Error clearing spreadsheet: " + std::string(e.what()));
        return false;
    }
} 