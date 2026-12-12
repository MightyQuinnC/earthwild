#include "archive_blobs.hpp"
#include <cstring>
#include <limits>

namespace hw {
bool archiveBlobKey(std::uint64_t sequence, char (&key)[16]) {
  key[0]=0;
  if(!sequence) return false;
  char reversed[13]; unsigned size=0;
  do {
    const unsigned digit=sequence%36;
    reversed[size++]=digit<10?static_cast<char>('0'+digit):static_cast<char>('a'+digit-10);
    sequence/=36;
  } while(sequence);
  key[0]='b';
  for(unsigned i=0;i<size;++i) key[i+1]=reversed[size-i-1];
  key[size+1]=0;
  return true;
}
bool parseArchiveBlobKey(const char* key, std::uint64_t& sequence) {
  sequence=0;
  if(!key||key[0]!='b'||!key[1]||key[1]=='0') return false;
  const auto length=std::strlen(key);
  if(length>14) return false;
  std::uint64_t value=0;
  for(std::size_t i=1;i<length;++i) {
    const unsigned char c=static_cast<unsigned char>(key[i]);
    const unsigned digit=c>='0'&&c<='9'?c-'0':c>='a'&&c<='z'?c-'a'+10:36;
    if(digit>=36||value>(std::numeric_limits<std::uint64_t>::max()-digit)/36) return false;
    value=value*36+digit;
  }
  if(!value) return false;
  sequence=value;
  return true;
}
}
