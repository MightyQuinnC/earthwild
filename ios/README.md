# Hearthwild for iPhone

This project wraps the bundled Hearthwild game in a native iPhone app and adds
Core Motion step-history syncing. New adventures start with Dewdrop, a Baby
slime. Auto trail resolves walking encounters on return and keeps a journal of
battles, finds, and conversations. It does not keep JavaScript or GPS running
while the screen is locked.

## Current validation

The JavaScript adapter tests, native step-ledger tests, Swift syntax checks, and
project/plist validation can run with the tools included on this Mac. A full iOS
build, signing, installation, and physical iPhone walking test still require
Xcode and a connected iPhone. Do not describe source checks as a device test.

## Open and install

1. If you are working from the complete source repository, run:
   python3 ios/sync-web-assets.py
   An exported iPhone project already includes its Web resources; this copy step
   is only needed after changing the web source.
2. Open ios/Hearthwild.xcodeproj in Xcode.
3. Select the Hearthwild target, then Signing & Capabilities. Choose your Apple
   development team and an available bundle identifier.
4. Connect your iPhone, select it as the run destination, and run the app. Complete
   any Xcode/iPhone development authorization prompts yourself.
5. In Hearthwild, finish the starter introduction and choose Enable iPhone walking.
   Allow Motion & Fitness when the iPhone asks.
6. Walk while carrying the iPhone with its screen locked, then reopen Hearthwild.
   Sync credits the system-recorded steps since the saved checkpoint.

The project uses automatic signing and no paid HealthKit entitlement. A simulator
does not provide a meaningful real-world pedometer test.

## How screen-off walking works

The first explicit enable action establishes a baseline after Motion & Fitness
permission. Earlier steps are not imported. When the app becomes active, and
periodically while it is active, CMPedometer queries the interval since its
saved checkpoint. The phone's system pedometer supplies historical walking data;
the game does not have to execute while the screen is locked.

Apple retains only the previous seven days of pedometer history. Return to the
app within that window to collect available steps. A powered-off phone cannot
record a walk.

Every nonzero result saves a pending receipt before the web game sees
it. The game saves a per-installation cumulative high-water mark, then returns
true to the JavaScript adapter. Only then does the adapter acknowledge the native
receipt and advance the native checkpoint. Retries deliver the same receipt.

Payload fields are receiptId, installationId, steps, totalSteps, start, and end.
Times are integer Unix milliseconds. totalSteps is a cumulative native count;
the engine calculates the unapplied difference instead of trusting repeated
increment messages. No step history is sent to an external server.

## JavaScript API

dist/native-walking.mjs exports:

- isNativeWalkingAvailable(): true only in the native wrapper.
- new NativeWalking({ onCredit, onStatus })
- status(), enable(), sync(), ack(receiptId), and destroy()

onCredit receives the payload above. Return true only after the game reduction
and local save succeed. A false return or thrown error leaves the receipt pending
for a later sync. onStatus receives native availability, permission, and status.

The native bridge is restricted to the main frame at hearthwild://app. External
web navigation opens in Safari and cannot invoke the game bridge. The app serves
its bundled HTML, modules, and images through a local scheme handler, with module
MIME types and query strings handled correctly. Service workers are unnecessary
for a native bundle.

The Safari game and the installed app have separate local storage. Export a save
from Safari and import that file in the installed app if you want to move an
existing adventure; there is no account sync. Native JSON exports use the iPhone
share sheet so the backup can be saved to Files. Export/import still needs a
physical-device acceptance check.

The walking ledger is written to this app's local preferences before credit is
delivered and after acknowledgement. UserDefaults writes to disk asynchronously;
this is a local prototype checkpoint, not a server-backed or power-loss-proof
transaction log. The game's saved cumulative high-water mark prevents ordinary
receipt retries from granting the same steps again.

## Checks

From the repository root:

    node tests/native-walking.test.mjs
    swiftc ios/Hearthwild/StepLedger.swift ios/Tests/StepLedgerTests.swift -o ios/.build/step-ledger-tests
    ios/.build/step-ledger-tests
    swiftc -frontend -parse ios/Hearthwild/*.swift
    plutil -lint ios/Hearthwild/Info.plist ios/Hearthwild/PrivacyInfo.xcprivacy ios/Hearthwild.xcodeproj/project.pbxproj

After Xcode is available, a simulator build check can use:

    xcodebuild -project ios/Hearthwild.xcodeproj -scheme Hearthwild -sdk iphonesimulator -configuration Debug -derivedDataPath ios/DerivedData CODE_SIGNING_ALLOWED=NO build

Simulator compilation does not validate real step collection. Device acceptance
checks must include permission denial, enabled walking, lock/unlock, process
termination, repeated sync, no-step intervals, and returning after seven days.

## Official references

- [Apple CMPedometer](https://developer.apple.com/documentation/coremotion/cmpedometer)
- [Historical pedometer data and the seven-day limit](https://developer.apple.com/documentation/coremotion/cmpedometer/querypedometerdata(from:to:withhandler:))
- [WKURLSchemeHandler](https://developer.apple.com/documentation/webkit/wkurlschemehandler)
- [Required-reason privacy manifest entries](https://developer.apple.com/documentation/technotes/tn3183-adding-required-reason-api-entries-to-your-privacy-manifest)
