# rigTrueType

![preview](examples/truetype/img/preview.png)

CODE trunk: open a TTF, stamp coverage, emit glyph contours. One upstream
[stb_truetype](https://github.com/nothings/stb) (v1.26). STATIC, no ImGui, no GL,
no `IRenderer`.

Add `rigTrueType` to `app.json`, or list a leaf that depends on it. Current
leaves: **rigSvg** (thumbnail text stamp), **rigVectorEditor** (text to
outline `CPaths`, measure, caret), **rigImTui** (Roboto atlas bake + kern).
GPU text present is not this pack - see **rigVarFont** (Slug / atlas).

```cpp
#include "Face.h"

rigkit::typeface::Face face;
rigkit::typeface::loadFace("Roboto-Regular", face);

rigkit::typeface::GlyphCover cover;
rigkit::typeface::stampCodepoint(face, 'A', 48.f, cover);

std::vector<rigkit::typeface::GlyphVertex> verts;
const float scale = rigkit::typeface::scaleForPixelHeight(face, 24.f);
rigkit::typeface::glyphOutline(face, 'A', scale, verts);
```

Does not do variable axes, OT features, HarfBuzz, GPU atlases, or UFO
reconstruct. Those stay in **rigVarFont** / **rigFont**. Dear ImGui keeps its own
`imstb_truetype.h`. Do not load untrusted font files - stb_truetype does not
range-check offsets.

## Example

Specimen window: outline + coverage stamp + kerned sample word.

```bash
cmake -S examples/truetype -B examples/truetype/build
cmake --build examples/truetype/build --target example-truetype
```

## Style

Format first-party `src/` and `examples/` with clang-format before commit (never `third_party/`).

```bash
./tools/format.sh
./tools/install-hooks.sh    # once per clone - pre-commit formats staged C/C++
```

Hooks only look for `clang-format` on PATH and warn, without formatting, when it is missing. Put it on PATH:

- **Windows:** install [LLVM](https://github.com/llvm/llvm-project/releases) (enable "Add LLVM to the system PATH"), or `winget install LLVM.LLVM`, then open a new shell. Confirm: `clang-format --version`.
- **macOS:** `brew install clang-format`
- **Linux:** `sudo apt install clang-format`

From a RigKit host checkout, `./tools/install-hooks.sh` wires every pack repo. Full policy: [RigKit packs Style](https://github.com/rigkid/RigKit/blob/main/packs/README.md#style).

[API/docs](https://rigkid.github.io/rigTrueType/)
