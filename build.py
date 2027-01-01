from pathlib import Path
src=Path('src')
html=(src/'panel.html').read_text()
for name in ['fonts.css','model.js','graphs.js','controls.js']:
    html=html.replace('@@'+name,(src/name).read_text())
Path('docs/ui/mockup.html').write_text(html+'\n<!-- IBM Plex Sans\n'+Path('docs/ibm-plex-sans-OFL.txt').read_text()+'-->')
