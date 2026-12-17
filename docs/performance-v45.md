# V45: host runtime and audio correctness
- Exact GE plain-register runs over at most 32 mapped words, bounded by list stall and command budget. No special commands executed in bulk.
- Two-way 512-set positive AOT dispatch cache (1,024 entries); misses still resolve through the existing dispatcher and registration invalidates all entries.
- Native audio worker uses a one-shot event rather than 1 ms poll, recycles PCM vector capacity, flushes the exact PCM range for the DSP before enqueue, reports cache errors and channel restarts. Restart counts include intentional pauses, not only underruns. Does not manufacture samples or speed up gameplay.
- V45 accepts the V44 fast/turbo profile. No guest program or resources modified, no unconditional GPU threading or extra graphics removal.
- Hardware FPS and audio stability are unverified. Previous report was interpreter-only; ensure V45 build identity, AOT function count and GPU presents before comparing.
