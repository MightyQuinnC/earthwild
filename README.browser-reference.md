# Hearthwild · first region

Hearthwild is a developing monster-pet adventure with 13 original species, four virtual
habitats, care, breeding, mini-games, and turn-based AI battles. The browser game is
in dist/; the native iPhone project is in ios/. The v5 visual release adds detailed
pixel-art atlases and a handheld presentation. The game rules and saved progress
remain separate from this visual version.

## Waveshare layout and walking test

Open `/handheld.html` on the demo, or serve `dist/` locally and open that path.
The browser preview renders the game at the Waveshare 1.8-inch target's logical
368×448 resolution. The shell scales to the available browser width; it does
not calibrate your monitor to a physical inch measurement.

Use the simulated D-pad, Confirm, Back, and Menu buttons, or touch the game.
On the map, directions choose a route and Confirm starts or stops the journey.
In town, directions walk and Confirm talks to the nearby person or shop.
Menu opens the game sections and context actions; in dialogs the D-pad moves
the highlighted control and Confirm selects it. Arrow keys, Enter, and Escape
work too. The control pad is a proposed case/test interface; the stock board
has touch plus PWR and BOOT buttons.

Adopt your Baby slime, then use **+300 steps**, **+1,200 steps**, or **auto-walk**
on the test bench. Auto-walk adds 300 steps every two seconds, pauses during
encounters, and stops when the preview page is hidden. Steps give normal demo
rewards; moving across the world still requires choosing a direction and setting
off. Battles remain turn-based and the earned recruitment gate still applies.
The preview uses `hearthwild-device-test-v1`, separate from the main game save.
These are simulated browser steps, not an ESP32 sensor or firmware test.

Wi-Fi OTA delivery of fixes, monsters, and regions is a requirement for the
standalone device. See the [hardware plan](hardware/README.md) for its current
status; the browser preview does not implement a native ESP32 updater.

## Map encounters and a following party

While the overworld Map is open and the player has set off, each newly earned
300-step encounter threshold can open one random encounter. A large step credit
opens one encounter and banks the remaining tickets. Home, camp, town streets,
and an already open encounter do not start automatic encounters. Merchants,
clues, and caches wait for their normal explicit choices.

Map encounters announce themselves with a short chime and a visible alert.
Wild battles offer **15 seconds** to choose commands before the party fights
automatically with the existing turn-based rules. **Choose commands**, selecting
a command/target, or Fight takes permanent manual control of that fight.
**Auto battle now** skips the wait. Automatic results remain available to review
and collect, including the normal recruitment decision. Arena, practice, and
town guardians remain manually started and have no automatic deadline. Leaving
the map for Home, Breed, or Arena makes camp. A saved active journey reopens on
the map; historical screen-off walking only resolves encounters for such a trip.

The deadline survives reload and is checked again when a hidden page returns;
re-rendering does not reset it. **More → Battle alerts** offers 15, 30, or 60
seconds for future encounters and a sound preference. Browsers require a user
gesture for audio; the bell control and simulator buttons provide an unlock
path, with the visual alert available regardless. Synthesized audio and the
control paths are tested; no physical speaker/battery test is claimed.

In towns, up to three monsters now follow the Master's actual successful steps.
Each follower takes its predecessor's previous tile, including through corners.
Blocked movement leaves the line in place. Reversing in a narrow lane may briefly
overlap sprites as the line turns. Entry, exit, a changed town, or a teleport
seeds a short connected line rather than scattering monsters around the Master.
Town movement remains cosmetic and grants no walking credit.

## A language with your pet

Open **Care → Talk**, or choose Talk from the simulated handheld Menu. Type a
short phrase, press Enter/Send, or choose a known phrase. Start with “Want to go
on a WALK?” and “Are you HUNGRY?”. Case and punctuation do not matter. The six
small intents cover walking, hunger, play, washing, rest, and praise. Multiple
different requests produce a confused response and invite a simpler phrase.

Responses and pixel expressions depend on the companion's needs, bond, and
family. Talking is cosmetic: feeding, care, travel, and battles keep their own
explicit controls. There is no talking reward to farm. The save remembers the
player's discovered phrasebook and last exchange; older saves receive the two
basic phrases without losing their progress.

