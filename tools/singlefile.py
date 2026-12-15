"""Bundle the app into one HTML file: the database and every font are embedded, so the file opens by double-click
and works without a connection.   python3 singlefile.py <site dir> <out.html>"""
import sys, re, base64, os
site, out = sys.argv[1], sys.argv[2]
s = open(os.path.join(site, 'index.html'), encoding='utf-8').read()
# index.html is either a whole document (as kept in this repository) or a bare fragment that starts with its <title> line
whole = s.lstrip().lower().startswith('<!doctype')
if whole:
    head, body = s.split('<div class="wrap">', 1)
else:
    title = s[:s.index('\n')]; rest = s[s.index('\n') + 1:]
    head, body = rest.split('<div class="wrap">', 1)
# the interface fonts come from Google Fonts: load them without holding up the page where that host is slow or blocked
n = head.count('<link rel="stylesheet" href="https://fonts.googleapis.com')
head = head.replace('<link rel="stylesheet" href="https://fonts.googleapis.com', '<link rel="stylesheet" media="print" onload="this.media=\'all\'" href="https://fonts.googleapis.com')
assert n == 1
def font(m):
    b = open(os.path.join(site, 'fonts', m.group(1)), 'rb').read()
    return 'url(data:font/woff2;base64,' + base64.b64encode(b).decode() + ')'
head, nf = re.subn(r'url\(fonts/([^)]+\.woff2)\)', font, head)
data = open(os.path.join(site, 'data.js'), encoding='utf-8').read()
assert '</script' not in data.lower() and '<!--' not in data
tag = '<script src="data.js" charset="utf-8"></script>'
assert (head + body).count(tag) == 1
if whole:
    doc = head + '<div class="wrap">' + body
else:
    doc = ('<!doctype html>\n<html lang="en">\n<head>\n<meta charset="utf-8">\n<meta name="viewport" content="width=device-width, initial-scale=1, viewport-fit=cover">\n'
           + title + '\n' + head + '</head>\n<body>\n<div class="wrap">' + body + '\n</body>\n</html>\n')
doc = doc.replace(tag, '<script>' + data + '</script>')
assert doc.lower().count('<!doctype') == 1 and doc.count('<head>') == 1 and doc.count('</head>') == 1
assert 'url(fonts/' not in doc and 'src="data.js"' not in doc
open(out, 'w', encoding='utf-8').write(doc)
print('fonts embedded', nf, '| size', round(len(doc.encode()) / 1e6, 2), 'MB')
