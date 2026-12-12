from pathlib import Path
import json
import xml.etree.ElementTree as ET

OUT = Path(__file__).parent
INK = "#203b40"

def sprite(code, name, body):
    svg = f'''<svg xmlns="http://www.w3.org/2000/svg" width="240" height="240" viewBox="0 0 240 240" role="img" aria-labelledby="title desc">
<title id="title">{name}</title><desc id="desc">An original Hearthwild companion, illustrated with expressive eyes, warm colors, and a hand-drawn outline.</desc>
<defs>
  <linearGradient id="cream" x1="0" y1="0" x2=".7" y2="1"><stop stop-color="#fff4d5"/><stop offset="1" stop-color="#e8c791"/></linearGradient>
  <linearGradient id="leaf" x1="0" y1="0" x2="1" y2="1"><stop stop-color="#b6e6a7"/><stop offset="1" stop-color="#6eb38b"/></linearGradient>
  <linearGradient id="fire" x1="0" y1="0" x2="0" y2="1"><stop stop-color="#ffe89e"/><stop offset=".55" stop-color="#ffb36f"/><stop offset="1" stop-color="#ee7b66"/></linearGradient>
  <linearGradient id="lilac" x1="0" y1="0" x2=".8" y2="1"><stop stop-color="#d3bbef"/><stop offset="1" stop-color="#9786c5"/></linearGradient>
</defs>
<ellipse cx="122" cy="215" rx="68" ry="11" fill="#102f35" opacity=".13"/>
<g stroke="{INK}" stroke-width="4.5" stroke-linecap="round" stroke-linejoin="round">{body}</g></svg>'''
    (OUT / f"{code}.svg").write_text(svg)
    ET.fromstring(svg)

sprite("GR01", "Spriggle", '''
<path d="M69 173C42 178 35 155 47 143C54 135 61 145 56 151" fill="none" stroke="#ae8c71" stroke-width="10"/>
<ellipse cx="84" cy="199" rx="20" ry="12" fill="#ae8c71"/><ellipse cx="151" cy="200" rx="20" ry="12" fill="#ae8c71"/>
<ellipse cx="118" cy="161" rx="53" ry="48" fill="url(#cream)"/>
<path d="M88 168Q63 161 70 144M151 168Q173 151 165 142" fill="none" stroke="#c7a47a" stroke-width="12"/>
<circle cx="72" cy="89" r="28" fill="#b59b7f"/><circle cx="72" cy="89" r="16" fill="#ecb3a7"/><circle cx="164" cy="87" r="27" fill="#b59b7f"/><circle cx="164" cy="87" r="15" fill="#ecb3a7"/>
<path d="M58 122C45 80 69 50 109 48Q116 19 154 29Q149 48 133 55C175 61 188 96 172 128L160 151L75 150Z" fill="url(#leaf)"/>
<path d="M111 49Q125 33 148 32M119 53Q147 59 161 85" fill="none" stroke="#558d74" stroke-width="3"/>
<path d="M74 121C76 90 92 79 119 79C146 78 166 95 163 123C160 148 143 158 118 158C94 158 78 147 74 121Z" fill="url(#cream)"/>
<ellipse cx="96" cy="118" rx="5.5" ry="8" fill="#203b40" stroke="none"/><ellipse cx="143" cy="118" rx="5.5" ry="8" fill="#203b40" stroke="none"/>
<circle cx="94" cy="115" r="1.8" fill="#fff9eb" stroke="none"/><circle cx="141" cy="115" r="1.8" fill="#fff9eb" stroke="none"/>
<ellipse cx="119" cy="131" rx="6" ry="4" fill="#b48175" stroke="none"/><path d="M119 136Q114 142 109 137M119 136Q124 142 129 137" fill="none" stroke-width="2.5"/>
<ellipse cx="84" cy="132" rx="9" ry="5" fill="#eeb7a1" stroke="none"/><ellipse cx="153" cy="132" rx="9" ry="5" fill="#eeb7a1" stroke="none"/>
<path d="M117 176Q122 164 135 163Q135 178 117 184Q103 174 104 165Q113 165 117 176" fill="#73b08a" stroke-width="2.5"/>
<path d="M67 142L56 158L78 155M167 140L183 156L162 156" fill="#77b68f"/>
''')

