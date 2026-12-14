from pathlib import Path
import re,subprocess
s=Path('paper.tex').read_text()
s=re.sub(r'&\\multicolumn.*?Metric&CUDD&Sylvan&CUDD&Sylvan',r'Metric&GCC CUDD&GCC Sylvan&Clang CUDD&Clang Sylvan',s,flags=re.S)
s=s.replace(r'\quad\=\quad\=\quad\=\kill','')
t=subprocess.run(['pandoc','-f','latex','-t','markdown-simple_tables-multiline_tables-grid_tables+pipe_tables-fenced_divs-raw_tex','--wrap=none','--standalone'],input=s,text=True,capture_output=True,check=True).stdout
t=t.replace('̄','')
t=re.sub(r'\[(\d+)\]\(#.*?\)\{reference-type=.*?\}',r'\1',t)
t=t.replace('> ::: tabbing','').replace('> :::','')
t=re.sub(r'^:::.*$','',t,flags=re.M)
t=re.sub(r'\n{3,}','\n\n',t)
Path('paper.md').write_text(t)