Six residents across the three towns teach caretaker phrases through actual
nearby conversations, including before a town is relit. A lesson is recorded
when the player talks to its resident, and **Try this with your pet** fills the
phrase for review. Simply rendering a town or opening a shop teaches nothing.
Players can also discover a phrase by trying it themselves.

Where supported, **Listen** starts one short browser speech session after the
player chooses it. Browser permission and service availability apply, and the
browser may use a remote speech service. The game stores the last transcript
as text; it does not record an audio file. Closing the conversation, hiding the
page, cancellation, errors, or a 12-second deadline stop listening. Typed and
selected phrases work without a microphone. Real microphone input was not used
in the automated checks or visual review.

The planned Waveshare microphone/speaker and offline ESP-SR implementation are
described in [the native voice plan](hardware/esp32/VOICE.md). This browser adapter
does not install or validate ESP32 audio firmware.

## Monster Masters and the scattered Hearths

Humans and monsters once lived in peace and built extraordinary things together.
Human craft and monster magic lit towns, powered workshops, and carried friends
across the world. Broken trust left those Hearths dark. As a Monster Master,
you rebuild that partnership, beginning with Dewdrop's trust in you.

Bellroot Reach has three town stories. Discovering a town reveals its frightened
or overprotective guardian. Challenge that guardian explicitly in turn-based
combat; automatic walking encounters do not defeat story bosses for you.
Victory relights the town, opens its shops and Zoom checkpoint, and gives a
one-time reward. Boss attempts use no encounter tickets. Retreats, draws, and
losses leave the town dark and can be retried without farming rewards.
Guardian NPCs are Adults; every monster joining the player's collection still
starts as a Baby.

Help residents rebuild after the light returns. Each project consumes its listed
materials and gold once, advances the town from relit to flourishing, and preserves
a memory of people and monsters working together:

- **Lanternford:** calm Mallow and restore the Wayfarer Lantern. Camp rest then
  restores 50 energy instead of 40, with the same one-minute cooldown.
- **Copperbell:** earn Ticktock's trust and repair the Companion Workbench. Craft
  a Zoom Feather from two wood, two stone, one dust, and five gold.
- **Mossmarket:** reach Ruckus and recover the Skyship Blueprint. Preserve the
  design and receive two feathers and two growth treats once. Ships, flying
  machines, and further technology belong to later region updates; this chapter
  does not unlock flight.

The story journal tracks town lights, rebuilding projects, and recovered
technology. Towns already visited in older saves keep their lit shops and Zoom
access, with rebuilding projects still available and no retroactive boss payout.

## A pocket game screen

The player interface occupies one viewport: a compact header, one game scene,
and a five-button bottom menu for Home, Map, Care, Breed, and Arena. Food, items,
statistics, inheritance, encounters, and story details open in bounded overlays.
Only longer overlay contents scroll; the game screen stays fixed.

The v5 screen uses a warm amber-and-cream handheld shell, mint playfield, crisp
pixel borders, local monospace fonts, and a raster pet-room background. The five
touch menus remain available within the fixed viewport, including small phone
screens and safe areas. Decorative hardware marks are not extra game controls.

Detailed PNG atlases provide Dewdrop's Baby, Young, and Adult forms with idle,
blink, jiggle, and sleepy poses. The other twelve species each have three growth
sprites. Terrain changes from worn to restored as the Hearths return; town
buildings, villagers, the Monster Master, eggs, food, and care supplies use their
own raster frames. Animation is presentation only and never grants progress or
advances a battle. Reduced-motion settings disable nonessential animation.
See the [pixel asset guide](dist/assets/pixel/README.md) for every saved PNG,
frame metadata, and exact generation prompts and provenance.

Tapping a companion is a jiggle, not a care action. A deterministic secret search
can reveal one small find per visited world tile. Home guarantees a small starter
find; other tiles can be empty. Counters and finds persist across reloads and do
not award care, Bond, growth, or walking credit. Repeated taps cannot farm items.

The active trail team remains capped at three monsters. Their actual life-stage
sprites share the map canvas with the terrain, scale together, and fit within
the current grid cell. The map supports zoom buttons, dragging, and pinch zoom.
The region begins dim and worn. Defeating its three guardians gradually restores
color, plants, flowers, and light without changing the map seed or discoveries.

