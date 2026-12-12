"""Editable vector art for Hearthwild's Baby and Young life stages."""
from pathlib import Path
import json
import re
import xml.etree.ElementTree as ET

OUT = Path(__file__).parent
INK = "#203b40"
NAMES = {
    "GR01":"Spriggle","GR02":"Mossmellow","GR03":"Bellibloom","GR04":"Bramblebuck",
    "EM01":"Wickwyrm","EM02":"Coalcoat","EM03":"Kilnram","OD01":"Socktopus",
    "OD02":"Turnipunk","OD03":"Jellyjester","GE01":"Abacrab","GE02":"Bytebat",
}
DEFS = """
<defs>
 <linearGradient id="cream" x1="0" y1="0" x2=".7" y2="1"><stop stop-color="#fff4d5"/><stop offset="1" stop-color="#e8c791"/></linearGradient>
 <linearGradient id="leaf" x1="0" y1="0" x2="1" y2="1"><stop stop-color="#b6e6a7"/><stop offset="1" stop-color="#6eb38b"/></linearGradient>
 <linearGradient id="fire" x1="0" y1="0" x2="0" y2="1"><stop stop-color="#ffe89e"/><stop offset=".55" stop-color="#ffb36f"/><stop offset="1" stop-color="#ee7b66"/></linearGradient>
 <linearGradient id="lilac" x1="0" y1="0" x2=".8" y2="1"><stop stop-color="#d3bbef"/><stop offset="1" stop-color="#9786c5"/></linearGradient>
</defs>
<style>
.pet-eyes{transform-box:fill-box;transform-origin:center;animation:pet-blink 6.8s infinite}
@keyframes pet-blink{0%,43%,47%,100%{transform:scaleY(1)}45%{transform:scaleY(.08)}}
@media(prefers-reduced-motion:reduce){.pet-eyes{animation:none}}
</style>
"""

def eyes(y=137, gap=43, baby=True, wink=False, color=INK, cx=120):
    radius = 8 if baby else 6
    height = 11 if baby else 8
    left, right = cx-gap/2, cx+gap/2
    first = f'<ellipse cx="{left}" cy="{y}" rx="{radius}" ry="{height}" fill="{color}" stroke="none"/><circle cx="{left-2.2}" cy="{y-3.3}" r="2.4" fill="#fff8e6" stroke="none"/>'
    second = (f'<path d="M{right-8} {y}Q{right} {y-7} {right+8} {y}" fill="none" stroke-width="3.5"/>' if wink else
              f'<ellipse cx="{right}" cy="{y}" rx="{radius}" ry="{height}" fill="{color}" stroke="none"/><circle cx="{right-2.2}" cy="{y-3.3}" r="2.4" fill="#fff8e6" stroke="none"/>')
    return '<g class="pet-eyes" data-feature="eyes">'+first+second+'</g>'

def mouth(y=161, baby=True, cx=120, cheeky=False):
    if baby:
        line=f'<path d="M{cx-8} {y}Q{cx} {y+7} {cx+8} {y}" fill="none" stroke-width="3"/>'
    elif cheeky:
        line=f'<path d="M{cx-11} {y+1}Q{cx+2} {y+8} {cx+13} {y-3}" fill="none" stroke-width="3"/><path d="M{cx+6} {y+5}Q{cx+7} {y+13} {cx+13} {y+6}" fill="#eb9a9c" stroke-width="2"/>'
    else:
        line=f'<path d="M{cx-11} {y}Q{cx} {y+11} {cx+12} {y-1}" fill="none" stroke-width="3"/>'
    return '<g class="pet-mouth" data-feature="mouth">'+line+'</g>'

def cheeks(y=155, cx=120, gap=76):
    return f'<g fill="#ecad9c" opacity=".9" stroke="none"><ellipse cx="{cx-gap/2}" cy="{y}" rx="9" ry="5"/><ellipse cx="{cx+gap/2}" cy="{y}" rx="9" ry="5"/></g>'

def feet(young=False, color="#d6b585"):
    x1,x2,y=(86,153,204) if young else (91,149,207)
    return f'<ellipse cx="{x1}" cy="{y}" rx="18" ry="10" fill="{color}"/><ellipse cx="{x2}" cy="{y}" rx="18" ry="10" fill="{color}"/>'

def write_sprite(code, young, body):
    stage="young" if young else "baby"
    name=NAMES[code]
    svg=f'''<svg xmlns="http://www.w3.org/2000/svg" width="240" height="240" viewBox="0 0 240 240" role="img" aria-labelledby="title desc">
<title id="title">{name} — {stage.title()} stage</title>
<desc id="desc">A {stage} {name}, with {'growing species features and a lively, cheeky expression' if young else 'round proportions, tiny new features, and large curious eyes'}. Its eyes blink gently.</desc>
{DEFS}
<ellipse cx="120" cy="215" rx="{62 if young else 52}" ry="10" fill="#102f35" opacity=".13"/>
<g stroke="{INK}" stroke-width="4.2" stroke-linecap="round" stroke-linejoin="round">{body}</g>
</svg>'''
    ET.fromstring(svg)
    (OUT/f"{code}-{stage}.svg").write_text(svg)

