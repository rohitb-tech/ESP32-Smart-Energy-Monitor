from pathlib import Path
base=Path(__file__).resolve().parent
html=(base/'dashboard.html').read_text(encoding='utf-8')
(base/'Monitor/dashboard.h').write_text('const char PAGE[] PROGMEM = R"PAGE('+html+')PAGE";\n',encoding='utf-8')
