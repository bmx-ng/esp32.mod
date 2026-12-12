# RGB scanout after disjoint updates

The host test in `rgb_preserve.c` checks which bytes the CPU copies.
The additional hardware check below detects copies that are still in the
CPU data cache when DMA starts scanning the new front buffer.

Use an S31 Korvo-1 with the 800×480 panel and two RGB565 PSRAM buffers.
In the Embedded.UI `home_korvo.bmx` example on Home, tap Day, Away, Day,
Away, Night, Day, Night, Away, Night, Day. Let the bar settle between taps.
Watch the entire preset row during each following bar animation. No bands
of the previous pressed or selected state should appear.

For an instrumented check, inject touch down and up at the centres of
those segments. Present each event and each animation step separately.
Advance brightness by at most seven points per step, clamped to the target.
Begin every pass with a full Day repaint at 80% and focus cleared.

1. Force a full redraw for every frame and capture reference hashes.
2. Replay with normal damage tracking. Retain the render buffer pointer
   before presenting. After the first brightness step of each transition,
   hash the submitted buffer through that pointer. The display's buffer
   object now refers to the other buffer.
3. Repeat step 2 with a memory-to-cache invalidation before each hash.
   In this diagnostic only, call
   `esp_cache_msync(submitted, 768000, ESP_CACHE_MSYNC_FLAG_DIR_M2C)`
   on the aligned, owned, read-only scanout buffer. Require ESP_OK.
   This discards any CPU-only writes and reveals what DMA can read.
   Never invalidate the next render target this way.

Avoid hashing between release and the first brightness step. Scanning the
whole framebuffer can evict dirty cache lines and mask the fault.
The first Day tap changes nothing, leaving nine checks per replay.
Before the fix the CPU checks passed but all nine PSRAM checks failed
on each of five replays. Night after Away showed 19 incorrect rows
between y=348 and y=367. The multi-buffer driver must publish the entire
scanout buffer even when the new damage is just a few rows. The original
damage bounds still determine how much to copy for preservation.

With the fix, all 45 PSRAM checks matched the full redraws over five
replays of the same 95-frame sequence on the Korvo at -O2.
