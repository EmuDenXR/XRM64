# Paper Mario US map catalog

`maps.csv` contains one candidate launch per distinct map ID string. The catalog
covers 28 areas and 420 named maps. It describes potential coverage. Count a
map as visited only after confirming the destination in the running game.

| Column | Meaning |
| --- | --- |
| `area`, `map` | Zero-based decimal indices into the area table and that area's map array. |
| `name` | Internal map ID. Numeric suffixes can differ from array indices. |
| `entry` | Suggested starting entry for the first probe. |
| `story` | Proposed signed story byte. Use `story & 255` to encode it as an unsigned byte. |
| `kind` | QA grouping. Start with `field`. Score scripted scenes separately. |
| `entries` | Space-separated decimal indices for follow-up probes, including `entry`. |
| `region` | English label for reporting. |

The 389 `field` candidates include towns, dungeons and some scripted rooms.
The 22 `special` candidates include travel sequences, titles, cutscenes,
minigames and endings. The 9 `test` maps belong to the debug area. There are
1,324 candidate entries across these groups, of which 1,199 belong to
`field`. A single run per map samples just one of those entries.

## Interpreting results

The suggested entries, story values and groupings are test choices. A fresh
start with an adjusted story byte lacks the full sequence of party members,
inventory, local flags and events that normally precede a chapter. Verify a
suspicious result with an alternative entry, a normal door transition or a
matching save state before diagnosing a rendering issue. Report interrupted
loads and immediate redirects separately. A cinematic can deliberately move
the camera or put characters high above the player.

- [Mario's house](https://github.com/pmret/papermario/blob/222af07f2ce4250c1eb70f751fefe8a8476fae96/src/world/area_kmr/kmr_20/main.c) is area 0, map 11.
  Entry 4 samples a return visit. Run a separate opening probe at entry 0
  with story -128 to see the letter delivery and Luigi's return.
- [Goomba Village](https://github.com/pmret/papermario/blob/222af07f2ce4250c1eb70f751fefe8a8476fae96/src/world/area_kmr/kmr_02/main.c) uses entry 1
  to approach on foot. The NPCs change with story progress.
- [Peach's Castle](https://github.com/pmret/papermario/blob/222af07f2ce4250c1eb70f751fefe8a8476fae96/src/world/area_kkj/kkj_00/main.c) starts at
  entry 1 for the ordinary doorway. Entry 5 starts the party introduction.
- [The fortress cell](https://github.com/pmret/papermario/blob/222af07f2ce4250c1eb70f751fefe8a8476fae96/src/world/area_trd/trd_06/main.c) uses entry
  1 for a door arrival. Entry 0 triggers a fall through a trap.
- [The sky scene](https://github.com/pmret/papermario/blob/222af07f2ce4250c1eb70f751fefe8a8476fae96/src/world/area_hos/hos_10/main.c) uses entry 2
  to trigger the spirits' flight.

## Data provenance

IDs and story constants were checked against [pmret/papermario at
222af07](https://github.com/pmret/papermario/tree/222af07f2ce4250c1eb70f751fefe8a8476fae96). To reproduce the
index, iterate [`gAreas` and each MapConfig array](https://github.com/pmret/papermario/blob/222af07f2ce4250c1eb70f751fefe8a8476fae96/src/world/world.c)
in order. Keep the original indices when skipping the second `kkj_26` at
area 4, map 21. Name lookup resolves to area 4, map 20. Ignore the final empty
area. `nok_10` has an entrance symbol but no matching map slot.

Use [entrance declarations](https://github.com/pmret/papermario/blob/222af07f2ce4250c1eb70f751fefe8a8476fae96/src/world/entrances.h) that also fit the
[map's entry list](https://github.com/pmret/papermario/blob/222af07f2ce4250c1eb70f751fefe8a8476fae96/include/map.h). Nine additional script IDs exceed
the respective coordinate arrays and were omitted from direct spawn candidates.

| Map settings | Script IDs omitted |
| --- | --- |
| [mac_06](https://github.com/pmret/papermario/blob/222af07f2ce4250c1eb70f751fefe8a8476fae96/src/world/area_mac/mac_06/settings.c) | 1 |
| [kkj_25](https://github.com/pmret/papermario/blob/222af07f2ce4250c1eb70f751fefe8a8476fae96/src/world/area_kkj/kkj_25/settings.c) | 1, 2 |
| [hos_04](https://github.com/pmret/papermario/blob/222af07f2ce4250c1eb70f751fefe8a8476fae96/src/world/area_hos/hos_04/settings.c) | 5, 6, 7 |
| [dgb_00](https://github.com/pmret/papermario/blob/222af07f2ce4250c1eb70f751fefe8a8476fae96/src/world/area_dgb/dgb_00/settings.c) | 2 |
| [flo_00](https://github.com/pmret/papermario/blob/222af07f2ce4250c1eb70f751fefe8a8476fae96/src/world/area_flo/flo_00/settings.c) | 11 |
| [osr_02](https://github.com/pmret/papermario/blob/222af07f2ce4250c1eb70f751fefe8a8476fae96/src/world/area_osr/osr_02/settings.c) | 2 |

[kpa_08](https://github.com/pmret/papermario/blob/222af07f2ce4250c1eb70f751fefe8a8476fae96/src/world/area_kpa/kpa_08/settings.c) and
[kpa_09](https://github.com/pmret/papermario/blob/222af07f2ce4250c1eb70f751fefe8a8476fae96/src/world/area_kpa/kpa_09/settings.c) both advertise 11
entries but define just two positions each. Only 0 and 1 are included.

Use [StoryProgress](https://github.com/pmret/papermario/blob/222af07f2ce4250c1eb70f751fefe8a8476fae96/include/enums.h) for the signed values. For the US
image, [gCurrentSaveFile](https://github.com/pmret/papermario/blob/222af07f2ce4250c1eb70f751fefe8a8476fae96/ver/us/symbol_addrs.txt) at 0x800DACC0 plus
[SaveData.globalBytes](https://github.com/pmret/papermario/blob/222af07f2ce4250c1eb70f751fefe8a8476fae96/include/common_structs.h) at offset 0x10B0
and [GB_StoryProgress](https://github.com/pmret/papermario/blob/222af07f2ce4250c1eb70f751fefe8a8476fae96/include/saved_byte_names.h) at index 0 give
RDRAM offset 0xDBD70 before byte-order conversion. Keep any changes inside an
isolated emulation session with disposable save paths.