sprite("GR02", "Mossmellow", '''
<path d="M76 188L73 207H91L93 190M147 188L148 207H166L163 187" fill="#697d70"/>
<path d="M48 134Q30 112 51 99Q38 77 63 70Q69 48 94 59Q112 40 130 58Q154 41 167 65Q193 63 190 88Q214 100 196 123Q210 145 188 157Q189 182 164 183Q154 204 132 192Q110 207 93 190Q66 199 59 177Q36 176 43 155Q28 143 48 134Z" fill="url(#leaf)"/>
<path d="M70 87Q49 67 54 47Q55 39 63 42L76 61M167 83Q184 62 177 44L165 42L158 63" fill="#d7ba8b"/>
<path d="M43 45Q54 22 76 39L78 48Q56 55 43 45ZM156 39Q172 23 186 41L184 48Q167 52 156 44Z" fill="#e4aa9d"/>
<circle cx="57" cy="38" r="3" fill="#fff1cc" stroke="none"/><circle cx="172" cy="36" r="3" fill="#fff1cc" stroke="none"/>
<path d="M65 119Q51 95 66 90L85 102M159 103L178 90Q193 99 176 120" fill="#709b7e"/>
<path d="M80 114Q87 90 121 92Q156 92 162 119L153 163Q139 181 119 180Q95 179 84 163Z" fill="url(#cream)"/>
<path d="M92 130Q101 139 109 130M132 130Q141 139 149 130" fill="none" stroke-width="3.5"/>
<ellipse cx="120" cy="150" rx="8" ry="6" fill="#8d7d6b" stroke="none"/><path d="M120 157V162M110 164Q120 171 130 164" fill="none" stroke-width="2.5"/>
<ellipse cx="87" cy="148" rx="9" ry="5" fill="#e9ad9b" stroke="none"/><ellipse cx="154" cy="148" rx="9" ry="5" fill="#e9ad9b" stroke="none"/>
<path d="M60 138Q67 126 73 138M165 170Q175 156 182 168M100 68Q110 57 117 68" fill="none" stroke="#629d7d" stroke-width="3"/>
''')

sprite("GR03", "Bellibloom", '''
<path d="M91 185Q66 198 63 211Q86 216 105 201M145 185Q169 198 175 210Q150 218 134 201" fill="#73b18b"/>
<path d="M72 129Q43 115 43 91Q74 90 88 112M166 130Q194 115 194 92Q165 89 153 112" fill="url(#leaf)"/>
<path d="M80 106Q84 78 119 76Q155 77 161 110L174 169Q188 188 170 193Q122 209 70 193Q53 188 66 171Z" fill="url(#cream)"/>
<ellipse cx="120" cy="183" rx="56" ry="14" fill="#c9a472"/>
<path d="M67 175Q117 191 174 175M91 166L93 126" fill="none" stroke="#fff7da" stroke-width="6"/>
<path d="M93 74C62 75 56 50 75 40C87 30 103 40 108 51C102 23 130 16 141 38C146 45 142 52 140 55C160 32 183 50 170 69C163 81 151 79 145 78C161 95 142 112 125 98C114 119 89 109 94 88C74 102 61 81 79 71Z" fill="#eea5a1"/>
<path d="M120 45L121 60M80 54L98 64M158 58L142 67" fill="none" stroke="#fbd4b5" stroke-width="3"/>
<circle cx="122" cy="74" r="18" fill="#ffcf7e"/>
<ellipse cx="99" cy="130" rx="5" ry="7" fill="#203b40" stroke="none"/><ellipse cx="143" cy="130" rx="5" ry="7" fill="#203b40" stroke="none"/>
<path d="M112 143Q121 154 131 143" fill="none" stroke-width="3"/>
<ellipse cx="85" cy="143" rx="8" ry="4.5" fill="#e5a79c" stroke="none"/><ellipse cx="157" cy="143" rx="8" ry="4.5" fill="#e5a79c" stroke="none"/>
<path d="M122 191V201" fill="none"/><circle cx="122" cy="207" r="7" fill="#ffce7e"/>
''')

sprite("GR04", "Bramblebuck", '''
<path d="M66 154L61 204L77 207L90 155M143 149L148 205L166 205L166 141" fill="#947657"/>
<path d="M59 201L77 202V212H58ZM148 201H168L171 212H148Z" fill="#405f55"/>
<path d="M59 140Q52 164 68 176Q105 188 154 163L176 123L155 94L128 117Q89 111 59 140Z" fill="#b1946c"/>
<path d="M56 145Q44 130 36 130L44 150L58 156" fill="#82ad81"/>
<path d="M120 118L138 101L143 120L159 106L160 129L177 124L165 148L149 150L145 165L132 153L119 156L125 137L113 130Z" fill="#81b28b"/>
<path d="M145 94L150 57Q176 51 185 72L178 98L161 109Z" fill="url(#cream)"/>
<path d="M152 66L130 49Q123 41 136 38L157 47M175 66L198 55Q209 53 206 64L184 79" fill="#ad8b64"/>
<path d="M152 50L143 31L145 16M144 33L129 24M146 25L158 18M177 52L184 28L182 14M184 31L200 21M182 23L169 16" fill="none" stroke="#a1c58e" stroke-width="6"/>
<path d="M130 24L122 25M201 21L208 20M157 18L162 11" fill="none" stroke="#6ca58c" stroke-width="4"/>
<path d="M151 78Q160 72 166 79" fill="none" stroke-width="3"/>
<ellipse cx="178" cy="84" rx="4" ry="5.5" fill="#203b40" stroke="none"/><circle cx="181" cy="99" r="3" fill="#203b40" stroke="none"/>
<path d="M166 103Q171 106 177 102" fill="none" stroke-width="2.5"/>
<path d="M83 141L103 137M79 153L95 149M110 162L124 153" fill="none" stroke="#d0b58c" stroke-width="4"/>
<path d="M166 142L185 159L181 185L168 185" fill="none" stroke="#ad8d65" stroke-width="11"/>
<path d="M171 181L185 181L184 191L170 192" fill="#405f55"/>
''')

