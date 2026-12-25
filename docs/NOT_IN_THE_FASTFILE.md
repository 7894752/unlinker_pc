# What is not in the fastfile

`linker_pc` keeps only what the game needs. Everything in this list is thrown away when a fastfile is made, so no program can bring it
back. The second column says what the unlinked files have instead.

None of it changes the fastfile that `linker_pc` builds from the unlinked files. Where the program had to give up something that does
matter, it writes a line into `loss_report\<zone>.csv`. See also [KNOWN_DIFFERENCES.md](KNOWN_DIFFERENCES.md).

## Maps

| Lost | The unlinked files have |
|---|---|
| The `.map` file: brushes and patches of the editor, texture alignment, groups, layers, prefabs | the compiled map as `<map>.d3dbsp`, and all its entities as text in `<map>.d3dbsp.ents` |
| Lights that are baked into the lightmaps | the finished lightmaps and the light grid. Lights that the game switches or moves are there |
| Entities that only the editor and the map compiler use: `reflection_probe`, `info_corona`, `misc_prefab`, `func_group` | nothing |
| Boxes around the nodes of the BSP tree | zeros, neither the linker nor the light compiler reads them |
| Normals and tangents of the world in full precision | the 8 bits per axis that the game has |
| Pixels of reflection probes that are darker than the black level of their color setting | the black level; the picture in the game is the same |
| World at War: the second copy of surfaces with layered materials, without the layers | nothing, no program reads it |
| Brushes that the linker dropped from the collision, because a brush without thickness stood in the same part of the map | nothing; the loss report has their number |

## Materials and techniques

| Lost | The unlinked files have |
|---|---|
| Usage and locale, which only sort the lists of the editor | the usual values for materials of the map, otherwise none |
| Contents, and the surface flags that the renderer does not need | the values in the material list of the map; without a map the usual ones for the type of the surface |
| "For models" and "for the world" | decided from the use of the material and its name |
| Render states that no technique of the material uses | the usual ones |
| Sort key, culling, alpha test and depth settings of a material that a map only uses as an upper layer | the usual values, with a line in the loss report |
| Names of textures, constants and shader parameters; the fastfile has only a hash of each | the name with this hash. For an unknown one the program makes up a name with the same hash and writes a line into the loss report |
| The technique types that only Radiant uses, for example "fakelight" | written again by the rules that all technique sets of the mod tools follow |
| World at War: arguments in a technique file that the shader does not use | nothing, the linker skips these lines |
| Source code of the shaders | the compiled programs in `raw\shader_bin` |

## Images and sounds

| Lost | The unlinked files have |
|---|---|
| Pixels of images and data of streamed sounds that are in the `.iwd` files | their names in `loss_report\<zone>_iwd_files.txt`, or small stand-ins with `--placeholders`. Only the pictures of lights get their pixels back: `linker_pc` copies them into the lightmap of a map |
| Call of Duty 4: parts of a `.wav` file that are neither format nor sound, for example the author | nothing |
| Names of the sound tables | one table with the name of the fastfile, or several with a number |
| The file of a sound that the linker lost, because another sound table already had an alias with this name | `null.wav`, which is silent, too |

## Models and animations

| Lost | The unlinked files have |
|---|---|
| The files that the asset manager made the assets from (`.xmodel_export`, `.xanim_export`, `.tga`, `.gdt`) | the converted files, which the linker reads |
| Names of the files for the levels of detail | the name of the model and the number of the level |
| Normals, tangents and texture coordinates in full precision | numbers that are packed into the same bits |
| World at War: the original order of the vertices in some surfaces without bones | an order that gives the same surface |
| Order of the bones in an animation, when neither the numbers of the script strings nor a model or another animation of the fastfile show it | the most likely order |
| The sign of a rotation that starts with w = 0; both mean the same rotation | plus or minus after the other tracks |

## Effects, weapons, menus and tables

| Lost | The unlinked files have |
|---|---|
| Effects: the keys of a curve between two stored samples | curves that give exactly the same samples, with keys mostly at places the effects editor uses. Most of them are the original ones |
| Effects: settings that do nothing for this kind of element, and names of the graphs | the default values |
| Weapons: settings with the same value as the default | the values, all settings are written |
| Menus: comments, macros and `#include` lines | the finished menu, with the names of the constants in `ui\menu_constants.h` |
| Localized strings: comments, and the texts of other languages | the texts of the fastfile, always as `LANG_ENGLISH`, because that is what the linker reads for an English fastfile |
| String tables: quotation marks that are not needed | the same cells |

## Zone source

| Lost | The unlinked files have |
|---|---|
| Lines for assets that another asset brings along anyway | only the lines that are needed, so that `linker_pc` puts the assets into the same order |
| `include` lines | one zone source for the whole fastfile. When the models show that some of them came from an included file, a second one, `<zone>_include.csv` |
| Which fastfiles the `ignore` lines named | the fastfiles that belong to this kind of fastfile, checked against the assets that are missing |
