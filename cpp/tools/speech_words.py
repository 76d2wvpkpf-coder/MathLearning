# Tira as palavras de web/falar.js, para as duas versões dizerem exatamente o mesmo.
import re, json, subprocess
s=open('web/falar.js').read()
def block(name):
    a=s.index(f'const {name} = '); b=s.index(';\n',a); return s[a+len(name)+9:b]
js='console.log(JSON.stringify({W:%s,N:%s,G:%s,GE:%s,L:%s,SIGNS:%s}))'%(block('WORDS'),block('NAMES'),block('GREEK'),block('GREEK_EN'),block('LETTERS'),block('SIGNS'))
d=json.loads(subprocess.check_output(['node','-e',js]))
q=lambda x:json.dumps(x,ensure_ascii=False)
keys=list(d['W']['pt'])
assert all(list(d['W'][l])==keys or set(d['W'][l])==set(keys) for l in ('en','es'))
out=['// Gerado a partir de web/falar.js (cpp/tools/speech_words.py). Não editar à mão.','#pragma once','#include <map>','#include <string>','#include <utility>','#include <vector>','','namespace ml::speech {','','using Table = std::map<std::string, std::string>;','']
for l in ('pt','en','es'):
    out.append(f'inline const Table words_{l}{{'); out+= [f'    {{{q(k)}, {q(d["W"][l][k])}}},' for k in keys]; out.append('};')
for var,key in (('names','N'),('greek','G'),('greekEn','GE'),('letters','L')):
    out.append(f'inline const Table {var}{{'); out+=[f'    {{{q(k)}, {q(v)}}},' for k,v in d[key].items()]; out.append('};')
out.append('inline const std::vector<std::pair<std::string, std::string>> signs{'); out+=[f'    {{{q(a)}, {q(b)}}},' for a,b in d['SIGNS']]; out.append('};')
out+=['','}  // namespace ml::speech','']
open('cpp/core/src/speech_words.h','w').write('\n'.join(out))