sprite("EM01", "Wickwyrm", '''
<path d="M72 161Q33 159 37 128Q53 132 61 118L75 143M166 139L183 118Q188 137 205 131Q206 162 166 169" fill="#df8c7d"/>
<path d="M53 137L66 148M191 140L178 152" fill="none" stroke="#f9b69a" stroke-width="3"/>
<path d="M153 183Q195 190 194 160Q211 183 190 201Q175 216 142 199" fill="url(#cream)"/>
<ellipse cx="90" cy="206" rx="20" ry="10" fill="#d5b482"/><ellipse cx="145" cy="206" rx="20" ry="10" fill="#d5b482"/>
<path d="M75 110Q64 92 77 80L90 81Q92 68 118 69Q143 70 152 82L166 82Q176 100 161 112L166 172Q164 201 120 204Q74 203 73 174Z" fill="url(#cream)"/>
<path d="M79 88Q80 104 89 106Q101 104 96 89Q106 87 108 111Q116 128 122 112V88Q137 86 139 100Q145 111 153 99V87" fill="#fff6dd" stroke="#d1ad7c" stroke-width="3"/>
<ellipse cx="120" cy="85" rx="33" ry="10" fill="#d7b385" stroke-width="3"/>
<path d="M119 83V62" fill="none" stroke-width="5"/>
<path d="M119 65C85 62 89 41 103 32Q108 46 119 36Q132 25 124 9Q153 26 151 43Q152 61 133 66Z" fill="url(#fire)" stroke-width="3.5"/>
<path d="M119 60Q107 54 117 45Q120 51 126 46Q135 56 127 62" fill="#fff1ae" stroke="none"/>
<ellipse cx="98" cy="140" rx="6" ry="8" fill="#203b40" stroke="none"/><ellipse cx="144" cy="140" rx="6" ry="8" fill="#203b40" stroke="none"/>
<circle cx="96" cy="137" r="2" fill="#fff7df" stroke="none"/><circle cx="142" cy="137" r="2" fill="#fff7df" stroke="none"/>
<path d="M108 158Q119 169 131 157" fill="none" stroke-width="3"/>
<ellipse cx="83" cy="155" rx="8" ry="5" fill="#e8a28e" stroke="none"/><ellipse cx="158" cy="155" rx="8" ry="5" fill="#e8a28e" stroke="none"/>
<path d="M83 176L92 181M149 180L157 173" fill="none" stroke="#d7b488" stroke-width="4"/>
<path d="M200 103L200 112M195 108H205M53 64V73M49 68H57" fill="none" stroke="#edbd78" stroke-width="3"/>
''')

sprite("EM02", "Coalcoat", '''
<path d="M70 173Q38 162 44 140Q28 150 36 176Q45 195 72 188" fill="#4b6260"/>
<ellipse cx="84" cy="204" rx="23" ry="12" fill="#30494b"/><ellipse cx="157" cy="204" rx="24" ry="12" fill="#30494b"/>
<path d="M75 120Q91 101 124 108Q157 110 172 140L177 169L167 178L173 189L158 190L145 203L99 205L78 194L60 192L66 180L57 168L70 160L64 145Z" fill="#607473"/>
<path d="M83 128L60 108L61 88L47 81L60 62L83 69Q111 54 142 64L165 50L190 66L180 83L187 105L166 127Q152 153 122 155Q95 155 83 128Z" fill="#637978"/>
<path d="M64 72L75 94L84 78M166 65L160 85L178 72" fill="#d98d77" stroke-width="3"/>
<path d="M103 63L111 47L119 62L132 51L138 67" fill="#6c8280"/>
<path d="M83 105Q96 98 104 105M137 103Q147 95 157 100" fill="none" stroke-width="4"/>
<ellipse cx="95" cy="117" rx="6" ry="8" fill="#ffcc86" stroke="none"/><ellipse cx="150" cy="113" rx="6" ry="8" fill="#ffcc86" stroke="none"/>
<ellipse cx="121" cy="132" rx="10" ry="7" fill="#273e42" stroke="none"/><path d="M121 139L117 144M121 139L127 144" fill="none" stroke-width="2.5"/>
<path d="M91 148L103 159L117 151L132 162L144 149L153 164L146 181L120 193L92 180L84 165Z" fill="#f0ba83" stroke-width="3"/>
<path d="M107 174L120 167L132 174" fill="none" stroke="#d08f6f" stroke-width="3"/>
<circle cx="72" cy="126" r="3" fill="#e89d76" stroke="none"/><circle cx="79" cy="135" r="3" fill="#e89d76" stroke="none"/><circle cx="162" cy="130" r="3" fill="#e89d76" stroke="none"/>
<path d="M75 205L77 210M87 205L89 210M150 205L152 211M162 205L164 211" fill="none" stroke="#9daca0" stroke-width="2.5"/>
''')

