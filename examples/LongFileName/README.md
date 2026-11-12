# LongFileName

3-level LFN nesting, 5 random files 500–2000 B (deterministic LCG, no `rand()`).

- Creates `LongDirectoryName_LevelOne_…/LevelTwo_…/LevelThree_…`
- Round-trips 5 files (streamed 64 B chunks, verify on the fly)
- `listDir` on the deepest dir → expects `count=5`

Prints one line per file + `PASS (5/5 + list)`. Mirrors harness `alntest` (5/5 + 3/3).



