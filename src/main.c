/* SPDX-License-Identifier: Apache-2.0 */
#include "cube_plugin.h"
static const cube_host_v1 *host;
static uint32_t mode;
static uint8_t saved[CUBE_INPUT_BYTES+1];
static uint32_t saved_length;
static int32_t activate(const cube_host_v1 *api) {
  if (!api || api->abi!=1 || api->size<sizeof(*api) || !api->register_input_provider
      || !api->request_input || !api->read_input || !api->edit_input || !api->finish_input) return -71;
  int32_t status=api->register_input_provider(api->owner,1);
  if (status) return status;
  host=api;mode=0;saved_length=0;saved[0]=0;return 0;
}
static int32_t deactivate(void) {
  host=0;mode=0;saved_length=0;
  for (uint32_t i=0;i<sizeof(saved);i++) saved[i]=0;
  return 0;
}
static const char *title(uint32_t page) {(void)page;return "键盘";}
static int32_t render(uint32_t page,const cube_ui_v1 *ui) {
  if (!host || !ui || ui->abi!=1 || ui->owner!=host->owner || !ui->row || page>1) return -22;
  uint8_t text[CUBE_INPUT_BYTES+1];uint32_t state=0;
  int32_t length=host->read_input(host->owner,text,sizeof(text),&state);
  if (!page) {
    if (length>=0 && state==CUBE_INPUT_ACCEPTED) {
      saved_length=(uint32_t)length;
      for (uint32_t i=0;i<=saved_length;i++) saved[i]=text[i];
    }
    ui->row(ui->parent,"测试",0,1,0);
    if (saved_length) ui->row(ui->parent,(const char *)saved,0,0,CUBE_ROW_PANEL|CUBE_ROW_INFO);
    return 0;
  }
  if (length<0 || state!=CUBE_INPUT_EDITING) return -2;
  if (ui->size<sizeof(cube_keyboard_ui_v1)) return -71;
  const cube_keyboard_ui_v1 *keyboard=(const cube_keyboard_ui_v1 *)ui;
  if (!keyboard->keyboard) return -71;
  ui->row(ui->parent,length ? (const char *)text : "请输入",0,0,CUBE_ROW_PANEL|CUBE_ROW_INFO);
  return keyboard->keyboard(ui->owner,mode);
}
static int32_t event(uint32_t page,uint32_t action) {
  if (!host || page>1) return -22;
  if (!page) {
    if (action!=1) return -22;
    mode=0;return host->request_input(host->owner,saved,saved_length);
  }
  int32_t status=0;
  if (action==128) mode=mode==1 ? 0 : 1;
  else if (action==129) mode=mode==2 ? 0 : 2;
  else if (action==133) return host->finish_input(host->owner,1);
  else if (action==130) status=host->edit_input(host->owner,CUBE_INPUT_BACKSPACE);
  else {
    if (mode!=2 && action>='A' && action<='Z' && mode==0) action+='a'-'A';
    status=host->edit_input(host->owner,action);
  }
  /* Full input is unchanged; still repaint to preserve current session. */
  if (status && status!=-28) return status;
  host->redraw(host->owner);return 0;
}
const cube_plugin_v1 cube_plugin={
  .size=sizeof(cube_plugin_v1),.magic=CUBE_DESCRIPTOR_MAGIC,.abi=1,.id="keyboard",
  .page_count=2,.activate=activate,.deactivate=deactivate,.title=title,.render=render,.event=event,
};
