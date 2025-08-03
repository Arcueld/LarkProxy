import time
import logging
from typing import Optional, Dict, Any
from feishu_client import FeishuClient
from crypto_utils import CryptoUtils
from http_client import HttpClient
import requests
import threading
from concurrent.futures import ThreadPoolExecutor, as_completed

class ProxyServer:
    def __init__(self, 
                 app_id: str, 
                 app_secret: str, 
                 wiki_token: str,
                 encryption_key: str = "",
                 default_host: str = "localhost",
                 poll_interval: int = 5,
                 request_timeout: int = 30):
        
        self.feishu_client = FeishuClient(app_id, app_secret)
        self.crypto_utils = CryptoUtils()
        self.http_client = HttpClient(default_host)
        
        self.wiki_token = wiki_token
        self.encryption_key = encryption_key
        self.poll_interval = poll_interval
        self.request_timeout = request_timeout
        
        self.spreadsheet_token = None
        self.sheet_id = None
        self.last_processed_id = 1  
        self.running = False
        
        self.executor = ThreadPoolExecutor(max_workers=5)
        self.processing_tasks = {}  # 记录正在处理的任务
        
        self._initialize()
    
    def _initialize(self):
        """初始化：获取spreadsheet_token和sheet_id"""
        try:
            
            self.spreadsheet_token = self.feishu_client.get_spreadsheet_token_by_wiki(self.wiki_token)
            if not self.spreadsheet_token:
                raise Exception("Failed to get spreadsheet token")
            
            logging.info(f"Got spreadsheet token: {self.spreadsheet_token}")
            
            sheet_ids = self.feishu_client.get_sheet_ids(self.spreadsheet_token)
            if not sheet_ids:
                raise Exception("No sheet IDs found")
            
            self.sheet_id = sheet_ids[0]  
            logging.info(f"Using sheet ID: {self.sheet_id}")
            
        except Exception as e:
            logging.error(f"Initialization failed: {e}")
            raise
    
    def _get_current_data(self, row_id: int) -> Optional[Dict[str, Any]]:
        """获取指定行的数据"""
        try:
            range_str = f"A{row_id}:B{row_id}"
            data = self.feishu_client.get_spreadsheet_data(
                self.spreadsheet_token, 
                self.sheet_id, 
                range_str
            )
            
            if data and len(data) > 0 and len(data[0]) >= 2:
                return {
                    'id': data[0][0],
                    'encrypted_data': data[0][1]
                }
            
        except Exception as e:
            logging.error(f"Error getting data for row {row_id}: {e}")
        
        return None
    
    def _process_row(self, row_id: int) -> bool:
        """处理指定行的数据 - 异步提交任务"""
        try:
            data = self._get_current_data(row_id)
            if not data:
                return False
            
            if data['id'] != str(row_id):
                logging.warning(f"ID mismatch: expected {row_id}, got {data['id']}")
                return False
            
            encrypted_data = data['encrypted_data']
            if not encrypted_data or not self.crypto_utils.is_valid_hex(encrypted_data):
                logging.warning(f"Invalid encrypted data for row {row_id}")
                return False
            
            # 提交任务到线程池
            future = self.executor.submit(self._process_single_request, row_id, encrypted_data)
            self.processing_tasks[row_id] = future
            
            logging.info(f"Submitted request for row {row_id} to thread pool")
            return True  # 立即返回，不等待完成
                
        except Exception as e:
            logging.error(f"Error submitting task for row {row_id}: {e}")
            return False
    
    def _process_single_request(self, row_id: int, encrypted_data: str) -> bool:
        """处理单个请求的具体逻辑"""
        try:
            decrypted_request = self.crypto_utils.xor_decrypt(encrypted_data, self.encryption_key)
            logging.info(f"Successfully decrypted data for row {row_id}")
            
            response_data = self.http_client.forward_request(decrypted_request)
            if response_data:
                logging.info(f"Successfully forwarded request for row {row_id}")
                
                encrypted_response = self.crypto_utils.xor_encrypt(response_data, self.encryption_key)
                
                if self.feishu_client.write_response_to_spreadsheet(
                    self.spreadsheet_token, 
                    self.sheet_id, 
                    str(row_id), 
                    encrypted_response
                ):
                    logging.info(f"Successfully wrote encrypted response to row {row_id}")
                    return True
                else:
                    logging.error(f"Failed to write response to spreadsheet for row {row_id}")
                    return False
            else:
                logging.error(f"Failed to forward request for row {row_id}")
                return False
                
        except Exception as e:
            logging.error(f"Error processing request for row {row_id}: {e}")
            return False
    
    def _poll_for_changes(self):
        """轮询检查变化 - 并发处理"""
        current_id = self.last_processed_id + 1
        
        while self.running:
            try:
                self._check_completed_tasks()
                
                self._submit_new_tasks(current_id)
                
                while current_id in self.processing_tasks:
                    current_id += 1
                
                time.sleep(self.poll_interval)
                    
            except Exception as e:
                logging.error(f"Error in polling loop: {e}")
                time.sleep(self.poll_interval)
    
    def _check_completed_tasks(self):
        """检查已完成的任务"""
        completed_ids = []
        
        for row_id, future in self.processing_tasks.items():
            if future.done():
                try:
                    success = future.result(timeout=1)  
                    if success:
                        logging.info(f"Task for row {row_id} completed successfully")
                    else:
                        logging.warning(f"Task for row {row_id} failed")
                except Exception as e:
                    logging.error(f"Task for row {row_id} raised exception: {e}")
                
                completed_ids.append(row_id)
        
        # 清理已完成的任务
        for row_id in completed_ids:
            del self.processing_tasks[row_id]
            # 更新last_processed_id
            if row_id > self.last_processed_id:
                self.last_processed_id = row_id
    
    def _submit_new_tasks(self, start_id: int):
        """提交新的任务到线程池"""
        current_id = start_id
        
        max_new_tasks = 3
        submitted_count = 0
        
        while submitted_count < max_new_tasks and len(self.processing_tasks) < 5:
            data = self._get_current_data(current_id)
            
            if data and data['id'] == str(current_id) and data['encrypted_data']:
                if current_id not in self.processing_tasks:
                    logging.info(f"Found new data at row {current_id}")
                    
                    if self._process_row(current_id):
                        submitted_count += 1
                    else:
                        logging.warning(f"Failed to submit task for row {current_id}")
                        break
                else:
                    # 这个ID已经在处理中，跳过
                    current_id += 1
                    continue
            else:
                # 没有新数据，退出循环
                break
            
            current_id += 1
    
    def start(self):
        """启动服务"""
        if self.running:
            logging.warning("Server is already running")
            return
        
        self.running = True
        logging.info("Starting proxy server...")
        logging.info(f"Polling interval: {self.poll_interval} seconds")
        logging.info(f"Request timeout: {self.request_timeout} seconds")
        logging.info(f"Max concurrent tasks: 5")
        logging.info(f"Default host: {self.http_client.default_host}")
        
        try:
            self._poll_for_changes()
        except KeyboardInterrupt:
            logging.info("Received interrupt signal, stopping...")
        finally:
            self.stop()
    
    def stop(self):
        self.running = False
        logging.info("Stopping proxy server...")
        
        # 等待所有正在处理的任务完成
        if self.processing_tasks:
            logging.info(f"Waiting for {len(self.processing_tasks)} tasks to complete...")
            for future in self.processing_tasks.values():
                try:
                    future.result(timeout=10)  # 最多等待10秒
                except Exception as e:
                    logging.warning(f"Task did not complete: {e}")
        
        # 关闭线程池
        self.executor.shutdown(wait=True)
        logging.info("Proxy server stopped")

if __name__ == "__main__":
    logging.basicConfig(
        level=logging.INFO,
        format='%(asctime)s - %(levelname)s - %(message)s'
    )
    
    APP_ID = "cli_a89df59fb579100e"
    APP_SECRET = "B82NXKW3PYTjJryKz9DO6giU5Nv3UzeY"
    WIKI_TOKEN = "FKvUwTxOIiF81Kk9ZkRcQfS5nkg"
    ENCRYPTION_KEY = "LarkProxyKey"
    DEFAULT_HOST = "localhost"
    POLL_INTERVAL = 5  
    REQUEST_TIMEOUT = 30  # 30秒超时
    
    server = ProxyServer(
        app_id=APP_ID,
        app_secret=APP_SECRET,
        wiki_token=WIKI_TOKEN,
        encryption_key=ENCRYPTION_KEY,
        default_host=DEFAULT_HOST,
        poll_interval=POLL_INTERVAL,
        request_timeout=REQUEST_TIMEOUT
    )
    
    server.start() 