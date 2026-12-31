# P&G Special level maps

Sources: `STAGE_n.F` (tile set), `STAGE_n.MAP` (map), `PEE.HSV` (palettes). The file format is described in your `stage_extract.py`; below is a cross-check against the game code and what was added.

## STAGE_n.F
- Offset 33: u16, tile count minus 1. From 35: for each tile a u16 width, u16 height, then width*height bytes of palette indices. All tiles are 16x16. One extra byte is left at the end of the file.
- Code: the loader `36F8:0059` reads exactly this way (seek 0x21, then 0x23). Memory for tiles is allocated in advance for 0x14D = 333 tiles (`36F8:0001`, 256 bytes each). Level 3 uses all 333.
- Tile counts: 222, 323, 333, 181, 237, 316, 274 (levels 1..7).

## STAGE_n.MAP
- Offset 100: u16 cols, u16 rows, two more u16. In all levels 160 x 12 tiles, i.e. 2560 x 192 pixels.
- The loader `36AC:0009` reads and discards the last two header words (in levels 3, 5, 7 they are nonzero: 48/4, 125/7, 118/0; meaning unknown, traces of the editor).
- From 0x100: rows lines of cols u16 words, tile numbers. In memory the map lies at DS:16EA with a row stride of 0x154 bytes (up to 170 columns), hence the direct indexing `[(row)*0x154 + col*2]`.
- The rest of the file (1920 bytes, zeros in all seven levels) is not read by the loader. There is no collision or attribute layer in the map.
- Number 0 is also drawn as an ordinary tile (it is used in level 7).

## Rendering (`36AC:0107`)
- Camera x: DS:26EE (pixels). Camera y: DS:26F0 (effectively 0 in the games using this map).
- First column: `cam_x / 16`, subpixel shift `cam_x % 16`. Columns `cam_x/16 + 1 .. +19` are drawn into a 320-byte buffer, x = (column - cam_x/16)*16 - cam_x%16. The world x of column c lands in the buffer as c*16 - cam_x.
- Rows: 12 of them, y = 4 + 16*r + screen-shake offset. A tile is copied without transparency (`36F8:017B`, 8 words per line, stride 320).
- Screen shake: if DS:26EA == 1, the index DS:26EC grows from 0 to 6, y offsets: 0, -4, 3, -3, 0, 1, -1 (table DS:26DA); after the seventh frame the flag is cleared.
- Visible area when copying the buffer to the screen (`1054:0F56`): rows 4..195, starting at x = 16, 0x90 words each (output: 288 bytes; the copy units are presumably words, as in the full-screen call with 32000). This matches the player's bounds: x is not less than cam_x + 0x10.
- The camera follows the players (`36AC:0107`, first half): the player is clamped to [cam_x + 16, DS:26FA + 200]; when the player goes right of cam_x + 200, the camera shifts by the difference. The two-player logic (who leads the camera) has not been fully worked out; this is a hypothesis.
- Palette: entry (25 + n) in PEE.HSV, confirmed visually for all seven levels (see `assets/levels/all_stages_overview.png`).

## Scene objects (2E89:0019, partly worked out already)
Animated background details (doors, lights, a train, etc.) are drawn separately as sprites: arrays DS:387C (active), 389A (x), 38B8 (y), 3912 (base frame), 3930 (frame cycle length); frame = base + (frame counter % length). Branches by level number DS:341F: 1, 3, 4, 7 are special, the rest are common. How these arrays are filled per level has not been worked out yet.

## Package files
- `src/pg_level.h`: map and tile loader (C++, no dependencies).
- `assets/levels/stageN.json` (cols, rows, tiles[row][col]), `stageN_map.png` (the whole map), `stageN_tiles.png` (tile sheet), `all_stages_overview.png`.
- `tools/stage_extract.py`: your script, unchanged.
