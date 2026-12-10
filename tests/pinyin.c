/* SPDX-License-Identifier: Apache-2.0 */
#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "../src/pinyin.c"
static void expect(const char *query,const char *word) {
  pinyin_choice values[PINYIN_CHOICES];uint32_t total=pinyin_lookup(query,(uint32_t)strlen(query),0,values);
  assert(total);assert(strcmp(values[0].text,word)==0);
}
int main(void) {
  expect("nihao","你好");expect("zhongguo","中国");expect("zhongwen","中文");
  expect("shurufa","输入法");expect("chongqing","重庆");expect("shoubiao","手表");
  expect("nihaoma","你好吗");
  pinyin_choice first[PINYIN_CHOICES],next[PINYIN_CHOICES];
  assert(pinyin_lookup("shi",3,0,first)>24);
  assert(pinyin_lookup("shi",3,12,next)>24);
  assert(strcmp(first[0].text,next[0].text));
  assert(!pinyin_lookup("",0,0,first));assert(!pinyin_lookup("zzzz",4,0,first));
  assert(!pinyin_lookup("abc",33,0,first));assert(!pinyin_lookup("NI",2,0,first));
  assert(!pinyin_lookup(0,1,0,first));
  assert(pinyin_lookup("nihaozzz",8,0,first));assert(first[0].consumed==5);
  puts("Pinned dictionary phrases, ranking, composition prefixes and candidate pages passed");
}
