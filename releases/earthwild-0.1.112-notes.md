# EarthWild 0.1.112 — OTA working-memory repair

The affected watch was running0.1.109. Check successfully verified0.1.111,
but Download could not allocate an8192-byte worker stack: its largest free
internal block was7680 bytes despite13655 total free bytes.

- The download worker uses a7168-byte internal stack. Its signed release scratch
  record reuses the operation-owned release object, reducing the SD worker frame
  from1712 to512 bytes. Flash operations keep an internal stack.
- Artwork source records occupy one pointer-sized word. Raw-format flags use
  existing padding, freeing internal RAM across all image metadata. Original
  pixels, dimensions, alpha and quality are unchanged.
- Both standard and SD OTA tracks retain their behavior and save compatibility.
  SD keeps its reserved2KiB transfer buffer and long-install handoff protection.
- The download logs remaining task stack so physical OTA testing can verify
  actual headroom rather than rely only on static estimates.
- No save, profile, Wi-Fi or partition-format changes. Guides refreshed.
