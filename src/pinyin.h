/* SPDX-License-Identifier: Apache-2.0 */
#ifndef CHAOS_PINYIN_H
#define CHAOS_PINYIN_H
#include <stdint.h>
#define PINYIN_BYTES 32u
#define PINYIN_CHOICES 12u
#define PINYIN_WORD_BYTES 49u
typedef struct {char text[PINYIN_WORD_BYTES];uint32_t consumed;} pinyin_choice;
/* Full spelling, longest matching phrase prefix first; frequency within a key.
 * Returns total choices, copying at most 12 starting at offset. No allocation.
 * A selected prefix leaves the unconsumed spelling available for the next word.
 */
static uint32_t pinyin_lookup(const char *spelling,uint32_t length,uint32_t offset,
                              pinyin_choice choices[PINYIN_CHOICES]);
#endif