def spriggle(y):
    if not y:
        body=feet(False,"#ad9073")+"""
<path d="M79 180Q52 187 52 168Q52 159 61 161" fill="none" stroke="#ad9073" stroke-width="8"/>
<ellipse cx="120" cy="177" rx="43" ry="34" fill="url(#cream)"/>
<circle cx="72" cy="104" r="23" fill="#b59b7f"/><circle cx="72" cy="104" r="13" fill="#edb4a9"/>
<circle cx="168" cy="104" r="23" fill="#b59b7f"/><circle cx="168" cy="104" r="13" fill="#edb4a9"/>
<path d="M57 137Q49 83 97 77Q106 69 116 73Q121 54 143 56Q141 71 126 78Q179 79 181 130L170 163L70 164Z" fill="url(#leaf)"/>
<path d="M71 139Q73 104 119 103Q163 105 168 139Q164 178 121 180Q78 180 71 139Z" fill="url(#cream)"/>
<path d="M121 79L130 66" fill="none" stroke="#558d74" stroke-width="2.5"/>
<path d="M83 182L72 170M156 182L168 170" fill="none" stroke="#c7a47a" stroke-width="9"/>
<path d="M113 186Q120 175 130 183Q125 194 114 193Z" fill="#7bb88d" stroke-width="2.5"/>
"""
        return body+eyes(137,45)+cheeks(153)+mouth(158)
    body=feet(True,"#ae8c71")+"""
<path d="M77 171Q44 178 43 154Q45 144 53 146" fill="none" stroke="#ad9073" stroke-width="9"/>
<ellipse cx="120" cy="165" rx="48" ry="43" fill="url(#cream)"/>
<circle cx="73" cy="91" r="25" fill="#b59b7f"/><circle cx="73" cy="91" r="15" fill="#edb4a9"/>
<circle cx="166" cy="90" r="25" fill="#b59b7f"/><circle cx="166" cy="90" r="15" fill="#edb4a9"/>
<path d="M59 126Q44 74 99 61Q114 57 125 60Q134 35 161 39Q157 61 138 65Q184 79 177 125L166 151L73 153Z" fill="url(#leaf)"/>
<path d="M73 122Q74 91 120 89Q161 90 166 122Q164 158 121 163Q80 162 73 122Z" fill="url(#cream)"/>
<path d="M126 61L151 46M135 67L157 84" fill="none" stroke="#558d74" stroke-width="3"/>
<path d="M85 167Q64 162 69 148M157 164Q177 154 169 144" fill="none" stroke="#c7a47a" stroke-width="10"/>
<path d="M117 182Q119 168 135 166Q134 180 119 189Q105 181 106 171Q115 173 117 182Z" fill="#78b58a" stroke-width="2.5"/>
"""
    return body+eyes(123,45,False,True)+cheeks(140)+mouth(145,False)

def mossmellow(y):
    capy=54 if y else 88
    body=feet(y,"#697d70")+f"""
<path d="M57 139Q39 122 53 107Q44 86 67 84Q74 65 94 75Q117 61 132 76Q154 62 168 81Q191 82 188 104Q205 119 191 138Q203 158 183 170Q182 192 161 188Q144 207 126 194Q104 206 91 190Q67 194 60 175Q39 171 46 153Q33 141 57 139Z" fill="url(#leaf)"/>
<path d="M77 {capy+25}L72 {capy+7}Q77 {capy-2} 83 {capy+10}L86 {capy+26}M155 {capy+26}L159 {capy+9}Q166 {capy} 171 {capy+8}L165 {capy+27}" fill="#d7ba8b"/>
<path d="M{62 if y else 64} {capy+10}Q75 {capy-15} 92 {capy+8}Q79 {capy+17} {62 if y else 64} {capy+10}ZM151 {capy+9}Q165 {capy-14} 180 {capy+9}Q164 {capy+17} 151 {capy+9}Z" fill="#e8ada0"/>
<circle cx="77" cy="{capy+2}" r="3" fill="#fff1cc" stroke="none"/><circle cx="166" cy="{capy+2}" r="3" fill="#fff1cc" stroke="none"/>
<path d="M70 134Q52 117 58 105L82 115M160 115L184 105Q190 120 173 136" fill="#729a7b"/>
<path d="M79 {120 if y else 130}Q83 {94 if y else 105} 120 {94 if y else 105}Q158 {94 if y else 105} 163 {120 if y else 130}L154 169Q140 185 119 183Q95 183 84 166Z" fill="url(#cream)"/>
<path d="M50 147Q60 135 69 146M172 165Q182 150 189 161" fill="none" stroke="#629d7d" stroke-width="3"/>
"""
    return body+eyes(134 if y else 142,44,not y,wink=y)+cheeks(153 if y else 160)+mouth(159 if y else 167,not y)

def bellibloom(y):
    if not y:
        body=feet(False,"#7aac82")+"""
<path d="M75 151Q52 147 53 128Q74 126 83 142M164 145Q175 128 192 133Q187 152 166 156" fill="url(#leaf)"/>
<path d="M76 133Q83 109 119 108Q157 109 164 137L177 182Q180 196 162 199Q120 210 79 197Q62 193 65 181Z" fill="url(#cream)"/>
<ellipse cx="120" cy="189" rx="52" ry="12" fill="#cfac7a" stroke-width="3"/>
<path d="M93 114Q69 100 79 76Q89 68 102 82Q103 61 121 59Q139 61 139 82Q155 67 165 82Q173 105 148 117Z" fill="#edaaa6"/>
<path d="M99 110Q117 116 140 109" fill="none" stroke="#ffcc8a" stroke-width="9"/>
<path d="M120 198V206" fill="none" stroke-width="3"/><circle cx="120" cy="211" r="5" fill="#ffcc8a" stroke-width="2"/>
"""
        return body+eyes(147,43)+cheeks(162)+mouth(168)
    body=feet(True,"#73b18b")+"""
<path d="M79 134Q49 124 48 104Q75 102 88 119M163 133Q191 123 192 102Q165 101 153 120" fill="url(#leaf)"/>
<path d="M81 115Q86 88 120 89Q154 88 160 116L174 176Q182 193 164 198Q120 211 76 198Q58 194 66 177Z" fill="url(#cream)"/>
<ellipse cx="121" cy="186" rx="53" ry="12" fill="#cbaa77" stroke-width="3"/>
<path d="M90 90Q65 91 65 69Q70 49 92 59Q98 35 120 42Q132 44 133 61Q157 43 170 60Q181 80 153 92Q146 112 126 99Q106 116 91 99Z" fill="#eda4a1"/>
<path d="M83 65L101 75M121 49L120 67M158 65L142 77" fill="none" stroke="#fbd4b5" stroke-width="3"/>
<circle cx="120" cy="83" r="15" fill="#ffcf7e" stroke-width="3"/>
<path d="M122 198V206" fill="none" stroke-width="3"/><circle cx="122" cy="212" r="6" fill="#ffce7e" stroke-width="2.5"/>
"""
    return body+eyes(139,43,False,True)+cheeks(153)+mouth(160,False)

