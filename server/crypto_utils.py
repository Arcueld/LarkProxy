import binascii
from typing import Union

class CryptoUtils:
    @staticmethod
    def xor_encrypt(data: Union[str, bytes], key: str) -> str:
        """XOR加密"""
        if isinstance(data, bytes):
            data = data.decode('latin-1')
        
        key_bytes = key.encode('utf-8')
        result = ""
        
        for i, char in enumerate(data):
            result += chr(ord(char) ^ key_bytes[i % len(key_bytes)])
        
        return ''.join(f'{ord(c):02X}' for c in result)
    
    @staticmethod
    def xor_decrypt(hex_data: str, key: str) -> str:
        """XOR解密"""
        try:
            encrypted_bytes = binascii.unhexlify(hex_data)
            key_bytes = key.encode('utf-8')
            result = bytearray()
            
            for i, byte in enumerate(encrypted_bytes):
                result.append(byte ^ key_bytes[i % len(key_bytes)])
            
            return result.decode('latin-1')
        except Exception as e:
            raise ValueError(f"Failed to decrypt data: {e}")
    
    @staticmethod
    def is_valid_hex(hex_string: str) -> bool:
        try:
            binascii.unhexlify(hex_string)
            return True
        except:
            return False 