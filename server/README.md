# LarkProxy 服务端

Python实现的服务端，用于轮询飞书表格、解密数据并转发请求到本地服务。

## 功能特性

- 自动轮询飞书表格数据
- XOR解密与C++端保持一致
- **动态端口提取**：从解密后的HTTP请求中自动提取目标端口
- HTTP请求解析和转发
- 完整的错误处理和日志记录
- 支持环境变量配置

## 安装依赖

```bash
pip install -r requirements.txt
```

## 使用方法

### 1. 直接运行

```bash
python proxy_server.py
```

### 2. 使用启动脚本（推荐）

```bash
python run_server.py
```

### 3. 环境变量配置

```bash
export FEISHU_APP_ID="your_app_id"
export FEISHU_APP_SECRET="your_app_secret"
export FEISHU_WIKI_TOKEN="your_wiki_token"
export ENCRYPTION_KEY="LarkProxyKey"
export DEFAULT_HOST="localhost"
export POLL_INTERVAL="5"

python run_server.py
```

## 配置参数

| 参数 | 环境变量 | 默认值 | 说明 |
|------|----------|--------|------|
| App ID | FEISHU_APP_ID | cli_a89df59fb579100e | 飞书应用ID |
| App Secret | FEISHU_APP_SECRET | B82NXKW3PYTjJryKz9DO6giU5Nv3UzeY | 飞书应用密钥 |
| Wiki Token | FEISHU_WIKI_TOKEN | FKvUwTxOIiF81Kk9ZkRcQfS5nkg | Wiki页面Token |
| 加密密钥 | ENCRYPTION_KEY | LarkProxyKey | XOR加密密钥 |
| 默认主机 | DEFAULT_HOST | localhost | 默认主机名（当无法从请求中提取时使用） |
| 轮询间隔 | POLL_INTERVAL | 5 | 轮询间隔（秒） |

## 工作流程

1. **初始化**：获取spreadsheet_token和sheet_id
2. **轮询**：每5秒检查一次飞书表格
3. **检测变化**：从ID=2开始，检查A{id}:B{id}范围的数据
4. **解密**：使用XOR解密B列的加密数据
5. **端口提取**：从解密后的HTTP请求中提取目标主机和端口
6. **转发**：将HTTP请求转发到提取的目标地址
7. **更新状态**：成功处理后更新last_processed_id

## 端口提取逻辑

服务端会按以下优先级从解密后的HTTP请求中提取目标端口：

1. **Host头部**：优先使用HTTP请求中的Host头部
   - 例如：`Host: example.com:8080` → 转发到 `example.com:8080`
   - 例如：`Host: localhost:3000` → 转发到 `localhost:3000`

2. **完整URL**：如果请求路径是完整URL
   - 例如：`GET http://localhost:5000/api/test` → 转发到 `localhost:5000`

3. **默认端口**：如果无法提取端口，使用默认端口
   - HTTP默认80端口
   - HTTPS默认443端口

## 日志

- 控制台输出：实时状态信息
- 文件日志：proxy_server.log
- 日志级别：INFO

## 错误处理

- 网络错误：自动重试
- 解密失败：记录错误并跳过
- 转发失败：记录错误并跳过
- 配置错误：启动时检查并报错

## 注意事项

1. 确保目标服务在相应端口运行
2. 飞书应用需要有相应权限
3. 加密密钥必须与C++端保持一致
4. 建议在生产环境中使用环境变量配置敏感信息
5. 服务端会自动从解密后的请求中提取目标端口，无需手动配置 