def bramblebuck(y):
    if not y:
        body=feet(False,"#6a8068")+"""
<path d="M83 172L82 204M151 174L153 204" fill="none" stroke="#ae916c" stroke-width="14"/>
<ellipse cx="120" cy="173" rx="52" ry="31" fill="#bfa47c"/>
<path d="M75 164L57 157L66 175" fill="#91bb8b"/>
<path d="M88 129L63 116Q50 119 65 132L89 141M151 128L175 112Q187 117 173 132L153 141" fill="#b99d76"/>
<path d="M90 103Q120 81 150 104L157 148Q147 172 120 174Q89 171 84 147Z" fill="url(#cream)"/>
<path d="M100 104L98 93M142 104L146 93" fill="none" stroke="#8aab81" stroke-width="7"/>
<path d="M91 172Q120 184 148 170L142 189L123 185L106 192Z" fill="#8fbd90" stroke-width="3"/>
<g fill="#efe0b5" stroke="none"><circle cx="93" cy="174" r="4"/><circle cx="110" cy="180" r="4"/><circle cx="140" cy="178" r="4"/></g>
"""
        return body+eyes(134,42)+cheeks(150)+mouth(157)
    body=feet(True,"#5b7967")+"""
<path d="M77 161L74 204M150 162L158 203" fill="none" stroke="#a88b64" stroke-width="14"/>
<path d="M67 149Q79 125 112 133L150 124L170 140L153 178Q106 200 73 177Z" fill="#b69b73"/>
<path d="M69 154L49 145L58 166L73 168" fill="#8ab88b"/>
<path d="M105 137L118 123L132 139L146 123L154 141L169 139L159 159L147 155L143 176L127 165L111 168L116 151Z" fill="#87b78a"/>
<path d="M137 91L139 69Q162 53 179 75L174 116L153 131L134 113Z" fill="url(#cream)"/>
<path d="M140 79L120 66Q110 68 118 79L138 91M172 80L193 68Q203 73 190 87L175 95" fill="#af916c"/>
<path d="M145 70L139 51L143 37M141 52L129 46M168 68L176 46L173 34M176 49L187 40" fill="none" stroke="#93b98a" stroke-width="5"/>
<path d="M164 157L177 172L173 192" fill="none" stroke="#a88b64" stroke-width="9"/>
"""
    return body+eyes(94,24,False,cx=156)+cheeks(108,cx=156,gap=39)+mouth(117,False,cx=157)

def wickwyrm(y):
    if not y:
        body=feet(False)+"""
<path d="M75 151Q55 144 57 128L77 140M164 141L182 127Q187 148 166 157" fill="#e79c88"/>
<path d="M158 182Q180 184 180 170Q191 190 171 198L153 199" fill="url(#cream)"/>
<path d="M77 129Q76 104 120 104Q164 105 165 130L169 174Q170 205 121 208Q72 206 72 175Z" fill="url(#cream)"/>
<ellipse cx="121" cy="114" rx="35" ry="10" fill="#daba8d" stroke-width="3"/>
<path d="M87 120Q87 137 96 136Q105 134 102 120Q111 117 112 139Q121 150 126 133V119Q142 117 144 129Q152 135 155 122" fill="#fff5d8" stroke="#d0ad7e" stroke-width="2.5"/>
<path d="M120 111V92" fill="none" stroke-width="4"/>
<path d="M119 96Q101 90 107 75Q119 76 121 61Q141 81 133 91Q128 98 119 96Z" fill="url(#fire)" stroke-width="3"/>
<path d="M121 92Q115 87 122 80Q130 87 126 92" fill="#fff0af" stroke="none"/>
"""
        return body+eyes(151,43)+cheeks(168)+mouth(174)
    body=feet(True)+"""
<path d="M77 144Q48 139 49 116L65 116L78 132M164 130L180 113L183 127L196 125Q195 150 164 157" fill="#e39280"/>
<path d="M154 180Q190 185 188 161Q203 180 187 197Q175 207 146 197" fill="url(#cream)"/>
<path d="M78 114Q76 94 120 94Q163 94 164 116L167 172Q167 202 121 205Q75 204 73 174Z" fill="url(#cream)"/>
<ellipse cx="121" cy="100" rx="34" ry="10" fill="#d9b68a" stroke-width="3"/>
<path d="M84 106Q85 123 94 122Q102 121 100 106Q110 103 111 129Q119 141 125 123V106Q139 103 141 116Q150 128 155 107" fill="#fff6dc" stroke="#d0ad7e" stroke-width="3"/>
<path d="M120 98V76" fill="none" stroke-width="4"/>
<path d="M118 80Q89 74 99 54Q110 58 119 44Q129 35 125 25Q151 45 146 62Q142 79 126 82Z" fill="url(#fire)" stroke-width="3.5"/>
<path d="M119 75Q108 66 119 56Q126 61 128 54Q139 68 127 77" fill="#fff0af" stroke="none"/>
"""
    return body+eyes(137,45,False,True)+cheeks(154)+mouth(160,False,cheeky=True)

def coalcoat(y):
    if not y:
        body=feet(False,"#385455")+"""
<path d="M80 177Q58 172 57 157Q46 169 58 187L82 190" fill="#4e6868"/>
<ellipse cx="120" cy="176" rx="46" ry="33" fill="#6a8280"/>
<circle cx="77" cy="98" r="24" fill="#6a8280"/><circle cx="77" cy="98" r="12" fill="#db9c86"/>
<circle cx="165" cy="96" r="24" fill="#6a8280"/><circle cx="165" cy="96" r="12" fill="#db9c86"/>
<path d="M60 131Q59 92 121 88Q180 91 181 130Q178 180 122 185Q65 180 60 131Z" fill="#6a8280"/>
<path d="M95 177Q119 168 147 179L141 196Q121 204 99 195Z" fill="#edbf8d" stroke-width="3"/>
<path d="M115 91L121 81L129 91" fill="#6a8280" stroke-width="3"/>
<g fill="#e9a77e" stroke="none"><circle cx="78" cy="153" r="4"/><circle cx="85" cy="164" r="3"/><circle cx="161" cy="153" r="4"/></g>
"""
        return body+eyes(135,48,color="#ffcd87")+mouth(166)+f'<ellipse cx="120" cy="154" rx="8" ry="6" fill="{INK}" stroke="none"/>'
    body=feet(True,"#344f51")+"""
<path d="M76 172Q47 163 50 142Q38 153 46 176Q54 191 76 187" fill="#506a69"/>
<path d="M76 134Q97 117 128 119Q163 123 172 153L175 179L162 181L156 197L136 204L100 204L78 193L62 191L69 176L62 162Z" fill="#647e7b"/>
<path d="M74 116L59 94L64 73L84 77Q117 63 146 75L166 63L186 80L176 98L181 115Q167 155 123 161Q86 159 74 132Z" fill="#667f7d"/>
<path d="M69 81L78 98L88 84M166 76L158 94L177 83" fill="#dc9782" stroke-width="3"/>
<path d="M108 74L116 60L124 73L136 64L142 77" fill="#6f8983"/>
<path d="M90 159L105 167L120 161L136 173L152 162L156 181L142 195L119 200L94 188L83 177Z" fill="#edbc86" stroke-width="3"/>
<path d="M84 115L105 119M140 118L158 109" fill="none" stroke-width="3"/>
<g fill="#e8a17a" stroke="none"><circle cx="77" cy="141" r="3"/><circle cx="83" cy="150" r="3"/><circle cx="163" cy="140" r="3"/></g>
"""
    return body+eyes(131,46,False,color="#ffcd87")+f'<ellipse cx="122" cy="149" rx="9" ry="6" fill="{INK}" stroke="none"/>'+mouth(162,False,cheeky=True)

