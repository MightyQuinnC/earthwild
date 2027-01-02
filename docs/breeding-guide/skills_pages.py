"""Draw the skills appendix with the same document styles and game portraits."""
def render_skill_pages(ctx, data):
    C,header,text,para,note,stars,draw,choices,pets,pale,ink,muted,cream = [ctx[k] for k in ('C','header','text','para','note','stars','draw_portrait','CHOICES','PETS','PALE','INK','MUTED','CREAM')]
    from reportlab.lib.colors import HexColor

    header('Skills / travel and passives','Travel abilities help you explore. Combat passives are always on, cost no MP and do not use your three equipped spell slots.',8,[])
    text(44,626,'TRAVEL ABILITIES',10,True)
    for j,(name,effect) in enumerate(data['travel']):
        top=614-j*42;C.setFillColor(pale if j%2==0 else HexColor('#f7f8f1'));C.roundRect(34,top-39,544,37,4,fill=1,stroke=0)
        text(45,top-19,name,10,True);assert para(143,top-5,423,effect,9.3,11.5)<=24
    text(44,430,'COMBAT PASSIVES',10,True);text(225,430,'Two per monster; active automatically.',8.8,color=muted)
    for j,p in enumerate(data['passives']):
        top=420-j*27;C.setFillColor(pale if j%2==0 else HexColor('#f7f8f1'));C.roundRect(34,top-26,544,24,4,fill=1,stroke=0)
        text(45,top-16,p['name'],9.2,True);assert para(143,top-4,423,p['effect'],9,11)<=22
    note(158,'<b>Travel:</b> the carrier must be awake, living and in your party. Any growth stage works. Restricted terrain automatically uses a capable carrier; Care / Ride sets your preferred mount. Travel abilities belong to the species, not inherited combat traits.<br/><b>Coalcoat 2x:</b> while mounted, 300 steps per tile becomes 150. Boost charges still count physical steps.<br/><b>Mindlink:</b> a story lesson from a bred adult Hushmallow helps Neri build the Link; it is not an equipped combat spell.<br/><b>Trait bonuses:</b> values are rounded; owned monster stat bars still cap at 100.',111)
    C.showPage()

    for page,title,spells in [(9,'Spells / core techniques',data['spells'][:16]),(10,'Spells / advanced effects',data['spells'][16:])]:
        header(title,'A monster remembers learned and eligible inherited spells permanently. Equip up to three unlocked spells outside encounters; ordinary Attack remains available.',page,[(98,'SPELL / RARITY'),(184,'MP'),(222,'BASE'),(280,'NATURAL LV'),(445,'WHAT IT DOES')])
        for j,s in enumerate(spells):
            top=622-j*33;C.setFillColor(pale if j%2==0 else HexColor('#f7f8f1'));C.roundRect(34,top-31,544,29,4,fill=1,stroke=0)
            text(44,top-13,s['name'],9.1,True);stars(88,top-25,s['stars'])
            if s['signature']:text(146,top-26,'S',7.5,True)
            for x,value in ((184,s['mp']),(222,s['base']),(280,f"{s['min_level']}-{s['max_level']}")):
                C.setFillColor(ink);C.setFont('Helvetica',8.8);C.drawCentredString(x,top-18,str(value))
            assert para(325,top-4,241,s['explanation'],8.5,10.5)<=26
        message=('<b>MP:</b> magic points spent per cast. <b>Base:</b> power, not final output. Magic 20 gives base x1.20 before modifiers; physical skills use Attack. Physical hits: +20% vs Odd, -20% vs Gear. Learn Lv shows the natural learning window.' if page==9 else
                 '<b>Memory:</b> replacing or storing a spell never deletes it. Inherited first-tier spells unlock from Baby Lv 1; others require their minimum level and growth stage. <b>S = signature:</b> it does not inherit. Nythera inherits only spells rated 3 stars or higher. PvP applies damage, healing and shield caps.')
        note(87,message,54);C.showPage()

    groups=[(11,'Monster skills / Chapter One',list(range(22))+[59],23),(12,'Monster skills / moon route',range(22,40),28),(13,'Monster skills / sea and shared',range(40,59),26.5)]
    for page,title,ids,step in groups:
        header(title,'Default species plans for breeding decisions. Your companion may have different inherited memories or a replacement passive. Travel is separate from the two combat passives.',page,[(100,'MONSTER'),(261,'NATURAL SPELL PLAN'),(419,'NATURAL PASSIVES'),(531,'TRAVEL')])
        for j,i in enumerate(ids):
            top=622-j*step;C.setFillColor(pale if j%2==0 else HexColor('#f7f8f1'));C.roundRect(34,top-step+1,544,step-2,3,fill=1,stroke=0)
            draw(i,40,top-23,20);text(66,top-11,pets[i]['name'],8.5,True);stars(100,top-20,pets[i]['stars'])
            spells=' / '.join(data['spells'][s]['name'] for s in data['natural_spells'][i])
            traits=' / '.join(data['passives'][p]['name'] for p in data['natural_passives'][i])
            travel=', '.join(data['travel_by_species'][i]) or 'None'
            if i==6:travel+='; 2x ride'
            assert para(165,top-3,186,spells,8.3,9.5)<=20
            assert para(360,top-3,121,traits,8.3,9.5)<=20
            assert para(490,top-3,78,travel,8.1,9.5)<=20
        top=83 if page==11 else 113
        note(top,'<b>Natural plans are not instant unlocks.</b> Each monster has saved learning levels within the listed spell windows; growth at Lv 10/20 does not grant a spell on that same level. Local breeding can replace one natural passive; Link uses the local parent\'s first passive. Check Monster Info / Skills for your actual remembered spells and traits.',49 if page==11 else 63)
        C.showPage()
