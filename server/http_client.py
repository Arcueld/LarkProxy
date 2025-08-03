import requests
import logging
from typing import Dict, Optional, Tuple
from urllib.parse import urlparse

class HttpClient:
    def __init__(self, default_host: str = "127.0.0.1"):
        self.default_host = default_host
        self.session = requests.Session()
    
    def _extract_host_and_port(self, headers: Dict[str, str], path: str) -> tuple[str, int]:
        """从HTTP请求中提取主机和端口"""
        # 首先尝试从Host头中获取
        host_header = headers.get('Host', '')
        if host_header:
            if ':' in host_header:
                host, port_str = host_header.split(':', 1)
                try:
                    return host, int(port_str)
                except ValueError:
                    pass
            else:
                return host_header, 18080
        
        if path.startswith('http://'):
            url_parts = path[7:].split('/', 1)
            host_part = url_parts[0]
            if ':' in host_part:
                host, port_str = host_part.split(':', 1)
                try:
                    return host, int(port_str)
                except ValueError:
                    pass
            else:
                return host_part, 18080
        
        return self.default_host, 18080
    
    def _parse_http_request(self, http_request: str) -> Tuple[str, str, Dict[str, str], str]:
        """解析HTTP请求，返回方法、路径、头部和请求体"""
        lines = http_request.replace('\r\n', '\n').split('\n')
        
        request_line = lines[0]
        parts = request_line.split()
        if len(parts) < 3:
            raise ValueError(f"Invalid request line: {request_line}")
        
        method = parts[0]
        path = parts[1]
        
        headers = {}
        body_start = 0
        
        for i, line in enumerate(lines[1:], 1):
            if not line.strip():  
                body_start = i + 1
                break
            
            if ':' in line:
                key, value = line.split(':', 1)
                headers[key.strip()] = value.strip()
        
        body = '\n'.join(lines[body_start:]) if body_start < len(lines) else ''
        
        return method, path, headers, body
    
    def forward_request(self, request_data: str) -> Optional[str]:
        """转发请求到目标服务"""
        try:
            # 解析HTTP请求
            method, path, headers, body = self._parse_http_request(request_data)
            
            # 提取目标主机和端口
            target_host, target_port = self._extract_host_and_port(headers, path)
            
            # 构建目标URL
            if target_port == 80:
                target_url = f"http://{target_host}{path}"
            else:
                target_url = f"http://{target_host}:{target_port}{path}"
            
            logging.info(f"Forwarding raw request to {target_url}")
            
            # 发送请求，设置超时
            with requests.Session() as session:
                session.timeout = (10, 30)  # (连接超时, 读取超时)
                
                response = session.request(
                    method=method,
                    url=target_url,
                    headers=headers,
                    data=body,
                    stream=True 
                )
                
                logging.info(f"Response status: {response.status_code}")
                
                # 构建响应
                response_lines = []
                response_lines.append(f"HTTP/1.1 {response.status_code} {response.reason}")
                
                # 添加响应头
                for key, value in response.headers.items():
                    response_lines.append(f"{key}: {value}")
                
                response_lines.append("")  
                
                # 读取响应体
                response_content = response.content
                
                # 构建完整响应
                response_data = "\r\n".join(response_lines).encode('latin-1') + b"\r\n" + response_content
                
                return response_data.decode('latin-1')
                
        except requests.exceptions.Timeout:
            logging.error("Request timeout")
            return None
        except requests.exceptions.ConnectionError:
            logging.error("Connection error")
            return None
        except Exception as e:
            logging.error(f"Error forwarding request: {e}")
            return None 