/* SPDX-License-Identifier: Apache-2.0 */
/* Independently implemented dictionary lookup. The generated data alone comes
 * from AOSP, with its original notice in third_party/aosp/NOTICE. */
#include "pinyin.h"
#include "dictionary_data.h"
static uint32_t read16(const uint8_t *p) {return (uint32_t)p[0]|(uint32_t)p[1]<<8;}
static int compare(const uint8_t *key,uint32_t size,const char *query,uint32_t length) {
  uint32_t n=size<length ? size:length;
  for (uint32_t i=0;i<n;i++) if (key[i]!=(uint8_t)query[i]) return key[i]<(uint8_t)query[i] ? -1:1;
  return size<length ? -1:size>length ? 1:0;
}
static const uint8_t *find_key(const char *query,uint32_t length,uint32_t *count) {
  uint32_t low=0,high=PINYIN_BLOCKS;
  while (low<high) {
    uint32_t mid=low+(high-low)/2;
    const uint8_t *p=pinyin_data+pinyin_blocks[mid];
    if (compare(p+4,p[1],query,length)<=0) low=mid+1;else high=mid;
  }
  if (!low) return 0;
  uint32_t block=low-1;
  const uint8_t *p=pinyin_data+pinyin_blocks[block];
  uint32_t available=PINYIN_GROUPS-block*PINYIN_BLOCK;
  if (available>PINYIN_BLOCK) available=PINYIN_BLOCK;
  uint8_t key[PINYIN_BYTES];
  for (uint32_t i=0;i<available;i++) {
    uint32_t common=p[0],suffix=p[1],words=read16(p+2);p+=4;
    for (uint32_t j=0;j<suffix;j++) key[common+j]=p[j];p+=suffix;
    int order=compare(key,common+suffix,query,length);
    if (!order) {*count=words;return p;}
    if (order>0) return 0;
    for (uint32_t j=0;j<words;j++) p+=1+p[0];
  }
  return 0;
}
static uint32_t pinyin_lookup(const char *spelling,uint32_t length,uint32_t offset,
                              pinyin_choice choices[PINYIN_CHOICES]) {
  for (uint32_t i=0;i<PINYIN_CHOICES;i++) {choices[i].text[0]=0;choices[i].consumed=0;}
  if (!spelling || !length || length>PINYIN_BYTES) return 0;
  for (uint32_t i=0;i<length;i++) if (spelling[i]<'a' || spelling[i]>'z') return 0;
  uint32_t total=0,copied=0;
  for (uint32_t prefix=length;prefix;prefix--) {
    uint32_t count=0;
    const uint8_t *p=find_key(spelling,prefix,&count);
    if (!p) continue;
    for (uint32_t i=0;i<count;i++) {
      uint32_t bytes=p[0];
      if (total>=offset && copied<PINYIN_CHOICES) {
        pinyin_choice *out=choices+copied++;
        for (uint32_t j=0;j<bytes;j++) out->text[j]=(char)p[1+j];
        out->text[bytes]=0;out->consumed=prefix;
      }
      total++;p+=1+bytes;
    }
  }
  return total;
}