sprite("EM03", "Kilnram", '''
<path d="M73 179L70 207H91L96 180M147 181L152 207H174L167 177" fill="#9e6f5b"/>
<path d="M60 203H95V213H62M151 203H181V213H151" fill="#526765"/>
<path d="M62 112Q76 87 124 94Q172 92 186 124L181 169Q172 193 124 195Q79 195 63 171Z" fill="#e5c69a"/>
<path d="M75 131Q123 150 175 129L177 163Q126 181 74 165Z" fill="#cfaa7d" stroke-width="3"/>
<path d="M92 151Q122 137 151 151L150 178Q124 191 95 176Z" fill="#6d5a4a"/>
<path d="M101 173Q95 156 106 153Q112 162 118 156Q127 145 124 139Q143 155 143 169Q131 185 111 178" fill="url(#fire)" stroke-width="2.5"/>
<path d="M104 172Q115 166 117 159Q131 167 130 177" fill="#ffe7a3" stroke="none"/>
<path d="M89 114Q62 114 53 98C35 67 52 48 74 54Q95 60 86 83Q80 97 68 85Q65 78 73 73" fill="#8bb4ae"/>
<path d="M154 114Q182 115 191 98C209 68 190 47 168 55Q147 62 157 83Q163 98 177 85Q179 78 170 73" fill="#8bb4ae"/>
<path d="M85 93Q86 70 122 69Q156 70 159 94L151 130Q139 145 122 144Q105 144 94 130Z" fill="url(#cream)"/>
<path d="M94 93L109 89M135 89L149 94" fill="none" stroke="#a28165" stroke-width="3"/>
<ellipse cx="107" cy="109" rx="4.5" ry="7" fill="#203b40" stroke="none"/><ellipse cx="140" cy="109" rx="4.5" ry="7" fill="#203b40" stroke="none"/>
<ellipse cx="123" cy="126" rx="9" ry="6" fill="#977b66" stroke="none"/><path d="M123 132V136" fill="none" stroke-width="2.5"/>
<path d="M174 134L186 145M67 128L57 145M99 185L103 191" fill="none" stroke="#fff1ca" stroke-width="3"/>
''')

sprite("OD01", "Socktopus", '''
<path d="M74 157C45 153 32 178 42 194Q54 212 72 199L86 174" fill="#e2a77e"/>
<path d="M88 173Q66 190 76 210Q88 221 100 204L111 178" fill="#a9c7ae"/>
<path d="M107 179Q99 213 116 218Q133 219 132 185" fill="#b5a1d9"/>
<path d="M130 180Q138 211 152 213Q170 208 155 179" fill="#efb2a1"/>
<path d="M156 173Q170 202 190 197Q204 188 189 175L169 156" fill="#a4bdc7"/>
<path d="M166 148Q199 154 207 137Q212 119 194 119L174 137" fill="#c1d694"/>
<path d="M75 146Q46 143 41 124Q39 109 53 110L76 125" fill="#b5a1d9"/>
<path d="M91 153Q61 176 51 161Q44 150 63 141" fill="#e6b991"/>
<path d="M74 72Q89 47 124 50Q159 53 171 81L179 140Q176 170 125 176Q72 177 66 145Z" fill="url(#lilac)"/>
<path d="M73 77Q100 87 170 77L173 94Q122 108 70 95Z" fill="#f1c38d" stroke-width="3"/>
<path d="M103 57L111 69M127 57L135 71M150 62L156 72" fill="none" stroke="#e4d1f1" stroke-width="3"/>
<circle cx="95" cy="121" r="15" fill="#fff0c8" stroke-width="3"/><circle cx="95" cy="121" r="9" fill="#7d91a5" stroke-width="2"/>
<circle cx="91" cy="118" r="1.7" fill="#203b40" stroke="none"/><circle cx="99" cy="118" r="1.7" fill="#203b40" stroke="none"/><circle cx="91" cy="125" r="1.7" fill="#203b40" stroke="none"/><circle cx="99" cy="125" r="1.7" fill="#203b40" stroke="none"/>
<circle cx="151" cy="119" r="13" fill="#a7d1bc" stroke-width="3"/><path d="M146 115L156 124M156 115L146 124" fill="none" stroke-width="2.5"/>
<path d="M107 143Q124 161 143 140Q126 148 107 143Z" fill="#fff3d1" stroke-width="3"/>
<path d="M43 181L53 189M80 198L92 202M143 198L155 193M186 178L177 186" fill="none" stroke="#fff0ce" stroke-width="5"/>
<path d="M175 82L181 90L176 102" fill="none" stroke="#f9ead8" stroke-width="2"/>
''')

