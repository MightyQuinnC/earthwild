// Qualification helper: query exactly one existing Wi-Fi item, without a prompt.
// The caller must keep stdout in a private pipe and must never log its bytes.
#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>
#include <unistd.h>
#include <sys/stat.h>
#include <cstdio>
#include <string>
#include <iostream>
int main(){
 struct stat output{};if(fstat(STDOUT_FILENO,&output)||(!S_ISFIFO(output.st_mode)&&!S_ISSOCK(output.st_mode)))return 64;
 std::string ssid;std::getline(std::cin,ssid);if(ssid.empty()||ssid.size()>32)return 65;
 if(SecKeychainSetUserInteractionAllowed(false)!=errSecSuccess)return 66;
 auto account=CFStringCreateWithBytes(kCFAllocatorDefault,reinterpret_cast<const UInt8*>(ssid.data()),ssid.size(),kCFStringEncodingUTF8,false);if(!account)return 65;
 auto query=CFDictionaryCreateMutable(kCFAllocatorDefault,0,&kCFTypeDictionaryKeyCallBacks,&kCFTypeDictionaryValueCallBacks);
 CFDictionarySetValue(query,kSecClass,kSecClassGenericPassword);
 CFDictionarySetValue(query,kSecAttrAccount,account);
 CFDictionarySetValue(query,kSecAttrDescription,CFSTR("AirPort network password"));
 CFDictionarySetValue(query,kSecReturnData,kCFBooleanTrue);
 CFDictionarySetValue(query,kSecMatchLimit,kSecMatchLimitOne);
 CFDictionarySetValue(query,kSecUseAuthenticationUI,kSecUseAuthenticationUIFail);
 CFTypeRef result=nullptr;const auto status=SecItemCopyMatching(query,&result);CFRelease(query);CFRelease(account);
 if(status!=errSecSuccess){std::fprintf(stderr,"Saved Wi-Fi credential unavailable without interaction (%d).\n",int(status));return 67;}
 if(!result||CFGetTypeID(result)!=CFDataGetTypeID()){if(result)CFRelease(result);return 68;}
 auto data=static_cast<CFDataRef>(result);const auto size=CFDataGetLength(data);
 if(size<8||size>64){CFRelease(result);return 69;}
 const auto count=write(STDOUT_FILENO,CFDataGetBytePtr(data),size);CFRelease(result);
 return count==size?0:70;
}