def kilnram(y):
    if not y:
        body=feet(False,"#82988b")+"""
<ellipse cx="120" cy="176" rx="48" ry="35" fill="#e7cba2"/>
<path d="M91 185Q120 174 150 185L147 199Q121 207 94 199Z" fill="#d0ac7c" stroke-width="3"/>
<path d="M85 115Q63 112 64 96Q71 90 81 105M156 111Q178 109 176 94Q168 89 159 103" fill="#97beb4"/>
<path d="M70 129Q71 99 120 97Q169 99 170 130L161 167Q148 188 120 189Q90 186 79 166Z" fill="url(#cream)"/>
<ellipse cx="121" cy="174" rx="8" ry="5" fill="#a38167" stroke="none"/>
<path d="M110 196Q117 186 120 181Q130 191 130 200" fill="#f5b47b" stroke-width="2"/>
"""
        return body+eyes(139,46)+cheeks(158)+mouth(166)
    body=feet(True,"#826d5c")+"""
<path d="M72 137Q76 108 121 112Q167 108 181 139L177 174Q168 196 122 197Q80 196 68 173Z" fill="#e3c398"/>
<path d="M84 151Q122 137 160 151L157 181Q124 194 86 180Z" fill="#b5906a" stroke-width="3"/>
<path d="M102 178Q94 165 107 159Q113 169 120 159Q124 148 125 145Q145 164 140 178Q124 190 108 181Z" fill="url(#fire)" stroke-width="2.5"/>
<path d="M86 119Q60 113 58 91Q55 74 73 73Q90 77 81 90Q77 96 70 88M155 119Q184 111 184 91Q187 73 169 74Q154 78 161 91Q165 96 173 88" fill="#8eb8ae" stroke-width="5"/>
<path d="M85 108Q86 84 121 84Q155 84 158 109L150 139Q138 154 121 153Q104 152 94 138Z" fill="url(#cream)"/>
"""
    return body+eyes(118,36,False,True)+cheeks(135,gap=60)+mouth(142,False)

def socktopus(y):
    body=""
    legcols=["#e1ab85","#a9c9af","#b6a4da","#efb2a3","#a4bdc7","#c1d694","#b6a4da","#e4bc96"]
    if not y:
        for i,(x,yy) in enumerate([(62,161),(79,184),(104,194),(132,197),(158,188),(176,165),(58,137),(181,136)]):
            body+=f'<path d="M{120+(x-120)*.65} {155+(yy-155)*.2}Q{x} {yy-9} {x} {yy}Q{x+6} {yy+12} {x+16} {yy-1}" fill="none" stroke="{legcols[i]}" stroke-width="17"/>'
        body+="""
<path d="M65 128Q65 83 120 81Q174 83 176 128L176 153Q171 185 121 187Q68 184 64 153Z" fill="url(#lilac)"/>
<path d="M69 103Q121 114 173 102L175 118Q120 129 66 117Z" fill="#f0c792" stroke-width="3"/>
<path d="M94 88L98 100M116 86L121 100M141 89L146 101" fill="none" stroke="#ead9ef" stroke-width="3"/>
<circle cx="97" cy="143" r="15" fill="#fff0ce" stroke-width="3"/><circle cx="97" cy="143" r="8" fill="#90a7b1" stroke-width="2"/>
<circle cx="146" cy="142" r="14" fill="#c1dec1" stroke-width="3"/>
<g class="pet-eyes" data-feature="eyes"><circle cx="93" cy="140" r="2" fill="#203b40" stroke="none"/><circle cx="101" cy="140" r="2" fill="#203b40" stroke="none"/><circle cx="93" cy="148" r="2" fill="#203b40" stroke="none"/><circle cx="101" cy="148" r="2" fill="#203b40" stroke="none"/><path d="M141 137L151 147M151 137L141 147" stroke-width="2.5"/></g>
"""
        return body+cheeks(165)+mouth(166)
    for i,(x,yy) in enumerate([(48,169),(74,193),(100,204),(133,205),(163,197),(188,176),(48,123),(192,120)]):
        body+=f'<path d="M{120+(x-120)*.65} {151+(yy-151)*.35}Q{x-7} {yy-8} {x} {yy}Q{x+9} {yy+15} {x+18} {yy-1}" fill="none" stroke="{legcols[i]}" stroke-width="19"/>'
    body+="""
<path d="M75 93Q87 63 121 65Q155 64 167 94L177 146Q173 176 123 182Q74 182 66 151Z" fill="url(#lilac)"/>
<path d="M75 93Q122 104 167 92L171 107Q123 121 71 107Z" fill="#eec58f" stroke-width="3"/>
<path d="M101 70L106 84M121 70L129 85M145 76L151 86" fill="none" stroke="#e9d5ed" stroke-width="3"/>
<circle cx="96" cy="134" r="15" fill="#fff0c8" stroke-width="3"/><circle cx="96" cy="134" r="9" fill="#879eae" stroke-width="2"/>
<circle cx="148" cy="131" r="13" fill="#b6d8bb" stroke-width="3"/>
<g class="pet-eyes" data-feature="eyes"><circle cx="92" cy="131" r="2" fill="#203b40" stroke="none"/><circle cx="100" cy="131" r="2" fill="#203b40" stroke="none"/><circle cx="92" cy="138" r="2" fill="#203b40" stroke="none"/><circle cx="100" cy="138" r="2" fill="#203b40" stroke="none"/><path d="M143 127L153 136M153 127L143 136" stroke-width="2.5"/></g>
"""
    return body+mouth(158,False,cheeky=True)

