# truetype

![preview](img/preview.png)

Load Roboto-Regular, stamp `A`, and draw the coverage plus outline vertices.

```bash
cmake -S . -B build
cmake --build build --target truetype
./build/bin/truetype
```

Preview capture (optional): set `RIGKIT_CAPTURE_PREVIEW=1` before running; PNG lands in `build/bin/data/export/`.
