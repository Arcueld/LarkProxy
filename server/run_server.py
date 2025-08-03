#!/usr/bin/env python3
"""
LarkProxy server
"""

import os
import sys
import logging
import argparse
from proxy_server import ProxyServer

def main():
    parser = argparse.ArgumentParser(
        description='LarkProxy Server - HTTP Proxy with Feishu Integration',
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  python run_server.py --app-id your_app_id --app-secret your_secret --wiki-token your_token
  python run_server.py --app-id your_app_id --app-secret your_secret --wiki-token your_token --poll-interval 2 --request-timeout 60
  python run_server.py --app-id your_app_id --app-secret your_secret --wiki-token your_token --log-level DEBUG
        """
    )
    
    parser.add_argument('--app-id', 
                       default=os.getenv('FEISHU_APP_ID', ''),
                       help='Feishu App ID (required, can be set via FEISHU_APP_ID env)')
    
    parser.add_argument('--app-secret', 
                       default=os.getenv('FEISHU_APP_SECRET', ''),
                       help='Feishu App Secret (required, can be set via FEISHU_APP_SECRET env)')
    
    parser.add_argument('--wiki-token', 
                       default=os.getenv('FEISHU_WIKI_TOKEN', ''),
                       help='Feishu Wiki Token (required, can be set via FEISHU_WIKI_TOKEN env)')
    
    parser.add_argument('--encryption-key', 
                       default=os.getenv('ENCRYPTION_KEY', 'LarkProxyKey 14581ddf-fa04-475e-a124-fd42800bd043'),
                       help='Encryption key (default: LarkProxyKey 14581ddf-fa04-475e-a124-fd42800bd043)')
    
    parser.add_argument('--poll-interval', 
                       type=int,
                       default=int(os.getenv('POLL_INTERVAL', '5')),
                       help='Polling interval in seconds (default: from POLL_INTERVAL env or 5)')
    
    parser.add_argument('--request-timeout', 
                       type=int,
                       default=int(os.getenv('REQUEST_TIMEOUT', '30')),
                       help='Request timeout in seconds (default: from REQUEST_TIMEOUT env or 30)')
    
    parser.add_argument('--log-level', 
                       choices=['DEBUG', 'INFO', 'WARNING', 'ERROR'],
                       default='INFO',
                       help='Log level (default: INFO)')
    
    args = parser.parse_args()
    
    # 检查必需参数
    if not args.app_id or not args.app_secret or not args.wiki_token:
        parser.error("--app-id, --app-secret, and --wiki-token are required parameters")
    
    log_level = getattr(logging, args.log_level.upper())
    logging.basicConfig(
        level=log_level,
        format='%(asctime)s - %(levelname)s - %(message)s',
        handlers=[
            logging.StreamHandler(sys.stdout),
            logging.FileHandler('proxy_server.log')
        ]
    )
    
    logging.info("Starting LarkProxy Server...")
    logging.info(f"App ID: {args.app_id}")
    logging.info(f"Wiki Token: {args.wiki_token}")
    logging.info(f"Target Host: 127.0.0.1 (fixed)")
    logging.info(f"Poll Interval: {args.poll_interval} seconds")
    logging.info(f"Request Timeout: {args.request_timeout} seconds")
    logging.info(f"Log Level: {args.log_level}")
    
    try:
        server = ProxyServer(
            app_id=args.app_id,
            app_secret=args.app_secret,
            wiki_token=args.wiki_token,
            encryption_key=args.encryption_key,
            default_host="127.0.0.1",  
            poll_interval=args.poll_interval,
            request_timeout=args.request_timeout
        )
        
        server.start()
        
    except KeyboardInterrupt:
        logging.info("Server stopped by user")
    except Exception as e:
        logging.error(f"Server error: {e}")
        sys.exit(1)

if __name__ == "__main__":
    main() 