Enter a town from Map to use its top-down streets and overlaid direction pad.
Walk beside people, shops, and the guardian square to interact. Houses and the
fountain block movement. Town walking does not generate real steps or encounter
tickets. Residents explain their crisis and change their dialogue after the
light returns and their project is rebuilt. Up to three tappable monster
followers use nearby safe grid cells.

Battles remain strictly turn based. Select every living monster's command and
target, then press Fight to resolve the round in speed order. There is no action
timer. Battle logs open separately without advancing a turn. Away encounters
use the same battle rules automatically; they never challenge story guardians.

## A first companion you earn

New adventures open with Mira's story of the fading Hearth. Meet Dewdrop, your one Baby
slime starter. Give it a nickname and raise it from a tiny jelly into an Adult. No second or third companion is
given at the start.

Recruitment unlocks after raising that starter to Young, reaching 65 Bond, and
completing three ticket-backed Trail encounters. Practice and Arena battles do
not count as Trail encounters. Once unlocked, win a wild Trail battle to earn
the first recruitment invitation; the first eligible recruit is guaranteed.

Every newly recruited or hatched monster starts as a Baby. Growth has three
stages: Baby at 0, Young at 40, and Adult at 100. Only two Adults can breed;
there is no additional level-10 or Bond-40 breeding gate. Breeding retires the
parents permanently from that save after confirmation, and creates an egg that
will hatch as a Baby.
Known abilities remain capped at four actives and two passives.

## Care, games, and walking

Tap a companion for animated jiggles and attitude. Food, washing, play, rest,
growth treats, training charms, and soap improve its needs or development.
Each species has Baby, Young, and Adult artwork. Dewdrop also has dedicated
expression frames; idle motion and tap reactions keep companions animated.

The first three meals each day grant growth. Berry Catch and Memory Match grant
growth for the first three completed rounds of each game per companion daily.
The first three Arena matches per companion grant growth too. Games remain
playable after their daily growth rewards are used.

Every 300 credited steps earns an encounter and supplies. Demo, foreground motion
estimates, and native iPhone credits are tracked separately. Safari's motion
estimate only works while the page is visible; it does not provide screen-off
step collection.

## Explore the first region

The first update includes one persistent 9×9 virtual region. Start at the Hearth,
choose north, east, south, or west on the Trail map, and choose **Set off**. Every
300 new credited steps moves one tile while traveling. Camp stops movement.
Visiting a tile clears its cloud cover and reveals its immediate neighbors.
The game map is imaginary; it does not track GPS or require matching your real
walking direction to your chosen game direction.

Find Lanternford, Copperbell, Mossmarket, and their connecting roads. Visiting a
beacon opens its checkpoint; a town's guardian must be defeated to relight its
checkpoint and shops. Zoom consumes exactly
one Zoom Feather, grants no walking rewards, and only returns to visited places.
Your starter bundle includes one feather; every 1,200 credited steps earns
another. Town supply shops sell one for 35 gold.

Wild terrain can require a family in your active trail team: Grove for tangled
woodland, Ember for hot ground, Odd for the strange marsh, and Gear for ruin
gates. Safe roads connect the towns and checkpoints. Starting Greenway encounters
include visitors from all four families so these gates can be unlocked. A blocked
route stops before the tile; actual walking still earns encounter tickets and
supplies. Choosing a direction and using Zoom are locked during an open encounter.

The region has its own saved generation version and seed. Future regions and
monster updates can extend this save without replacing your collection or map.

## Auto trail and return journals

Auto trail is on by default. In the installed iPhone app, returning from a walk
turns newly recorded steps into earned encounters and resolves them using the
same turn-based combat, ability, growth, and recruitment rules as manual play.
The game catches up on return; it does not keep executing while iOS suspends it.
No progress is invented from elapsed time.

The return journal records battles, gold and items, new Baby recruits, merchant
conversations, and breeding clues. The latest five reports stay in the save.
Merchants never spend your gold automatically. The resolver leaves an existing
manual encounter alone, and pauses after a defeat or draw until you resume it.
You can switch Auto trail off and play manually. Developer-only walk controls are hidden from the player build; automated checks
use labeled simulated steps independently of real iPhone credits.
Foreground native step batches are banked for manual or explicit automatic play.