def turnipunk(y):
    if not y:
        body=feet(False,"#c0a7cb")+"""
<path d="M77 150Q61 145 58 159M163 151Q180 143 184 159" fill="none" stroke="#ddc8bd" stroke-width="12"/>
<path d="M69 135Q71 100 120 98Q170 101 172 139Q171 174 146 186L121 207L104 190Q69 178 69 135Z" fill="#e9ded0"/>
<path d="M71 155Q123 165 170 152Q163 178 146 186L121 207L104 190Q79 181 71 155Z" fill="#cbb3d7" stroke="none"/>
<path d="M69 135Q71 100 120 98Q170 101 172 139Q171 174 146 186L121 207L104 190Q69 178 69 135Z" fill="none"/>
<path d="M113 101Q97 81 101 69Q120 73 123 91Q130 68 146 69Q145 94 125 102" fill="#91c095" stroke-width="3.5"/>
"""
        return body+eyes(139,44)+cheeks(155)+mouth(163)
    body=feet(True,"#756b7c")+"""
<path d="M75 130Q52 136 53 159L69 161M165 132Q188 136 188 158L171 163" fill="#dfc9bb"/>
<path d="M73 119Q80 87 123 87Q166 90 172 125Q177 165 147 180L123 201L106 185Q66 177 64 140Z" fill="#e9dbcd"/>
<path d="M66 145Q118 158 173 144Q164 171 147 180L123 201L106 185Q77 178 66 159Z" fill="#c8afd4" stroke="none"/>
<path d="M73 119Q80 87 123 87Q166 90 172 125Q177 165 147 180L123 201L106 185Q66 177 64 140Z" fill="none"/>
<path d="M105 94L91 68L113 77L121 48L135 75L151 60L151 90L166 82L153 104" fill="#8fbb91"/>
<path d="M122 92L123 68M143 94L148 80" fill="none" stroke="#5b876e" stroke-width="3"/>
<path d="M83 122L105 128M137 126L157 118" fill="none" stroke-width="3"/>
"""
    return body+eyes(141,44,False,True)+cheeks(157)+mouth(164,False,cheeky=True)

def jellyjester(y):
    if not y:
        body=feet(False,"#af99cc")+"""
<path d="M82 157Q63 159 60 149M160 157Q178 155 180 146" fill="none" stroke="#c1adde" stroke-width="13"/>
<path d="M70 146Q73 110 120 109Q165 109 170 146L179 180Q181 200 158 203Q119 214 79 201Q59 198 63 181Z" fill="url(#lilac)"/>
<path d="M78 158Q74 177 83 185" fill="none" stroke="#eadcf4" stroke-width="7"/>
<path d="M90 116Q89 83 116 78Q136 71 143 91Q131 95 129 113Z" fill="#e6b779"/>
<circle cx="116" cy="78" r="8" fill="#eda8a2"/><path d="M87 113Q119 122 151 113L154 125Q119 136 85 125Z" fill="#9dc09f" stroke-width="3"/>
"""
        return body+eyes(151,44)+cheeks(167)+mouth(172)
    body=feet(True,"#aa93c8")+"""
<path d="M79 144Q55 142 48 126Q40 136 53 152L73 161M160 145Q181 138 187 122Q196 134 181 151L168 160" fill="#c0aadb"/>
<path d="M79 125Q86 100 122 100Q154 101 163 127L177 177Q181 199 158 204Q119 215 78 201Q60 197 66 178Z" fill="url(#lilac)"/>
<path d="M85 139L79 172Q78 182 86 187" fill="none" stroke="#e8d9f0" stroke-width="7"/>
<path d="M88 117Q71 94 62 101Q68 73 98 83Q119 56 142 64Q138 83 147 89Q169 72 180 95Q164 96 160 116Z" fill="#e7b87c"/>
<circle cx="62" cy="101" r="7" fill="#aed4aa"/><circle cx="142" cy="64" r="7" fill="#e8aaa3"/><circle cx="180" cy="95" r="7" fill="#aed4aa"/>
<path d="M86 116Q122 126 163 116L165 128Q121 140 83 129Z" fill="#94b59e" stroke-width="3"/>
"""
    return body+eyes(150,42,False,True)+cheeks(167)+mouth(173,False,cheeky=True)

def abacrab(y):
    if not y:
        body="""
<path d="M75 165L55 175L51 190M83 184L74 206M162 166L184 174L190 190M155 186L165 206" fill="none" stroke="#bd9973" stroke-width="9"/>
<path d="M76 143L61 132L49 128Q37 121 39 109L50 113L54 103Q67 109 64 123L79 133M165 142L179 131L181 117Q185 104 195 105L194 116L205 112Q209 128 191 135L174 150" fill="#d9b88b" stroke-width="3.5"/>
<path d="M66 149Q71 122 119 121Q168 122 176 150L172 176Q159 201 120 202Q79 201 66 177Z" fill="#d5b084"/>
<path d="M91 131L89 112M150 132L153 112" fill="none" stroke="#bd9973" stroke-width="8"/>
<circle cx="89" cy="109" r="18" fill="#fff1cc"/><circle cx="153" cy="109" r="18" fill="#fff1cc"/>
<circle cx="89" cy="110" r="25" fill="none" stroke="#5d817c" stroke-width="4"/><circle cx="153" cy="110" r="25" fill="none" stroke="#5d817c" stroke-width="4"/><path d="M114 109Q121 105 128 109" fill="none" stroke="#5d817c" stroke-width="3"/>
<path d="M94 165H149V187H94Z" fill="#f4dbae" stroke-width="2.5"/><path d="M100 176H143" fill="none" stroke="#7a948b" stroke-width="2.5"/>
<circle cx="112" cy="176" r="6" fill="#da9b87" stroke-width="1.5"/><circle cx="129" cy="176" r="6" fill="#9bc3a7" stroke-width="1.5"/>
"""
        return body+eyes(110,64,cx=121)+mouth(150,cx=121)
    body="""
<path d="M76 156L49 160L43 175M79 177L57 189L57 202M160 156L188 159L197 173M160 177L182 190L183 203" fill="none" stroke="#ba9470" stroke-width="9"/>
<path d="M84 185L77 209M155 185L163 209" fill="none" stroke="#ba9470" stroke-width="10"/>
<path d="M73 136L54 120L45 113Q31 107 33 92L46 98L48 83Q64 89 63 104L76 122M165 134L181 118L179 106Q181 90 194 85L196 103L209 98Q210 115 194 122L177 141" fill="#d7b386"/>
<path d="M66 141Q73 113 121 112Q170 113 177 143L174 173Q159 197 122 198Q82 197 67 172Z" fill="#d4ad80"/>
<path d="M89 117L88 95M151 116L154 94" fill="none" stroke="#bd9471" stroke-width="8"/>
<circle cx="88" cy="91" r="18" fill="#fff1cc"/><circle cx="154" cy="90" r="18" fill="#fff1cc"/>
<circle cx="88" cy="92" r="24" fill="none" stroke="#4f7471" stroke-width="4"/><circle cx="154" cy="91" r="24" fill="none" stroke="#4f7471" stroke-width="4"/><path d="M112 91Q121 86 130 91" fill="none" stroke="#4f7471" stroke-width="3"/>
<path d="M89 152H154V183H89Z" fill="#f1d3a3" stroke-width="3"/><path d="M95 162H148M95 175H148" fill="none" stroke="#7b9387" stroke-width="2.5"/>
<g stroke-width="1.5"><circle cx="107" cy="162" r="5" fill="#dc9985"/><circle cx="120" cy="162" r="5" fill="#dc9985"/><circle cx="131" cy="175" r="5" fill="#9cbd9f"/><circle cx="141" cy="175" r="5" fill="#9cbd9f"/></g>
"""
    return body+eyes(92,66,False,cx=121)+mouth(134,False,cx=121,cheeky=True)