sprite("OD02", "Turnipunk", '''
<path d="M86 179L63 195L65 211L96 211L111 189M141 185L152 210L183 210L182 194L161 177" fill="#655c6f"/>
<path d="M64 202H96M155 201H183" fill="none" stroke="#b8aaaf" stroke-width="3"/>
<circle cx="76" cy="196" r="3" fill="#f3c386" stroke="none"/><circle cx="88" cy="195" r="3" fill="#f3c386" stroke="none"/><circle cx="165" cy="195" r="3" fill="#f3c386" stroke="none"/>
<path d="M71 104Q41 119 46 154L69 160L80 139M167 109Q195 119 199 146L179 157L166 138" fill="#e4c4b1"/>
<path d="M74 98Q84 72 125 76Q170 79 177 117Q182 161 147 179L125 197L110 185Q63 174 62 135Z" fill="#e7d8ca"/>
<path d="M65 135Q95 148 174 135Q167 167 146 179L125 197L111 185Q77 179 65 155" fill="#c3abd2" stroke="none"/>
<path d="M74 98Q84 72 125 76Q170 79 177 117Q182 161 147 179L125 197L110 185Q63 174 62 135Z" fill="none"/>
<path d="M100 82L82 50L108 62L116 29L134 56L153 36L151 73L174 63L157 89" fill="#84b38d"/>
<path d="M121 80L123 51M136 78L145 57M104 81L97 63" fill="none" stroke="#527e67" stroke-width="3"/>
<path d="M83 111L107 119M135 119L159 109" fill="none" stroke-width="4"/>
<ellipse cx="98" cy="128" rx="5" ry="6" fill="#203b40" stroke="none"/><ellipse cx="147" cy="127" rx="5" ry="6" fill="#203b40" stroke="none"/>
<path d="M111 151Q126 143 139 149" fill="none" stroke-width="3"/>
<path d="M80 148L86 153M156 145L162 149" fill="none" stroke="#e59d98" stroke-width="4"/>
<path d="M50 151L65 149M183 146L195 143" fill="none" stroke="#fff0d6" stroke-width="3"/>
''')

sprite("OD03", "Jellyjester", '''
<path d="M86 188Q66 197 64 210Q89 214 105 200M144 188Q165 195 176 208Q155 217 135 201" fill="#aa8fc2"/>
<path d="M75 137Q47 133 42 115Q37 109 34 116Q24 135 48 152L72 154M164 138Q186 127 187 110Q186 98 195 108Q211 130 190 149L170 155" fill="#c2addb"/>
<path d="M83 104Q93 85 122 85Q151 87 161 109L177 176Q186 193 165 200Q126 211 79 198Q61 193 68 177Z" fill="url(#lilac)"/>
<path d="M85 119L81 163Q78 180 86 185" fill="none" stroke="#e3d4ed" stroke-width="7"/>
<path d="M89 104Q75 84 60 90Q66 52 103 69Q120 37 146 44Q141 67 150 72Q177 49 188 78Q168 79 164 105Z" fill="#e7b779"/>
<path d="M65 85Q73 59 101 76L102 92M140 49Q120 56 121 88M157 91Q165 67 181 78" fill="none" stroke="#fff0b5" stroke-width="4"/>
<circle cx="60" cy="90" r="8" fill="#b0d8ab"/><circle cx="146" cy="44" r="8" fill="#e8a8a3"/><circle cx="188" cy="78" r="8" fill="#b0d8ab"/>
<path d="M82 104Q122 114 165 104L167 117Q124 125 80 116Z" fill="#8cae98" stroke-width="3"/>
<path d="M101 143Q108 135 114 144M138 143Q145 134 152 141" fill="none" stroke-width="3.5"/>
<path d="M107 158Q126 180 146 155Q126 165 107 158Z" fill="#fff0ce" stroke-width="3"/>
<circle cx="91" cy="157" r="5" fill="#e6a5a6" stroke="none"/><circle cx="158" cy="153" r="5" fill="#e6a5a6" stroke="none"/>
<path d="M195 168L198 178L208 182L197 187L194 197L190 186L180 183L190 178Z" fill="#ffd187" stroke-width="2"/>
''')

