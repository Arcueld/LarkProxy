

基于飞书云文档实现http流量转发

![image-20250803220314800](https://img-host-arcueid.oss-cn-hangzhou.aliyuncs.com/img202508032204467.png)

## 效果

大概效果如下

![image-20250802225250833](https://img-host-arcueid.oss-cn-hangzhou.aliyuncs.com/img202508032204652.png)

![image-20250802225241485](https://img-host-arcueid.oss-cn-hangzhou.aliyuncs.com/img202508032204640.png)

## 使用方式

### 以lib导入

```cpp
#include "LarkProxy.h"

int main() {
    bool success = LarkProxy::startProxyServer(
        18080,                          // 端口
        "your_app_id",                  // 飞书App ID
        "your_app_secret",              // 飞书App Secret
        "your_wiki_token",              // 飞书Wiki Token
        "your_encryption_key"           // 加密密钥（可选）
    );
    
    return success ? 0 : 1;
}
```



#### client
```bash
LarkProxy.exe [options]

Options:
  --port <port>              Proxy port (default: 18080)
  --app-id <app_id>          Feishu App ID (required)
  --app-secret <secret>      Feishu App Secret (required)
  --wiki-token <token>       Feishu Wiki Token (required)
  --encryption-key <key>     Encryption key (optional)
  --help, -h                 Show help message

Examples:
  LarkProxy.exe --port 18080 --app-id your_app_id --app-secret your_secret --wiki-token your_token
```

#### server
```bash
python3 run_server.py [options]

Options:
  --app-id <app_id>          Feishu App ID (required)
  --app-secret <secret>      Feishu App Secret (required)
  --wiki-token <token>       Feishu Wiki Token (required)
  --encryption-key <key>     Encryption key (optional)
  --poll-interval <seconds>  Polling interval (default: 5)
  --request-timeout <seconds> Request timeout (default: 30)
  --log-level <level>        Log level (DEBUG/INFO/WARNING/ERROR)
  --help                     Show help message

Examples:
  python3 run_server.py --app-id your_app_id --app-secret your_secret --wiki-token your_token
```

## 编译

需要编译成lib的话vs设置一下配置类型

然后添加一个`LARKPROXY_EXPORTS`的宏



然后包含`LarkProxy.h`

调LarkProxy::startProxyServer方法就好了

用vcpkg装一下静态的libcurl