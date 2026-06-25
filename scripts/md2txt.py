import re, sys

with open(sys.argv[1], 'r', encoding='utf-8') as f:
    md = f.read()

txt = md
txt = re.sub(r'\[([^\]]+)\]\([^\)]+\)', r'\1', txt)  # [text](url) -> text
txt = re.sub(r'```\w*\n', '', txt)                      # opening ```
txt = txt.replace('```', '')                              # closing ```
txt = re.sub(r'`([^`]+)`', r'\1', txt)                   # inline code
txt = re.sub(r'\*\*([^*]+)\*\*', r'\1', txt)              # bold
txt = re.sub(r'^-{3,}$', '─' * 60, txt, flags=re.MULTILINE)  # hr
txt = re.sub(r'^> ', '  ', txt, flags=re.MULTILINE)       # blockquote
txt = re.sub(r'\n{3,}', '\n\n', txt)                      # blank lines

with open(sys.argv[2], 'w', encoding='utf-8') as f:
    f.write(txt)

print(f'OK: {len(txt)} chars')