sprite("GE01", "Abacrab", '''
<path d="M73 151L42 152L34 167M71 167L43 178L41 194M169 151L199 149L208 164M172 168L201 176L202 194" fill="none" stroke="#bd9471" stroke-width="10"/>
<path d="M78 179L67 207M160 178L171 208" fill="none" stroke="#bd9471" stroke-width="11"/>
<path d="M65 206H78M163 207H178" fill="none" stroke="#6e8b84" stroke-width="8"/>
<path d="M69 136L50 117L40 113Q25 109 22 94L37 98L37 80Q56 82 61 97L60 108L83 126M166 130L187 111L182 98Q182 80 198 74L200 94L217 87Q220 105 203 117L192 119L177 140" fill="#dab386"/>
<path d="M65 140Q68 108 119 106Q170 107 178 139L176 170Q161 196 119 195Q78 194 64 169Z" fill="#d4ac7f"/>
<path d="M71 138Q110 150 170 137" fill="none" stroke="#f7d59c" stroke-width="7"/>
<path d="M90 110L89 82M150 111L153 79" fill="none" stroke="#bd9471" stroke-width="9"/>
<circle cx="88" cy="78" r="17" fill="#fff1cc"/><circle cx="154" cy="77" r="17" fill="#fff1cc"/>
<circle cx="88" cy="80" r="5" fill="#203b40" stroke="none"/><circle cx="153" cy="79" r="5" fill="#203b40" stroke="none"/>
<circle cx="88" cy="79" r="23" fill="none" stroke="#4a6b6b" stroke-width="4"/><circle cx="154" cy="78" r="23" fill="none" stroke="#4a6b6b" stroke-width="4"/><path d="M112 77Q121 71 131 77" fill="none" stroke="#4a6b6b" stroke-width="3"/>
<path d="M108 120Q120 131 133 119" fill="none" stroke-width="3"/>
<path d="M86 151H154V181H86Z" fill="#f3d6a7" stroke-width="3"/>
<path d="M92 159H149M92 172H149" fill="none" stroke="#7a8f87" stroke-width="2.5"/>
<circle cx="103" cy="159" r="5" fill="#d88e80" stroke-width="1.5"/><circle cx="115" cy="159" r="5" fill="#d88e80" stroke-width="1.5"/><circle cx="136" cy="172" r="5" fill="#8dbba1" stroke-width="1.5"/><circle cx="124" cy="172" r="5" fill="#8dbba1" stroke-width="1.5"/>
''')

sprite("GE02", "Bytebat", '''
<path d="M90 114Q69 72 24 61L38 106L22 127Q45 123 54 141L65 130L81 154L99 141M151 115Q174 72 215 61L203 108L220 129Q197 122 187 141L176 132L162 154L143 141" fill="#718e99"/>
<path d="M31 72L68 112L55 129M208 74L175 114L188 130" fill="none" stroke="#b4c7c6" stroke-width="3"/>
<path d="M93 179L84 199L102 196L113 210L120 186M133 182L138 209L150 197L164 200L153 179" fill="#798b93"/>
<path d="M84 103L80 52L108 74Q122 69 137 75L163 49L164 104L174 127Q175 166 147 184L121 194L97 184Q69 163 72 130Z" fill="#849aa0"/>
<path d="M88 66L91 92L105 84M154 64L143 84L158 91" fill="#c1a9c5" stroke-width="2.5"/>
<path d="M82 119L93 110L112 116L119 109L128 116L149 110L162 120L158 146L143 156L126 150L120 157L112 150L96 154L82 141Z" fill="#465f6a"/>
<circle cx="99" cy="130" r="10" fill="#f7cb82" stroke-width="3"/><circle cx="143" cy="129" r="9" fill="#add6c0" stroke-width="3"/>
<circle cx="97" cy="127" r="3" fill="#fff7df" stroke="none"/><circle cx="140" cy="127" r="2.5" fill="#e9fff2" stroke="none"/>
<path d="M107 158L117 161L121 157L128 161L138 157L135 176L124 178L122 169L116 179L107 175Z" fill="#fff1cc" stroke-width="3"/>
<path d="M113 165L115 171M129 165V171" fill="none" stroke="#9d9b8d" stroke-width="2"/>
<path d="M108 91L114 96L109 102M132 96H140M137 92V100" fill="none" stroke="#d0d8cd" stroke-width="3"/>
<path d="M68 147L60 152M179 147L187 151" fill="none" stroke="#d2b7cc" stroke-width="3"/>
''')

