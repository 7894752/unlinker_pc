# Third-party notices

The components below are included under their own terms.

## id Software (Quake III Arena, Return to Castle Wolfenstein, Wolfenstein: Enemy Territory)

The structures in `src/cod4/engine` and `src/cod5/engine` and the code that reads them in `src/cod4/load` and `src/cod5/load` are made
from the reconstructed source of `linker_pc`. Part of it, for example the vectors, planes and entities of a map, descends from code that
id Software published under the GNU GPL version 2 or, at your option, any later version. It is used here under version 3 together with
the additional terms of the Wolfenstein releases, see [COPYING](COPYING). No file is an original id Software, Infinity Ward or Treyarch
source release.

## zlib 1.1.4 (`src/zlib`)

Copyright (C) 1995-2002 Jean-loup Gailly and Mark Adler. The licence is in `src/zlib/LICENSE` and in `zlib.h`:

> This software is provided 'as-is', without any express or implied warranty. In no event will the authors be held
> liable for any damages arising from the use of this software.
>
> Permission is granted to anyone to use this software for any purpose, including commercial applications, and to alter
> it and redistribute it freely, subject to the following restrictions:
>
> 1. The origin of this software must not be misrepresented; you must not claim that you wrote the original software.
>    If you use this software in a product, an acknowledgment in the product documentation would be appreciated but is not
>    required.
> 2. Altered source versions must be plainly marked as such, and must not be misrepresented as being the original software.
> 3. This notice may not be removed or altered from any source distribution.

This copy is altered from zlib 1.1.4 in the same way as the one in `linker_pc`: ANSI prototypes and the allocation of the engine in
`zutil.c`. Only the units for decompression are included.

## Not included

No Microsoft software, no part of the original `linker_pc.exe` and no file of the games is distributed here.