def bytebat(y):
    if not y:
        body=feet(False,"#728c95")+"""
<path d="M84 145Q62 125 52 107L51 145Q47 156 54 170L65 164L78 180M156 145Q178 124 187 108L189 145Q195 156 186 170L177 164L162 180" fill="#7b9ba4"/>
<path d="M72 128L67 150L79 168M169 127L175 151L163 168" fill="none" stroke="#a9c4c6" stroke-width="3"/>
<path d="M77 113L74 82Q89 86 99 102M143 103Q154 85 170 83L165 116" fill="#7d9ba3"/>
<path d="M67 137Q70 102 120 100Q170 103 174 139L169 172Q158 199 120 200Q82 198 70 175Z" fill="#8cabb2"/>
<path d="M84 110L80 94L94 109M149 109L163 94L160 114" fill="#d9a8a6" stroke-width="2.5"/>
<path d="M104 166L111 177L117 165M127 165L133 177L141 165" fill="#fff0c9" stroke-width="2"/>
<circle cx="120" cy="188" r="5" fill="#eac68c" stroke-width="2"/>
"""
        return body+eyes(143,48,color="#203b40")+cheeks(160)+mouth(165)
    body=feet(True,"#718b94")+"""
<path d="M84 134Q65 103 34 92L42 123L30 140Q52 137 61 154L70 147L83 169M154 134Q174 101 207 91L199 124L211 143Q188 138 180 154L171 147L157 169" fill="#7897a1"/>
<path d="M42 101L68 131L60 143M198 101L174 132L181 144" fill="none" stroke="#adc6c8" stroke-width="3"/>
<path d="M86 113L82 71L103 95M140 96L160 70L161 115" fill="#7e9aa3"/>
<path d="M76 132Q81 103 120 101Q161 103 168 133L164 168Q157 195 121 198Q85 196 76 170Z" fill="#8ba7af"/>
<path d="M88 103L88 83L99 99M145 99L155 83L154 106" fill="#d8a7a9" stroke-width="2.5"/>
<path d="M105 160L112 174L119 159M125 159L132 173L139 159" fill="#fff0c9" stroke-width="2.5"/>
<rect x="111" y="181" width="20" height="12" rx="3" fill="#d8bc8d" stroke-width="2"/>
"""
    return body+eyes(138,45,False,True)+cheeks(154)+mouth(160,False)

RENDERERS={"GR01":spriggle,"GR02":mossmellow,"GR03":bellibloom,"GR04":bramblebuck,"EM01":wickwyrm,"EM02":coalcoat,"EM03":kilnram,"OD01":socktopus,"OD02":turnipunk,"OD03":jellyjester,"GE01":abacrab,"GE02":bytebat}
for code, renderer in RENDERERS.items():
    for young in (False,True):
        write_sprite(code,young,renderer(young))

# Keep the original adult illustrations, adding only a gentle eye animation.
for code in NAMES:
    path=OUT/f"{code}.svg"
    adult=path.read_text()
    if 'data-growth-animation="adult-blink"' in adult:
        continue
    closed={
        "GR02":'M92 130Q101 139 109 130M132 130Q141 139 149 130',
        "OD03":'M101 143Q108 135 114 144M138 143Q145 134 152 141',
    }
    eye_nodes=[]
    for found in re.finditer(r'<(?:ellipse|circle)\b[^>]*/>',adult):
        attrs=dict(re.findall(r'([\w-]+)="([^"]*)"',found.group(0)))
        fill=attrs.get("fill","")
        if fill=="#203b40" and (float(attrs.get("rx",0))>=4 or float(attrs.get("r",0))>=4):
            eye_nodes.append(found)
        elif code=="EM02" and fill=="#ffcc86":
            eye_nodes.append(found)
        elif code=="GE02" and fill in ("#f7cb82","#add6c0"):
            eye_nodes.append(found)
        elif fill in ("#fff9eb","#fff7df","#e9fff2") and "stroke" in attrs:
            eye_nodes.append(found)
    if code in closed:
        match=re.search(r'<path d="'+re.escape(closed[code])+r'"[^>]*/>',adult)
        if match:
            eye_nodes=[match]
    if code=="OD01":
        match=re.search(r'<circle cx="95" cy="121".*?<path d="M146 115L156 124M156 115L146 124"[^>]*/>',adult,re.S)
        if match:
            eye_nodes=[match]
    if not eye_nodes:
        raise RuntimeError(f"Could not locate adult eyes: {code}")
    start,end=min(m.start() for m in eye_nodes),max(m.end() for m in eye_nodes)
    adult=adult[:start]+'<g class="pet-eyes" data-feature="eyes" data-growth-animation="adult-blink">'+adult[start:end]+'</g>'+adult[end:]
    animation=DEFS[DEFS.index("<style>"):DEFS.index("</style>")+len("</style>")]
    adult=adult.replace("</defs>","</defs>\n"+animation,1)
    ET.fromstring(adult)
    path.write_text(adult)