scene = '''<svg xmlns="http://www.w3.org/2000/svg" width="1000" height="600" viewBox="0 0 1000 600" role="img" aria-labelledby="title desc">
<title id="title">The path to Hearthwild</title><desc id="desc">A winding woodland trail leads toward a lantern-lit home beneath a golden moon.</desc>
<defs>
 <linearGradient id="sky" x1="0" y1="0" x2="0" y2="1"><stop stop-color="#183b49"/><stop offset=".6" stop-color="#426b6b"/><stop offset="1" stop-color="#9eaa83"/></linearGradient>
 <linearGradient id="mist" x1="0" y1="0" x2="0" y2="1"><stop stop-color="#d3cba3" stop-opacity=".1"/><stop offset="1" stop-color="#d3cba3" stop-opacity=".7"/></linearGradient>
 <linearGradient id="path" x1="0" y1="0" x2=".7" y2="1"><stop stop-color="#d2b084"/><stop offset="1" stop-color="#9e8b68"/></linearGradient>
 <radialGradient id="glow"><stop stop-color="#ffd99c" stop-opacity=".55"/><stop offset="1" stop-color="#ffd99c" stop-opacity="0"/></radialGradient>
</defs>
<path d="M0 0H1000V600H0Z" fill="url(#sky)"/>
<circle cx="709" cy="105" r="112" fill="url(#glow)"/><circle cx="709" cy="105" r="33" fill="#f4d5a0"/><circle cx="720" cy="96" r="4" fill="#d5b98f" opacity=".5"/><circle cx="699" cy="115" r="7" fill="#d5b98f" opacity=".35"/>
<g fill="#e9dbb4" opacity=".8"><circle cx="228" cy="57" r="1.7"/><circle cx="375" cy="106" r="1.8"/><circle cx="556" cy="47" r="1.5"/><circle cx="827" cy="74" r="1.7"/><circle cx="918" cy="144" r="1.4"/><circle cx="645" cy="141" r="1.7"/><circle cx="453" cy="72" r="1.3"/></g>
<path d="M0 289L79 229L167 267L252 193L333 251L423 186L495 254L594 178L684 236L785 181L885 263L1000 208V449H0Z" fill="#416660"/>
<path d="M0 351Q94 292 183 320Q278 250 368 302Q448 256 535 297Q651 246 734 307Q866 262 1000 304V457H0Z" fill="#557d6d"/>
<g fill="#365b57">
 <path d="M66 356V211L28 266H47L12 318H45L12 358ZM169 336V179L133 231H149L113 285H145L108 337ZM300 328V173L261 233H281L244 285H276L238 330Z"/>
 <path d="M585 324V174L551 226H567L532 281H560L526 327ZM820 339V173L778 234H799L759 287H789L749 341ZM946 347V190L909 242H927L891 295H917L880 349Z"/>
</g>
<path d="M0 303Q141 325 298 308Q524 282 670 316Q830 340 1000 314V407H0Z" fill="url(#mist)" opacity=".45"/>
<path d="M0 417Q167 340 314 369Q465 316 590 367Q742 310 1000 391V600H0Z" fill="#48745e"/>
<path d="M0 502Q133 412 290 457Q377 383 553 418Q773 354 1000 443V600H0Z" fill="#315e50"/>
<path d="M478 600C414 543 417 491 507 461C600 430 649 430 616 409C588 391 591 376 637 365L663 365C625 381 628 390 664 405C721 439 593 457 559 492C526 527 571 560 648 600Z" fill="url(#path)"/>
<path d="M479 600C443 543 460 496 531 473M647 418C662 427 640 437 611 446" stroke="#dfc496" stroke-width="3" fill="none" opacity=".45"/>
<!-- A small home at the end of the trail. -->
<g stroke="#243e3b" stroke-width="4" stroke-linecap="round" stroke-linejoin="round">
 <path d="M617 300V260H635V307" fill="#736451"/>
 <path d="M583 333L626 288L675 322L680 375L585 377Z" fill="#c4aa78"/>
 <path d="M570 337L624 279L690 325L676 341L625 304L588 347Z" fill="#6c7d62"/>
 <path d="M593 344H613V363H593ZM652 339H670V358H652Z" fill="#ffd797" stroke-width="3"/>
 <path d="M621 375V345Q634 335 644 346V375Z" fill="#715f4e" stroke-width="3"/>
 <path d="M625 351H638V365H625Z" fill="#e9bf7d" stroke="none"/>
 <path d="M581 377L689 374L697 382L575 385Z" fill="#77846a"/>
 <path d="M600 288Q603 272 618 275M655 307L671 304" fill="none" stroke="#a0ae80" stroke-width="3"/>
</g>
<path d="M625 260Q608 244 624 232Q640 219 624 201" fill="none" stroke="#aec0aa" stroke-width="9" opacity=".25"/>
<circle cx="628" cy="350" r="47" fill="url(#glow)"/>
<!-- Foreground trees frame the path. -->
<path d="M0 0H147L137 42L156 114L135 177L151 242L124 339L146 600H0Z" fill="#173f3d"/>
<path d="M91 600L86 253L66 190L83 143L56 80L63 0H122L119 77L139 131L110 201L126 280L115 600Z" fill="#294f43"/>
<path d="M104 211L213 155L228 121L196 144L112 167M91 107L181 56L201 20L174 44L86 74" fill="#294f43"/>
<path d="M0 12Q87-53 200 8Q239 53 174 87Q81 103 0 81Z" fill="#214b43"/>
<path d="M1000 0H884L860 62L872 116L847 190L867 287L846 600H1000Z" fill="#163d3a"/>
<path d="M922 600L933 221L910 141L922 65L908 0H874L884 89L864 143L886 239L883 600Z" fill="#2b5143"/>
<path d="M902 190L813 132L777 131L812 153L885 223M919 94L840 55L815 24L842 35L928 63" fill="#2b5143"/>
<path d="M1000 0H854Q798 11 807 51Q843 93 927 80L1000 92Z" fill="#1e4841"/>
<path d="M0 571Q85 502 156 536Q232 483 306 538Q371 515 422 560L450 600H0ZM1000 541Q915 490 842 531Q751 485 691 555L668 600H1000Z" fill="#163e38"/>
<g stroke="#548569" stroke-linecap="round" stroke-width="3" fill="none">
 <path d="M191 544L185 497M190 534L173 515M187 522L202 507M286 552L292 512M290 538L307 525M742 563L751 519M748 546L733 532M812 548L819 505M817 528L831 517"/>
</g>
<g fill="#7eac7b"><path d="M179 519Q158 502 163 494Q182 497 187 516ZM192 519Q199 495 211 498Q213 512 192 526Z"/><path d="M751 535Q735 511 725 519Q730 533 751 541ZM756 530Q768 507 776 512Q777 526 753 538Z"/></g>
<!-- A lantern on the near trail. -->
<g stroke="#233c38" stroke-width="4" stroke-linejoin="round">
 <path d="M326 527L321 381Q328 363 348 370L360 382" fill="none" stroke="#716d50" stroke-width="8"/>
 <path d="M349 383H374L377 423L347 424Z" fill="#ffd491"/>
 <path d="M345 382L361 371L379 382ZM347 424H379L373 431H351Z" fill="#557364"/>
 <path d="M361 387V416" fill="none" stroke="#fff0b2" stroke-width="3"/>
</g>
<circle cx="362" cy="402" r="80" fill="url(#glow)"/>
<g fill="#e9d18c" opacity=".8"><circle cx="286" cy="408" r="2.5"/><circle cx="458" cy="344" r="2"/><circle cx="742" cy="396" r="2.5"/><circle cx="799" cy="307" r="2"/><circle cx="204" cy="371" r="2"/><circle cx="684" cy="480" r="2"/><circle cx="571" cy="330" r="2"/></g>
<g fill="#dca487" stroke="#23473d" stroke-width="2"><path d="M220 550Q236 524 251 549Z"/><path d="M239 560V549" fill="none"/><path d="M790 574Q806 545 820 570Z"/><path d="M807 583V571" fill="none"/></g>
</svg>'''
(OUT / "trail-scene.svg").write_text(scene)
ET.fromstring(scene)

