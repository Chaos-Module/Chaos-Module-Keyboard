#!/usr/bin/env python3
"""Independent lossless front-coded index for pinned AOSP word/reading facts.
Normal module builds use the committed generated header, with no network.
"""
import gzip,hashlib,json,struct
from pathlib import Path
from collections import defaultdict
ROOT=Path(__file__).resolve().parents[1]
BLOCK=32

def generate():
    source=ROOT/'third_party/aosp'
    metadata=json.loads((source/'source.json').read_text())
    raw=gzip.decompress((source/'rawdict_utf16_65105_freq.txt.gz').read_bytes())
    if hashlib.sha256(raw).hexdigest()!=metadata['sha256']:raise ValueError('Dictionary source digest differs')
    rows=[]
    for line in raw.decode('utf-16').splitlines():
        word,frequency,flag,*syllables=line.split()
        key=''.join(syllables).lower().replace('ü','v')
        if not key.isascii() or not key.isalpha() or len(key)>32 or len(word.encode())>48:
            raise ValueError('Out-of-contract AOSP dictionary entry')
        rows.append((key,word,float(frequency)))
    if len(rows)!=metadata['rows']:raise ValueError('Dictionary row count differs')
    groups=defaultdict(list)
    for rank,(key,word,freq) in enumerate(sorted(rows,key=lambda r:(-r[2],r[0],r[1]))):
        groups[key].append((65535-rank,word))
    data=bytearray();offsets=[];previous=''
    for index,(key,entries) in enumerate(sorted(groups.items())):
        common=0
        if index%BLOCK==0:offsets.append(len(data))
        else:
            while common<min(len(previous),len(key)) and previous[common]==key[common]:common+=1
        suffix=key[common:].encode()
        data.extend(struct.pack('<BBH',common,len(suffix),len(entries)));data.extend(suffix)
        for score,word in sorted(entries,reverse=True):
            encoded=word.encode();data.append(len(encoded));data.extend(encoded)
        previous=key
    output=['/* Generated from AOSP data, Apache-2.0; see third_party/aosp/NOTICE. */',
            '/* Do not edit; python3 tools/generate_dictionary.py */',
            f'#define PINYIN_GROUPS {len(groups)}u',f'#define PINYIN_BLOCK {BLOCK}u',
            f'#define PINYIN_BLOCKS {len(offsets)}u',
            'static const uint32_t pinyin_blocks[] = {']
    for start in range(0,len(offsets),16):output.append(','.join(map(str,offsets[start:start+16]))+',')
    output+=['};','static const uint8_t pinyin_data[] =']
    for start in range(0,len(data),32):output.append('"'+''.join(f'\\x{b:02x}' for b in data[start:start+32])+'"')
    output+=[';','']
    (ROOT/'src/dictionary_data.h').write_text('\n'.join(output))
    print(f'{len(rows)} entries, {len(groups)} keys, {len(data)} bytes + {len(offsets)*4} index bytes')

if __name__=='__main__':generate()