## Run the browser game

Serve dist/ over HTTP; no dependency installation or build step is required:

    python3 -m http.server 4178 --directory dist --bind 127.0.0.1

Localhost previews the serving computer. Phone motion needs the hosted HTTPS
version. Browser progress uses localStorage, with save export/import in Settings.
Cached assets can work offline after an initial visit when the host and browser
allow it; private hosting may still require an online sign-in.

## iPhone screen-off walking

Open [ios/Hearthwild.xcodeproj](ios/Hearthwild.xcodeproj) in full Xcode. The app
bundles the web game and uses Core Motion's historical pedometer data to catch up
when it becomes active. After choosing **Enable iPhone walking** and allowing
Motion & Fitness, carry the iPhone with the screen locked, then return to sync.
The game does not keep JavaScript or GPS running in the background.

The baseline starts after permission. Available history covers up to seven days;
a powered-off phone cannot record a walk. Pending receipts and cumulative
checkpoints prevent a repeated sync from crediting the same steps twice.
See [the iPhone guide](ios/README.md) for bridge behavior, setup, and device checks.

After changing dist/, refresh the native bundle with:

    python3 ios/sync-web-assets.py

Full Xcode and an iPhone are required to build, sign, install, and test the app.
This workspace has Command Line Tools, so Swift parsing and ledger tests do not
establish that the iOS target builds or that physical step collection works.
The source project is not a signed installable app.

For personal-device testing, sign in to a free Apple Account in Xcode and choose
its Personal Team under Signing & Capabilities. Apple's personal provisioning
profiles expire after seven days, requiring a rebuild and reinstall.
[Apple's Personal Team guidance](https://developer.apple.com/help/account/basics/about-your-developer-account).

## Standalone pocket pet — planned

The future standalone target is the Waveshare ESP32-S3-Touch-AMOLED-1.8 with a
rechargeable battery. The playable browser game supplies the reference rules and
presentation. No Hearthwild ESP32 firmware has been built or flashed, and no
device has been purchased or physically tested. These web PNG masters also need
a separate, bounded device-asset pipeline before use in a native renderer.

Nearby-device BLE discovery, cosmetic greetings, and approved battles, trades,
or shared breeding are planned. They are not implemented in this browser game
or in released ESP32 firmware. A future gadget is intended to raise its pet and
record its own walking without a phone; that sensor and screen-off behavior
still needs hardware validation.

See the [hardware overview and bring-up plan](hardware/README.md) and
[ESP32 architecture and peer-protocol draft](hardware/esp32/ARCHITECTURE.md).

## Checks and saved progress

Run the provided JavaScript checks from this directory:

    node tests/engine.test.mjs
    node tests/ui.test.mjs
    node tests/onboarding.test.mjs
    node tests/pet-games.test.mjs
    node tests/motion.test.mjs
    node tests/native-walking.test.mjs
    node tests/expedition.test.mjs
    node tests/expedition-view.test.mjs
    node tests/world.test.mjs
    node tests/world-view.test.mjs
    node tests/story.test.mjs
    node tests/story-view.test.mjs
    node tests/secrets.test.mjs
    node tests/compact-ui.test.mjs
    node tests/town-view.test.mjs
    node tests/pixel-art.test.mjs
    node tests/world-town-atlas.test.mjs
    node tests/care-atlas.test.mjs

Native syntax, plist, step-ledger, and later Xcode build commands are listed in
[ios/README.md](ios/README.md). A physical iPhone still needs permission,
lock/unlock, relaunch, and repeated-sync testing.

Version-1 and version-2 saves retain their collections, items, levels, abilities,
lineage, and discoveries. Existing collections are not reduced to one monster or
forced through the new opening. Version-2 growth is preserved; version-1
companions enter the growth system as Babies while keeping their old levels.
Safari and the native app have separate saves, so moving an adventure uses
export/import rather than account sync.

Multiplayer, chat, trading, GPS biome detection, permanent battle losses, and a
shared economy are not connected. The broader concept is maintained in the
Hearthwild Game Design and Monster Breeding Guide.