icon = '''<svg xmlns="http://www.w3.org/2000/svg" width="512" height="512" viewBox="0 0 512 512" role="img" aria-label="Hearthwild candle dragon">
<rect width="512" height="512" fill="#173f3d"/>
<circle cx="257" cy="247" r="178" fill="#214c45"/>
<g transform="translate(26 26) scale(.9)" stroke="#203b40" stroke-width="12" stroke-linejoin="round" stroke-linecap="round">
<path d="M174 290L106 231L126 314L179 342M341 291L409 232L388 316L333 341" fill="#e8927b"/>
<path d="M172 221Q156 189 184 173H324Q352 195 338 221L347 352Q344 406 258 406Q172 406 167 354Z" fill="#fff0c8"/>
<ellipse cx="258" cy="186" rx="70" ry="22" fill="#d6b486"/>
<path d="M254 181V148" fill="none"/>
<path d="M254 150C192 139 205 103 230 88Q234 111 255 90Q274 73 261 45Q324 90 315 117Q307 150 278 153Z" fill="#ffbd78"/>
<path d="M250 138Q232 124 250 110Q258 119 266 109Q285 131 270 143" fill="#ffe9a6" stroke="none"/>
<ellipse cx="210" cy="286" rx="13" ry="18" fill="#203b40" stroke="none"/><ellipse cx="306" cy="286" rx="13" ry="18" fill="#203b40" stroke="none"/>
<circle cx="206" cy="280" r="4" fill="#fff9e6" stroke="none"/><circle cx="302" cy="280" r="4" fill="#fff9e6" stroke="none"/>
<path d="M235 326Q257 347 280 324" fill="none" stroke-width="9"/>
<ellipse cx="183" cy="315" rx="17" ry="10" fill="#efa58e" stroke="none"/><ellipse cx="334" cy="315" rx="17" ry="10" fill="#efa58e" stroke="none"/>
</g></svg>'''
(OUT / "icon.svg").write_text(icon)
ET.fromstring(icon)

catalog = {
    "palette":{"ink":"#203b40","forest":"#173f3d","gold":"#ffc673","leaf":"#a6dba1","coral":"#ef947c","lilac":"#b5a2e2"},
    "sprites": {p.stem:str(p.name) for p in sorted(OUT.glob("*.svg")) if len(p.stem)==4 and p.stem[:2] in {"GR","EM","OD","GE"}},
    "scene":"trail-scene.svg", "icon":"icon.svg",
}
(OUT / "art-catalog.json").write_text(json.dumps(catalog,indent=2))
print(f"Created {len(catalog['sprites'])} sprites, scene, and app icon.")
