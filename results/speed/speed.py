"""Short speed test: 4 prompts x 2 rounds, 500 tokens each.

  python3 results/speed/speed.py ollama MODEL
  python3 results/speed/speed.py strata MODEL      (any OpenAI-compatible server on :8080)
"""
import json,sys,time,urllib.request
kind=sys.argv[1]; model=sys.argv[2]
# The published runs used a 14 KB Python file from Strata's install (setup.py of control 0.1.96).
# Any long source file works; the prompt is about 4,100 tokens.
code=open(sys.argv[3] if len(sys.argv)>3 else 'localbench.py').read()[:14000]
P={'story':'Write a short story about a lighthouse keeper who finds a radio.',
'code':'Write a C function that parses an unsigned 32-bit integer from a string with overflow checks, plus a small test main.',
'pt':'Explica em português europeu, em poucos parágrafos, como funciona a memória cache de um processador.',
'longprompt':'Summarise what this code does in five bullet points.\n\n'+code}
for run in range(2):
  for k,p in P.items():
    p=f'[{run}{time.time()}] '+p
    t=time.time()
    if kind=='strata':
        b={'model':model,'messages':[{'role':'user','content':p}],'max_tokens':500,'stream':False}
        r=json.load(urllib.request.urlopen(urllib.request.Request('http://127.0.0.1:8080/v1/chat/completions',json.dumps(b).encode(),{'Content-Type':'application/json'}),timeout=300))
        print(run,k,round(time.time()-t,1),'s',json.dumps(r.get('usage')),json.dumps(r.get('timings')),flush=True)
    else:
        b={'model':model,'messages':[{'role':'user','content':p}],'stream':False,'options':{'num_predict':500}}
        r=json.load(urllib.request.urlopen(urllib.request.Request('http://127.0.0.1:11434/api/chat',json.dumps(b).encode()),timeout=600))
        print(run,k,round(time.time()-t,1),'s gen',r['eval_count'],round(r['eval_count']/r['eval_duration']*1e9,1),'tok/s prompt',r['prompt_eval_count'],round(r['prompt_eval_count']/r['prompt_eval_duration']*1e9,1),'tok/s',flush=True)
