# Known differences

What is not the same when a fastfile is unlinked and linked again. Nothing of this can be seen in the game.

## Values that the linker leaves undefined

`linker_pc` writes some values that it never sets, or addresses in its own memory. They are different every time a fastfile is made, also
with the original raw files. `--compare` shows them separately as "undefined"; two fastfiles that differ only in these values count as
identical.

| Game | Value |
|---|---|
| Both | the menu that an item belongs to (`itemDef_s.parent`), and the data of items that have none (`typeData`) |
| Both | `writable` and `codeConstant` of water |
| Both | the `xmodelpieces` lines of the asset list; the asset itself is never saved |
| Call of Duty 4 | the address of the samples in a loaded sound (`data_ptr`, `initial_ptr`) |
| Call of Duty 4 | the driver settings of the sound (`snddriverglobals`) in the asset list |
| Call of Duty 4 | four bytes in maps without layered materials (`GfxWorld.vld.data`) |

## Fastfiles that were not made with the released linker

Some fastfiles of the games are older or newer than the `linker_pc` of the mod tools.

- **Tree canopies** (World at War, 22 fastfiles): the released linker marks the technique set `mc_treecanopy` with one more flag. The marks
  are missing in the maps that came with the game.

## Maps and mods of the community

They were made with the released `linker_pc`, so they can come out exactly the same. But the linker goes on when it does not find a file, and
that changes more than the asset with this file. The same fastfile comes out only when

- the files that its author did not have are missing again. `loss_report\<zone>_linker_errors.txt` names them. An example: the numbers of the
  materials (`drawSurf`) count all materials that were loaded, so they are one higher when a material is there that the author did not have;
- the files of the basic fastfiles are the ones that its author used. Some authors had changed effects or materials of the game. Two maps show
  it: 38 materials of nazi_zombie_snipe and 37 of tmg_sky_beta get another number (`drawSurf`), nothing else in these materials differs. Two
  materials of the game that the linker loads, but does not save, had a normal map and a specular map on the PC of the author (`mtl_fx_shell`
  and `lambert1` or `mtl_usa_knife`). With such files all these numbers are the same again.

## Faults of the linker

- **Sounds that lost their file:** when two sound tables have an alias with the same name, the linker skips the second one. Other aliases that
  use the same file lose it then and are silent. The fastfile does not say which file it was. The unlinked table gets `null.wav`, which is
  silent, too; with `--exact` the aliases lose their file again.
- **Brushes without thickness** can push other brushes out of the collision of a map. Which ones is not in the fastfile. The new map has the
  same collision, and the loss report has the number of these brushes.
- **Collision trees** (Call of Duty 4: 88 models in 19 fastfiles, and seven in bog_a of the demo; World at War: one in ber3b): when the linker
  divides the triangles of a model into a tree, it can use a value that it never set. Then the tree depends on what the linker did before, also
  for another fastfile in the same run. The studio made several fastfiles in one run. The tree has the same triangles, only in other nodes. The
  zone files and effects that came with the mod tools give the same trees as the unlinked ones, so the raw files are not the reason. An example:
  mp_showdown gets all of its old trees when the linker makes any small map before it in the same run. Only one model of armada is an exception:
  its zone file included another one, and nothing in the fastfile shows that.

## Things that a fastfile does not say

- **Order of equal models in a map** (World at War, 41 maps): the linker sorts the models of a map, and models that are equal for the sorting
  (same model, light and reflection probe) can end up in another order, because the fastfile does not say where the models without collision
  stood in the map. Every model has the right place, angles and size. With `--exact` the order is the same too, but then the map file has two
  entities for most models: one for the collision and one that is drawn.
- **Order of the asset list** (common of Call of Duty 4, pel1, nazi_zombie_factory): the names of assets that belong to other fastfiles
  (written with a comma, `,name`) can stand at another place: their files come from the other fastfile, which does not always show in which
  order an effect or a model names its parts.
- **Numbers of the script strings** (one name each in mp_airfield, mp_downfall and mp_seelow): they depend on the order in which the linker saw
  all strings, also those that are not in the fastfile. The strings and every use of them are the same. With `--exact` a World at War map gets
  some entities that only have a name, and then the other numbers are the same, too.
- **Memory use of models** (`memUsage`, one model of nazi_zombie_factory): the linker counts a file that several models share only once. The game
  has two versions of the model file of this pistol, an older one in common.ff and a newer one in this map. Both have the same name, so the
  unlinked files can only have one of them.
- **Error log:** `linker_pc` puts the errors of its run into the fastfile, in a raw file with the name of the zone. The old ones are in
  `loss_report\<zone>_linker_errors.txt`. The new fastfile has the same errors when they come from missing sounds, from a model without a
  physics preset, or, with `--exact`, from lines of the zone source that did not work and from color corrections that did not exist. These
  cannot come back:
  - errors with the folder of the zone source: the studio had it in `../share/zone_source`, the released linker has another one (mp_drum,
    mp_makin_day, pby_fly, oki2);
  - errors of the shader compiler, which needs the shader sources of the mod tools (ber3, mp_nachtfeuer, nazi_zombie_asylum);
  - errors about the same alias in two sound tables or twice in one (pel1a, nazi_zombie_factory), and about an effect that something in ber3b
    used;
  - errors about a file with texts that was missing (mp_broadcast_load and mp_carentan_load of Call of Duty 4).

  The other way round, common.ff of Call of Duty 4 gets an error that it did not have: it uses two materials that only other fastfiles have.
  World at War was linked with the option `-nofiltercolor`, which keeps the color codes in the messages.
- **Name of the fastfile:** the raw file with the errors has the name that the fastfile had when it was made. When somebody gave the fastfile
  another name later, the new one has that name.
