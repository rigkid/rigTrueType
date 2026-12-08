# truetype

![preview](img/preview.png)

Roboto specimen for **rigTrueType**: large outline `A`, coverage stamp, and a
kerned `Type` sample using `stampCodepoint`, `glyphOutline`, `advanceCodepoint`,
and `kernCodepoints`.

```bash
cmake -S . -B build
cmake --build build --target example-truetype
./build/bin/example-truetype
```

From a RigKit host checkout:

```bash
cmake -S packs/rigTrueType/examples/truetype -B packs/rigTrueType/examples/truetype/build
cmake --build packs/rigTrueType/examples/truetype/build --target example-truetype
```

Preview capture (optional): set `RIGKIT_CAPTURE_PREVIEW=1` before running; PNG
lands in `build/bin/data/export/`.
