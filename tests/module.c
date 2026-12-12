/* SPDX-License-Identifier: Apache-2.0 */
#include "cube_plugin.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t output[CUBE_INPUT_BYTES+1];
static uint32_t length,generation=1,active=1,finished,rendered_mode;
static cube_candidates_v1 candidates;
static int32_t register_provider(uint32_t owner,uint32_t page) {assert(owner==7 && page==1);return 0;}
static int32_t request(uint32_t owner,const uint8_t *initial,uint32_t count) {
  assert(owner==7 && count<=CUBE_INPUT_BYTES);memcpy(output,initial,count);length=count;output[length]=0;generation++;active=1;return 0;
}
static int32_t read_input(uint32_t owner,uint8_t *out,uint32_t capacity,uint32_t *state) {
  assert(owner==7 && capacity>length);if (!active) return -2;
  memcpy(out,output,length+1);*state=1;return (int32_t)length;
}
static int32_t edit(uint32_t owner,uint32_t scalar) {
  assert(owner==7 && active);
  if (scalar==CUBE_INPUT_BACKSPACE) {
    if (length) {length--;while (length && (output[length]&0xc0)==0x80) length--;}
    output[length]=0;return 0;
  }
  uint8_t bytes[4];uint32_t count=0;
  if (scalar<128) bytes[count++]=(uint8_t)scalar;
  else if (scalar<2048) {bytes[count++]=(uint8_t)(0xc0|scalar>>6);bytes[count++]=(uint8_t)(0x80|(scalar&63));}
  else {bytes[count++]=(uint8_t)(0xe0|scalar>>12);bytes[count++]=(uint8_t)(0x80|((scalar>>6)&63));bytes[count++]=(uint8_t)(0x80|(scalar&63));}
  if (length+count>CUBE_INPUT_BYTES) return -28;
  memcpy(output+length,bytes,count);length+=count;output[length]=0;return 0;
}
static int32_t finish(uint32_t owner,uint32_t accept) {assert(owner==7 && accept==1);finished++;active=0;return 0;}
static uint32_t session(uint32_t owner) {assert(owner==7);return active ? generation:0;}
static void redraw(uint32_t owner) {assert(owner==7);}
static uint32_t row(uint32_t parent,const char *title,const char *value,uint32_t action,uint32_t flags) {
  (void)parent;(void)value;(void)action;(void)flags;assert(title);return 1;
}
static int32_t keyboard(uint32_t owner,uint32_t mode) {assert(owner==7);rendered_mode=mode;return 0;}
static int32_t chinese(uint32_t owner,const cube_candidates_v1 *value) {
  assert(owner==7 && value->size==sizeof(*value));rendered_mode=3;candidates=*value;return 0;
}
static char composing[33];
static int32_t preview(uint32_t owner,const uint8_t *text,const uint8_t *pinyin) {
  assert(owner==7 && text);strcpy(composing,pinyin ? (const char *)pinyin:"");return 0;
}
static uint32_t numeric;
static uint32_t input_kind(uint32_t owner) {assert(owner==7);return numeric;}
static int32_t request_numeric(uint32_t owner,const uint8_t *text,uint32_t count,uint32_t action) {
  assert(action==0);numeric=1;return request(owner,text,count);
}
static uint32_t page_flags;
static int32_t paged(uint32_t owner,const cube_candidates_v1 *value,uint32_t flags) {
  page_flags=flags;
  return chinese(owner,value);
}
static cube_candidate_ui_v1 picker;
#define input_ui picker.navigation.list.controls.input
static void render(void) {assert(cube_plugin.render(1,&input_ui.chinese.keyboard.layout.file.file.directory.ui)==0);}
static void tap(uint32_t action) {assert(cube_plugin.event(1,action)==0);render();}
static void spell(const char *pinyin) {for (;*pinyin;pinyin++) tap((uint32_t)*pinyin);}
static void fresh(void) {numeric=0;generation++;length=0;output[0]=0;active=1;render();assert(rendered_mode==3 && !candidates.count);}
int main(void) {
  cube_host_v1 host={.size=sizeof(host),.abi=1,.owner=7,.redraw=redraw,
    .register_input_provider=register_provider,.request_input=request,.read_input=read_input,
    .edit_input=edit,.finish_input=finish,.input_session=session,.input_kind=input_kind,.request_numeric=request_numeric};
  input_ui.chinese.keyboard.layout.file.file.directory.ui=(cube_ui_v1){.size=sizeof(input_ui),.abi=1,.owner=7,.parent=1,.row=row};
  input_ui.chinese.keyboard.keyboard=keyboard;input_ui.chinese.chinese_keyboard=chinese;input_ui.input_preview=preview;
  cube_host_v1 old=host;old.size=offsetof(cube_host_v1,input_session);
  assert(cube_plugin.activate(&old)==-71);assert(cube_plugin.activate(&host)==0);
  fresh();tap('N');assert(!strcmp(composing,"n"));
  for (const char *p="IHAO";*p;p++) assert(cube_plugin.event(1,(uint32_t)*p)==0);
  render();assert(!strcmp(composing,"nihao"));assert(!length && candidates.count);
  assert(!strcmp((const char *)candidates.words[0],"你好"));
  tap(CUBE_KEYBOARD_CANDIDATE_ACTION);assert(!strcmp((char *)output,"你好"));
  tap(130);assert(!strcmp((char *)output,"你"));
  fresh();spell("zhongwen");tap(' ');assert(!strcmp((char *)output,"中文"));
  fresh();spell("shi");char first[49];strcpy(first,(const char *)candidates.words[0]);
  tap(4);assert(strcmp(first,(const char *)candidates.words[0]));tap(3);assert(!strcmp(first,(const char *)candidates.words[0]));
  tap(130);assert(!length); // erases spelling, not output.
  fresh();spell("nihaozzz");tap(256);assert(!strcmp((char *)output,"你好"));
  assert(cube_plugin.event(1,133)==0);assert(finished==1 && !strcmp((char *)output,"你好zzz"));
  fresh();spell("ni");fresh();assert(cube_plugin.event(1,256)==-22); // cancellation cannot leak composition.
  spell("shurufa");tap(256);assert(!strcmp((char *)output,"输入法"));
  fresh();memset(output,'x',511);output[511]=0;length=511;spell("nihao");tap(256);
  assert(length==511 && !strcmp((const char *)candidates.words[0],"你好"));
  for (uint32_t i=0;i<5;i++) tap(130); // clear preedit only.
  assert(length==511);tap(130);assert(length==510);
  fresh();for (uint32_t i=0;i<33;i++) tap('z');assert(!length && !candidates.count);
  tap(CUBE_KEYBOARD_LANGUAGE);assert(length==32 && rendered_mode==0);tap('Q');assert(output[32]=='q');
  tap(128);tap('W');assert(output[33]=='W');tap(129);tap('1');assert(output[34]=='1');
  assert(cube_plugin.event(1,267)==-22);
  generation++;numeric=2;length=0;output[0]=0;active=1;render();assert(rendered_mode==0);
  tap('Q');assert(!strcmp((char *)output,"q"));assert(cube_plugin.event(1,CUBE_KEYBOARD_ENTER)==0);assert(!active && finished==2);
  generation++;numeric=1;length=0;output[0]=0;active=1;render();assert(rendered_mode==4);
  tap('1');tap('2');tap('0');assert(!strcmp((char *)output,"120"));
  for (uint32_t i=0;i<4;i++) {uint32_t invalid[]={134,128,129,'a'};assert(cube_plugin.event(1,invalid[i])==-22);}
  tap(130);assert(!strcmp((char *)output,"12"));
  assert(cube_plugin.event(1,133)==0 && !active);
  /* Repeat on a new host, with both absent and present optional callback. */
  input_ui.chinese.keyboard.layout.file.file.directory.ui.size=sizeof(picker);
  fresh();spell("shi");assert(candidates.count==12);
  picker.candidate_page=paged;render();
  assert(page_flags==CUBE_CANDIDATES_HAS_NEXT);
  assert(cube_plugin.event(1,CUBE_KEYBOARD_PREVIOUS_BATCH)==-22);
  tap(CUBE_KEYBOARD_NEXT_BATCH);assert(page_flags&CUBE_CANDIDATES_HAS_PREVIOUS);
  assert(strcmp(first,(const char *)candidates.words[0]));
  tap(CUBE_KEYBOARD_PREVIOUS_BATCH);
  assert(!strcmp(first,(const char *)candidates.words[0]));
  tap(CUBE_KEYBOARD_CANDIDATE_ACTION);assert(!strcmp(first,(char *)output));
  assert(!page_flags && !candidates.count);
  assert(cube_plugin.deactivate()==0);assert(cube_plugin.event(1,'A')==-22);
  puts("Chinese composition, phrases, paging, cancel generations, bounded commits and Latin modes passed");
}