room='''<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="600" viewBox="0 0 1000 600" role="img" aria-labelledby="title desc">
<title id="title">A warm room at the Hearth</title><desc id="desc">Sunlight falls through a leafy garden window onto a cozy room with a little bed, a food bowl, a toy ball, and a glowing hearth.</desc>
<defs>
 <linearGradient id="wall" x1="0" y1="0" x2="0" y2="1"><stop stop-color="#345b4c"/><stop offset="1" stop-color="#234b41"/></linearGradient>
 <linearGradient id="sky" x1="0" y1="0" x2="0" y2="1"><stop stop-color="#f7ddaa"/><stop offset=".6" stop-color="#c9dfbc"/><stop offset="1" stop-color="#97bd9c"/></linearGradient>
 <linearGradient id="floor" x1="0" y1="0" x2="0" y2="1"><stop stop-color="#9b815b"/><stop offset="1" stop-color="#6c654a"/></linearGradient>
 <radialGradient id="sunlight"><stop stop-color="#ffe5a7" stop-opacity=".32"/><stop offset="1" stop-color="#ffe5a7" stop-opacity="0"/></radialGradient>
 <radialGradient id="warm"><stop stop-color="#ffc773" stop-opacity=".35"/><stop offset="1" stop-color="#ffc773" stop-opacity="0"/></radialGradient>
</defs>
<rect width="1000" height="600" fill="url(#wall)"/>
<g stroke="#173a35" stroke-width="3" opacity=".3"><path d="M0 370H1000M0 378H1000M53 0V370M947 0V370"/></g>
<path d="M0 380H1000V600H0Z" fill="url(#floor)"/>
<g stroke="#554d3b" stroke-width="3" opacity=".38"><path d="M0 422H1000M0 484H1000M0 560H1000M91 380L20 600M280 380L231 600M473 380L461 600M673 380L711 600M868 380L946 600"/><path d="M108 444L184 448M754 527L850 531M352 580L412 581" stroke="#d0b17b" stroke-linecap="round"/></g>
<ellipse cx="505" cy="482" rx="278" ry="86" fill="#b7bc8e" opacity=".7"/>
<ellipse cx="505" cy="479" rx="257" ry="73" fill="none" stroke="#6f9179" stroke-width="8"/>
<ellipse cx="505" cy="479" rx="235" ry="60" fill="none" stroke="#e0d39a" stroke-width="3" opacity=".7"/>
<!-- Garden window. -->
<g stroke="#173b34" stroke-width="8" stroke-linejoin="round">
 <path d="M92 306V121Q92 58 158 58H330Q391 58 391 121V306Z" fill="#715f46"/>
 <path d="M111 285V124Q111 78 160 78H328Q372 78 372 124V285Z" fill="url(#sky)" stroke-width="4"/>
</g>
<circle cx="187" cy="135" r="33" fill="#fff0ba"/>
<path d="M110 244Q160 169 213 223Q273 151 332 211Q356 203 373 222V284H110Z" fill="#a2c69c"/>
<path d="M110 265Q160 223 224 263Q279 217 373 256V285H110Z" fill="#6fa78c"/>
<path d="M230 82V286M111 175H372" fill="none" stroke="#d9c296" stroke-width="10"/>
<path d="M111 290H375L389 305H94Z" fill="#b49b6d" stroke="#203b37" stroke-width="5"/>
<path d="M137 309L248 305L584 600H245Z" fill="#ffdfa2" opacity=".08"/>
<g fill="#5b8e70"><path d="M80 80Q48 112 64 174L93 196L88 91ZM400 80Q432 111 417 174L391 199L395 92Z"/><path d="M65 175L91 198L81 289L54 291Z"/><path d="M415 175L389 199L401 289L429 289Z"/></g>
<path d="M62 176L86 188M397 188L421 175" fill="none" stroke="#e3c18b" stroke-width="6"/>
<!-- Quiet shelf and little treasures. -->
<g stroke="#203e35" stroke-width="4" stroke-linejoin="round">
 <path d="M463 135H639V149H463Z" fill="#a7895a"/><path d="M479 151V166M622 151V166" fill="none"/>
 <path d="M481 134V95H495V134M496 134L500 88L513 91L510 134M517 134V103H533V134" fill="#c79f85"/>
 <path d="M561 134L555 108H590L585 134Z" fill="#b0bd91"/>
 <path d="M573 108Q547 102 547 84Q567 86 573 102Q574 77 593 76Q595 100 573 108Z" fill="#80b18a"/>
 <path d="M610 133V111H626V133Z" fill="#dfbd7d"/><path d="M612 110Q608 94 618 91Q626 100 622 111" fill="#ffc978" stroke-width="2"/>
</g>
<!-- Rounded stone hearth. -->
<g stroke="#203d36" stroke-width="6" stroke-linejoin="round">
 <path d="M747 377V261Q747 203 805 203H883Q937 203 937 261V377Z" fill="#78907a"/>
 <path d="M772 367V276Q772 231 815 231H873Q913 231 913 276V367Z" fill="#263f37" stroke-width="4"/>
 <path d="M735 195H949V212H735Z" fill="#b09a72"/>
 <path d="M766 193L778 106H907L918 193Z" fill="#637c68"/>
 <path d="M772 140H914M787 105L784 139M846 142V189M898 106L903 139" fill="none" stroke="#8f9c7b" stroke-width="3"/>
 <path d="M728 376H953L969 394H716Z" fill="#9c9879"/>
 <path d="M793 348L876 329M807 329L887 352" fill="none" stroke="#a07c53" stroke-width="11"/>
 <path d="M814 350Q792 316 815 301Q822 320 838 296Q851 280 846 262Q886 302 879 332Q871 355 843 359Z" fill="#eaa171" stroke-width="3"/>
 <path d="M833 352Q821 333 837 321Q843 330 851 311Q866 337 850 354Z" fill="#ffe5a0" stroke="none"/>
</g>
<circle cx="844" cy="328" r="156" fill="url(#warm)"/>
<!-- A small cushioned bed and a favorite blanket. -->
<g stroke="#203d37" stroke-width="5" stroke-linejoin="round">
 <path d="M97 469L91 422Q113 388 197 389Q280 389 300 424L293 471Q271 495 196 497Q121 494 97 469Z" fill="#8f7958"/>
 <ellipse cx="196" cy="433" rx="99" ry="40" fill="#b6b08b"/>
 <ellipse cx="194" cy="431" rx="79" ry="28" fill="#d8c79a" stroke-width="3"/>
 <path d="M158 412Q197 398 240 416L247 460Q211 472 173 455Z" fill="#a0bda1" stroke-width="3"/>
 <path d="M178 418L184 454M199 411L208 463M223 415L231 462" fill="none" stroke="#6f9b84" stroke-width="3"/>
</g>
<!-- Toy and food bowl. -->
<g stroke="#203d37" stroke-width="4">
 <circle cx="365" cy="493" r="28" fill="#d8a198"/><path d="M345 474Q368 496 383 473M345 512Q369 496 382 514" fill="none" stroke="#ffe0a8" stroke-width="8"/>
 <ellipse cx="829" cy="477" rx="66" ry="16" fill="#183c34" opacity=".2" stroke="none"/>
 <path d="M770 457L781 482Q831 503 879 481L889 456Z" fill="#98b6a0"/><ellipse cx="829" cy="456" rx="59" ry="16" fill="#dbcd9e"/>
 <g fill="#b18c63" stroke="none"><circle cx="797" cy="455" r="7"/><circle cx="816" cy="459" r="7"/><circle cx="837" cy="451" r="7"/><circle cx="855" cy="456" r="7"/></g>
</g>
<g fill="#d2c392" opacity=".5"><circle cx="477" cy="231" r="2"/><circle cx="344" cy="346" r="2.5"/><circle cx="604" cy="303" r="2"/><circle cx="553" cy="195" r="2.5"/><circle cx="446" cy="390" r="2"/></g>
<ellipse cx="274" cy="316" rx="260" ry="231" fill="url(#sunlight)"/>
</svg>'''
(OUT/"pet-room.svg").write_text(room)
ET.fromstring(room)

