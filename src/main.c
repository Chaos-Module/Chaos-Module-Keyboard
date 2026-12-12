/* SPDX-License-Identifier: Apache-2.0 */
#include "cube_plugin.h"
#include "pinyin.c"
static const cube_host_v1 *host;
static uint32_t mode,last_alpha,seen_session;
static uint8_t saved[CUBE_INPUT_BYTES+1];
static uint32_t saved_length,numeric_length,dialog_length,test_kind;
static uint8_t numeric_saved[CUBE_INPUT_BYTES+1],dialog_saved[CUBE_INPUT_BYTES+1];

static const cube_styled_input_host_v1 *styled_host(void) {
  if (host->size<sizeof(cube_styled_input_host_v1)) return 0;
  const cube_styled_input_host_v1 *style=(const cube_styled_input_host_v1 *)host;
  return style->request_styled_input ? style:0;
}
static char spelling[PINYIN_BYTES+1];
static uint32_t spelling_length,choice_offset,choice_total;
static pinyin_choice choices[PINYIN_CHOICES];

static void refresh_choices(void) {
  choice_total=pinyin_lookup(spelling,spelling_length,choice_offset,choices);
}
static void reset_spelling(void) {
  spelling_length=0;spelling[0]=0;choice_offset=0;refresh_choices();
}
static int32_t activate(const cube_host_v1 *api) {
  if (!api || api->abi!=1 || api->size<offsetof(cube_host_v1,request_numeric) || !api->register_input_provider
      || !api->request_input || !api->read_input || !api->edit_input || !api->finish_input
      || !api->input_session) return -71;
  int32_t status=api->register_input_provider(api->owner,1);
  if (status) return status;
  host=api;mode=3;last_alpha=3;seen_session=0;saved_length=0;saved[0]=0;numeric_length=0;numeric_saved[0]=0;dialog_length=0;dialog_saved[0]=0;test_kind=0;
  reset_spelling();return 0;
}
static int32_t deactivate(void) {
  host=0;mode=3;last_alpha=3;seen_session=0;saved_length=0;numeric_length=0;dialog_length=0;test_kind=0;
  for (uint32_t i=0;i<sizeof(numeric_saved);i++) numeric_saved[i]=0;
  for (uint32_t i=0;i<sizeof(dialog_saved);i++) dialog_saved[i]=0;
  for (uint32_t i=0;i<sizeof(saved);i++) saved[i]=0;
  for (uint32_t i=0;i<sizeof(spelling);i++) spelling[i]=0;
  reset_spelling();return 0;
}
static const char *title(uint32_t page) {(void)page;return "键盘";}
static int32_t render(uint32_t page,const cube_ui_v1 *ui) {
  if (!host || !ui || ui->abi!=1 || ui->owner!=host->owner || !ui->row || page>1) return -22;
  uint8_t text[CUBE_INPUT_BYTES+1];uint32_t state=0;
  int32_t length=host->read_input(host->owner,text,sizeof(text),&state);
  if (!page) {
    if (length>=0 && state==CUBE_INPUT_ACCEPTED) {
      uint8_t *target=saved;
      if (test_kind==1) {target=numeric_saved;numeric_length=(uint32_t)length;}
      else if (test_kind==2) {target=dialog_saved;dialog_length=(uint32_t)length;}
      else saved_length=(uint32_t)length;
      for (uint32_t i=0;i<=(uint32_t)length;i++) target[i]=text[i];
    }
    if (styled_host()) ui->row(ui->parent,"对话测试",0,5,0);
    ui->row(ui->parent,styled_host() ? "混合输入测试":"测试",0,1,0);
    if (host->size>=offsetof(cube_host_v1,set_screen_timeout_ms) && host->request_numeric)
      ui->row(ui->parent,"数字测试",0,2,0);
    if (dialog_length) ui->row(ui->parent,(const char *)dialog_saved,0,0,CUBE_ROW_PANEL|CUBE_ROW_INFO);
    if (numeric_length) ui->row(ui->parent,(const char *)numeric_saved,0,0,CUBE_ROW_PANEL|CUBE_ROW_INFO);
    if (saved_length) ui->row(ui->parent,(const char *)saved,0,0,CUBE_ROW_PANEL|CUBE_ROW_INFO);
    return 0;
  }
  if (length<0 || state!=CUBE_INPUT_EDITING) return -2;
  uint32_t session=host->input_session(host->owner);
  if (!session) return -2;
  if (session!=seen_session) {
    seen_session=session;
    uint32_t kind=host->size>=offsetof(cube_host_v1,set_screen_timeout_ms) && host->input_kind
        ? host->input_kind(host->owner):0;
    /* kind 2 is the NSH command session. It starts on the English layout,
     * while ordinary text sessions retain the Chinese provider default. */
    mode=kind==1 ? 4:(kind==2 ? 0:3);last_alpha=mode==3 ? 3:0;reset_spelling();
  }
  if (ui->size<sizeof(cube_input_ui_v1)) return -71;
  const cube_input_ui_v1 *input=(const cube_input_ui_v1 *)ui;
  if (!input->input_preview) return -71;
  int32_t preview=input->input_preview(ui->owner,text,mode==3 ? (const uint8_t *)spelling:0);
  if (preview) return preview;
  if (mode!=3) {
    if (ui->size<sizeof(cube_keyboard_ui_v1)) return -71;
    const cube_keyboard_ui_v1 *keyboard=(const cube_keyboard_ui_v1 *)ui;
    return keyboard->keyboard ? keyboard->keyboard(ui->owner,mode):-71;
  }
  if (ui->size<sizeof(cube_chinese_ui_v1)) return -71;
  const cube_chinese_ui_v1 *chinese=(const cube_chinese_ui_v1 *)ui;
  if (!chinese->chinese_keyboard) return -71;
  cube_candidates_v1 bar;bar.size=sizeof(bar);bar.count=0;
  for (uint32_t i=0;i<PINYIN_CHOICES && choices[i].consumed;i++) {
    uint32_t j=0;
    do {bar.words[i][j]=(uint8_t)choices[i].text[j];} while (choices[i].text[j++]);
    bar.count++;
  }
  uint32_t flags=choice_offset ? CUBE_CANDIDATES_HAS_PREVIOUS:0;
  if (choice_offset+PINYIN_CHOICES<choice_total) flags|=CUBE_CANDIDATES_HAS_NEXT;
  if (ui->size>=sizeof(cube_candidate_ui_v1)) {
    const cube_candidate_ui_v1 *picker=(const cube_candidate_ui_v1 *)ui;
    if (picker->candidate_page) return picker->candidate_page(ui->owner,&bar,flags);
  }
  /* A v1 host without the paging tail still owns ordinary navigation rows. */
  if (flags&CUBE_CANDIDATES_HAS_PREVIOUS) ui->row(ui->parent,"上一组候选",0,3,0);
  if (flags&CUBE_CANDIDATES_HAS_NEXT) ui->row(ui->parent,"下一组候选",0,4,0);
  return chinese->chinese_keyboard(ui->owner,&bar);
}
/* Atomic from the module's point of view: validate the complete UTF-8 length
 * against the current host session before any scalar write. Callbacks are
 * synchronous on the UI owner, so no other editor can interleave. */
