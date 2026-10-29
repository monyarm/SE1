# oldhelp2html.py <OldHelp.doc> <out dir>: the WorldEditor's old help (a Word 95 WinHelp source) as the
# HTML topics of its help book (Sources/Tools/WorldEditor/hlp); run once, the HTML is source now
import re, sys, html, os
d=open(sys.argv[1],'rb').read().decode('cp1250','replace')
out=sys.argv[2]
# the complete (second) copy of the text, from its first topic to the footnotes
a=d.index('Microsoft Word Document'); b=d.index('# scape_basics', a)
r=re.sub(r'[\x00-\x08\x0b\x0e-\x1f�]','',d[a:b])
# its start is cut off: the first copy has the first paragraph whole
first=d.index('SCape is the 3D engine'); firstend=d.index('The basic concept', first)
lead=re.sub(r'[\x00-\x08\x0b\x0e-\x1f�]','',d[first:firstend]).strip()
r=r[r.index('The basic concept'):]
r='# The basics of SCape\r'+lead+'\r'+r
r=r.replace('EMBED Word.Picture.6','').replace('‘','‘').replace('\x0c','\r')
pages=[('scape_basics','Basics.html'),('scape_brushes','Brushes.html'),('scape_models','Models.html'),
       ('scape_editormodels','EditorModels.html'),('wed_interface','Interface.html'),('wed_CSG','CSG.html'),
       ('wed_viewing','Viewing.html')]
ids=dict(pages); ids['wed_browser']='BrowserWindow.html'
topics=[]
for p in r.split('\r'):
    p=p.strip()
    if not p: continue
    m=re.match(r'^[#$]+\s*(.*)$',p)
    if m: topics.append([m.group(1),[]]); continue
    topics[-1][1].append(p)
assert len(topics)==len(pages), [t[0] for t in topics]
def links(t):
    t=html.escape(t, quote=False)
    for k,f in sorted(ids.items(), key=lambda x:-len(x[0])):
        # the jump's text, then its hidden topic id
        t=re.sub(r'(\S+(?: \S+)?)'+re.escape(k)+r'\b', lambda m: f'<A HREF="{f}">{m.group(1)}</A>', t)
    # jumps to topics the help never had
    return re.sub(r'(?<=[a-z])(?:wed|scape)_\w+', '', t)
for (tid,f),(title,ps) in zip(pages,topics):
    body='\n'.join(f'<P>{links(p)}</P>' for p in ps)
    open(os.path.join(out,f),'w',encoding='utf-8').write(f'''<HTML>
<HEAD>
   <META HTTP-EQUIV="Content-Type" CONTENT="text/html; charset=utf-8">
   <TITLE>{html.escape(title)}</TITLE>
</HEAD>
<BODY>
<H2>{html.escape(title)}</H2>
{body}
</BODY>
</HTML>
''')
    print(f, title, len(ps))