def item(name, title, body):
    svg=f'''<svg xmlns="http://www.w3.org/2000/svg" width="120" height="120" viewBox="0 0 120 120" role="img" aria-labelledby="title">
<title id="title">{title}</title><ellipse cx="60" cy="105" rx="35" ry="6" fill="#153b35" opacity=".12"/><g stroke="#203b40" stroke-width="3.5" stroke-linecap="round" stroke-linejoin="round">{body}</g></svg>'''
    (OUT/f"{name}.svg").write_text(svg)
    ET.fromstring(svg)

item("food-berry","A handful of sweet trail berries",'''
<path d="M58 46Q42 27 45 17Q60 21 63 37Q69 18 83 20Q83 40 65 47" fill="#80b58a"/>
<path d="M61 43L61 58" fill="none" stroke="#6f986f" stroke-width="4"/>
<circle cx="43" cy="67" r="24" fill="#cc7f91"/><circle cx="77" cy="68" r="24" fill="#d28a9c"/><circle cx="60" cy="88" r="22" fill="#ba7189"/>
<path d="M30 56L34 54M67 56L71 54M48 79L51 77" stroke="#ffd4bc" stroke-width="5"/>
<g fill="#edb6a9" stroke="none"><circle cx="43" cy="72" r="2.5"/><circle cx="80" cy="74" r="2.5"/><circle cx="64" cy="89" r="2.5"/></g>
''')
item("food-meal","A warm trail meal in a little bowl",'''
<path d="M17 67L28 94Q60 113 93 94L103 67Z" fill="#92b59c"/><ellipse cx="60" cy="66" rx="43" ry="18" fill="#d6c295"/>
<path d="M27 62Q26 42 43 40Q44 23 62 28Q80 26 84 42Q100 44 93 64Q67 78 27 62Z" fill="#e5c38b" stroke-width="3"/>
<path d="M42 42L40 54M62 33L61 46M81 43L77 55" stroke="#b79568" stroke-width="3"/>
<path d="M42 87Q59 93 78 86" fill="none" stroke="#d7ddbb" stroke-width="3"/>
''')
item("food-stew","A hearty garden stew",'''
<path d="M19 61L25 91Q58 110 94 92L102 61Z" fill="#cb9e78"/><ellipse cx="60" cy="61" rx="41" ry="18" fill="#9b755b"/>
<ellipse cx="60" cy="60" rx="34" ry="12" fill="#d8b77c" stroke-width="2"/>
<g stroke-width="2"><path d="M35 57L43 50L49 59L41 66Z" fill="#eaab7e"/><path d="M69 57L77 50L85 59L77 66Z" fill="#7eac83"/><path d="M51 63L57 55L66 63L58 70Z" fill="#e9cf95"/></g>
<path d="M17 66Q4 60 8 78Q11 85 23 81M102 66Q115 60 111 78Q108 84 98 81" fill="none" stroke="#af8765" stroke-width="6"/>
<path d="M44 35Q35 28 43 20M62 34Q55 27 64 17M80 35Q73 29 81 22" fill="none" stroke="#bdc8a9" stroke-width="4"/>
''')
item("toy-ball","A striped play ball",'''
<circle cx="60" cy="63" r="39" fill="#dd9d92"/>
<path d="M30 38Q62 66 87 36M30 89Q61 67 89 89" fill="none" stroke="#ffe0a2" stroke-width="12"/>
<path d="M43 31Q29 49 29 62" fill="none" stroke="#f6c2aa" stroke-width="4"/>
<circle cx="61" cy="63" r="9" fill="#9bbd9b" stroke-width="3"/>
''')
item("item-growth-treat","A small growth treat wrapped in a leaf",'''
<path d="M38 76Q23 58 37 40Q51 26 67 39Q82 29 91 44Q103 67 85 86Q65 102 43 86Z" fill="#e6c18a"/>
<path d="M31 71Q54 60 84 89Q64 108 42 91Z" fill="#8ebc8e"/>
<path d="M40 83L67 91M48 77L75 88" fill="none" stroke="#5d8c71" stroke-width="2.5"/>
<path d="M64 42L68 52L79 55L69 60L66 71L61 61L50 58L60 53Z" fill="#ffe8aa" stroke-width="2"/>
''')
item("item-training-charm","A little training charm",'''
<path d="M38 29Q60 10 82 29L75 51H45Z" fill="#b39aca"/>
<path d="M44 28L51 47M76 28L69 47" fill="none" stroke="#d9c2e5" stroke-width="4"/>
<circle cx="60" cy="72" r="30" fill="#e4bd7e"/>
<circle cx="60" cy="72" r="20" fill="#f4d89b" stroke-width="2.5"/>
<path d="M60 57L65 67L77 70L67 78L68 89L59 83L49 88L51 76L43 69L54 67Z" fill="#a2bf92" stroke-width="2"/>
''')

catalog=json.loads((OUT/"art-catalog.json").read_text())
catalog["stages"]={code:{"baby":f"{code}-baby.svg","young":f"{code}-young.svg","adult":f"{code}.svg"} for code in NAMES}
catalog["petRoom"]="pet-room.svg"
catalog["foods"]={key:f"food-{key}.svg" for key in ("berry","meal","stew")}
catalog["toys"]={"ball":"toy-ball.svg"}
catalog["growthItems"]={"treat":"item-growth-treat.svg","trainingCharm":"item-training-charm.svg"}
catalog["animation"]={"eyes":"pet-eyes","mouth":"pet-mouth","builtIn":"gentle blink","reducedMotion":True}
(OUT/"art-catalog.json").write_text(json.dumps(catalog,indent=2))
print("Created 24 stage sprites, cozy room, 3 foods, toy ball, and 2 growth items.")