static int32_t commit_text(const char *word) {
  uint32_t bytes=0;
  while (word[bytes]) bytes++;
  uint8_t output[CUBE_INPUT_BYTES+1];uint32_t state=0;
  int32_t used=host->read_input(host->owner,output,sizeof(output),&state);
  if (used<0 || state!=CUBE_INPUT_EDITING) return -2;
  if ((uint32_t)used+bytes>CUBE_INPUT_BYTES) return -28;
  for (uint32_t i=0;i<bytes;) {
    uint8_t first=(uint8_t)word[i++];uint32_t scalar=first;
    if (first>=0xc0) {
      uint32_t count=first<0xe0 ? 1:first<0xf0 ? 2:3;
      scalar=first&((1u<<(6-count))-1);
      while (count--) scalar=scalar<<6|((uint8_t)word[i++]&63);
    }
    int32_t status=host->edit_input(host->owner,scalar);
    if (status) return status;
  }
  return 0;
}
static int32_t choose(uint32_t index) {
  if (index>=PINYIN_CHOICES || !choices[index].consumed) return -22;
  int32_t status=commit_text(choices[index].text);
  if (status) return status;
  uint32_t consumed=choices[index].consumed;
  for (uint32_t i=consumed;i<=spelling_length;i++) spelling[i-consumed]=spelling[i];
  spelling_length-=consumed;choice_offset=0;refresh_choices();return 0;
}
static int32_t settle_spelling(void) {
  while (spelling_length) {
    if (choice_total) {
      int32_t status=choose(0);if (status) return status;
    } else {
      int32_t status=commit_text(spelling);if (status) return status;
      reset_spelling();
    }
  }
  return 0;
}
static int32_t event(uint32_t page,uint32_t action) {
  if (!host || page>1) return -22;
  if (!page) {
    const cube_styled_input_host_v1 *style=styled_host();
    if (action==5 && style) {
      int32_t status=style->request_styled_input(host->owner,dialog_saved,dialog_length,0,CUBE_INPUT_STYLE_DIALOG);
      if (!status) test_kind=2;
      return status;
    }
    if (action==2 && host->size>=offsetof(cube_host_v1,set_screen_timeout_ms) && host->request_numeric) {
      const uint8_t *initial=numeric_length ? numeric_saved:(const uint8_t *)"12";
      uint32_t length=numeric_length ? numeric_length:2;
      int32_t status=style
          ? style->request_styled_input(host->owner,initial,length,0,CUBE_INPUT_STYLE_PERCENT)
          : host->request_numeric(host->owner,numeric_saved,numeric_length,0);
      if (!status) test_kind=1;
      return status;
    }
    if (action!=1) return -22;
    int32_t status=host->request_input(host->owner,saved,saved_length);
    if (!status) test_kind=0;
    return status;
  }
  int32_t status=0;
  if (action==CUBE_KEYBOARD_PREVIOUS_BATCH) action=3;
  if (action==CUBE_KEYBOARD_NEXT_BATCH) action=4;
  if (mode==4 && action!=133 && action!=130 && (action<'0' || action>'9')) return -22;
  if (action==135) {
    status=settle_spelling();
    if (!status) return host->finish_input(host->owner,1);
  } else if (action==CUBE_KEYBOARD_LANGUAGE) {
    status=settle_spelling();
    if (!status) {mode=mode==3 ? 0:3;last_alpha=mode;}
  } else if (action==3 || action==4) {
    if (mode!=3 || (action==3 && !choice_offset) ||
        (action==4 && choice_offset+PINYIN_CHOICES>=choice_total)) return -22;
    choice_offset=action==3 ? choice_offset-PINYIN_CHOICES:choice_offset+PINYIN_CHOICES;refresh_choices();
  } else if (action>=CUBE_KEYBOARD_CANDIDATE_ACTION && action<CUBE_KEYBOARD_CANDIDATE_ACTION+PINYIN_CHOICES) {
    if (mode!=3) return -22;
    status=choose(action-CUBE_KEYBOARD_CANDIDATE_ACTION);
  } else if (action==128) {
    if (mode>1) return -22;
    mode=mode==1 ? 0:1;last_alpha=mode;
  } else if (action==129) {
    mode=mode==2 ? last_alpha:2;
  } else if (action==133) {
    status=settle_spelling();
    if (!status) return host->finish_input(host->owner,1);
  } else if (action==130) {
    if (mode==3 && spelling_length) {
      spelling[--spelling_length]=0;choice_offset=0;refresh_choices();
    } else status=host->edit_input(host->owner,CUBE_INPUT_BACKSPACE);
  } else if (mode==3) {
    if (action>='A' && action<='Z') action+='a'-'A';
    if (action>='a' && action<='z') {
      if (spelling_length==PINYIN_BYTES) status=-28;
      else {spelling[spelling_length++]=(char)action;spelling[spelling_length]=0;choice_offset=0;refresh_choices();}
    } else if (action==' ') {
      status=spelling_length ? (choice_total ? choose(0):settle_spelling()) : host->edit_input(host->owner,' ');
    } else return -22;
  } else {
    if (mode!=2 && action>='A' && action<='Z' && mode==0) action+='a'-'A';
    status=host->edit_input(host->owner,action);
  }
  /* Full input remains unchanged and visible. */
  if (status && status!=-28) return status;
  host->redraw(host->owner);return 0;
}
const cube_plugin_v1 cube_plugin={
  .size=sizeof(cube_plugin_v1),.magic=CUBE_DESCRIPTOR_MAGIC,.abi=1,.id="keyboard",
  .page_count=2,.activate=activate,.deactivate=deactivate,.title=title,.render=render,.event=event,
};
