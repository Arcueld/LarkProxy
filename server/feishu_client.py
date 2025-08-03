import requests
import json
import time
from typing import List, Dict, Optional
import logging

class FeishuClient:
    def __init__(self, app_id: str, app_secret: str):
        self.app_id = app_id
        self.app_secret = app_secret
        self.base_url = "https://open.feishu.cn/open-apis"
        self.access_token = None
        self.session = requests.Session()
        
        # 初始化时获取access_token
        self._get_access_token()
    
    def _get_access_token(self, retries: int = 3) -> bool:
        """获取访问令牌"""
        url = f"{self.base_url}/auth/v3/tenant_access_token/internal"
        
        data = {
            "app_id": self.app_id,
            "app_secret": self.app_secret
        }
        
        headers = {
            "Content-Type": "application/json; charset=utf-8"
        }
        
        for attempt in range(retries):
            try:
                response = self.session.post(url, json=data, headers=headers)
                response.raise_for_status()
                
                result = response.json()
                if result.get("code") == 0:
                    self.access_token = result.get("tenant_access_token")
                    logging.info("Successfully obtained access token")
                    return True
                else:
                    logging.error(f"Failed to get access token: {result}")
                    
            except Exception as e:
                logging.error(f"Error getting access token (attempt {attempt + 1}): {e}")
                if attempt < retries - 1:
                    time.sleep(1)
                    
        return False
    
    def _get_headers(self) -> Dict[str, str]:
        """获取请求头"""
        headers = {
            "Content-Type": "application/json; charset=utf-8"
        }
        if self.access_token:
            headers["Authorization"] = f"Bearer {self.access_token}"
        return headers
    
    def get_spreadsheet_token_by_wiki(self, wiki_token: str) -> Optional[str]:
        """通过wiki token获取spreadsheet token"""
        url = f"{self.base_url}/wiki/v2/spaces/get_node"
        params = {
            "obj_type": "wiki",
            "token": wiki_token
        }
        
        try:
            response = self.session.get(url, params=params, headers=self._get_headers())
            response.raise_for_status()
            
            result = response.json()
            if result.get("code") == 0:
                data = result.get("data", {})
                node = data.get("node", {})
                return node.get("obj_token")
            else:
                logging.error(f"Failed to get spreadsheet token: {result}")
                
        except Exception as e:
            logging.error(f"Error getting spreadsheet token: {e}")
            
        return None
    
    def get_sheet_ids(self, spreadsheet_token: str) -> List[str]:
        """获取所有sheet的ID"""
        url = f"{self.base_url}/sheets/v3/spreadsheets/{spreadsheet_token}/sheets/query"
        
        try:
            response = self.session.get(url, headers=self._get_headers())
            response.raise_for_status()
            
            result = response.json()
            if result.get("code") == 0:
                data = result.get("data", {})
                sheets = data.get("sheets", [])
                return [sheet.get("sheet_id") for sheet in sheets if sheet.get("sheet_id")]
            else:
                logging.error(f"Failed to get sheet IDs: {result}")
                
        except Exception as e:
            logging.error(f"Error getting sheet IDs: {e}")
            
        return []
    
    def get_spreadsheet_data(self, spreadsheet_token: str, sheet_id: str, range_str: str) -> Optional[List[List[str]]]:
        """获取指定范围的数据"""
        url = f"{self.base_url}/sheets/v2/spreadsheets/{spreadsheet_token}/values/{sheet_id}!{range_str}"
        
        try:
            response = self.session.get(url, headers=self._get_headers())
            response.raise_for_status()
            
            result = response.json()
            if result.get("code") == 0:
                data = result.get("data", {})
                value_range = data.get("valueRange", {})
                return value_range.get("values", [])
            else:
                logging.error(f"Failed to get spreadsheet data: {result}")
                
        except Exception as e:
            logging.error(f"Error getting spreadsheet data: {e}")
            
        return None 

    def write_response_to_spreadsheet(self, spreadsheet_token: str, sheet_id: str, row_id: str, response_data: str) -> bool:
        """将响应数据写入到指定行的C列"""
        url = f"{self.base_url}/sheets/v2/spreadsheets/{spreadsheet_token}/values"
        
        data = {
            "valueRange": {
                "range": f"{sheet_id}!C{row_id}:C{row_id}",
                "values": [[response_data]]
            }
        }
        
        try:
            response = self.session.put(url, json=data, headers=self._get_headers())
            response.raise_for_status()
            
            result = response.json()
            if result.get("msg") == "success":
                logging.info(f"Successfully wrote response to row {row_id}")
                return True
            else:
                logging.error(f"Failed to write response: {result}")
                return False
                
        except Exception as e:
            logging.error(f"Error writing response to spreadsheet: {e}")
            return False 