# Vertex

A 2D game engine written in C++17 and OpenGL 3.3, plus **Glade**, a small
top-down RPG built on it to prove the engine works.

CSCI 49900 capstone, Hunter College, Fall 2026.

## Building

Dependencies are git submodules, so the clone has to be recursive:

```sh
git clone --recursive https://github.com/Vn0m/vertex.git
cd vertex
cmake -B build
cmake --build build --parallel
./bin/glade
```

Already cloned without `--recursive`:

```sh
git submodule update --init --recursive
```

Builds on macOS, Linux and Windows. CI builds all three, runs the tests, and
rejects code that fails `clang-format`.

## Playing Glade

| Key | Action |
|-----|--------|
| WASD | Move (4-way, last pressed direction wins) |
| Left Shift | Run |
| Space | Sword |
| F | Fireball |
| F3 | Toggle debug overlay |
| F5 | Spawn 100 more enemies (stress test) |
| F6 | Switch collision broad phase between grid and brute force |
| Enter or click | Respawn on the game over screen |

On a Mac keyboard, hold `fn` for the F keys.

The debug overlay shows FPS and frame time, draw calls, live entities,
collision pair checks per frame, and the player's tile.

## Engine features

- **ECS**: sparse-set component storage with versioned entity handles, so a
  stale handle to a destroyed entity is detected instead of reading reused data
- **Renderer**: batched sprite renderer, one draw call per texture run, with
  camera culling and depth-based sprite ordering (things lower on screen draw
  in front)
- **Camera**: orthographic, zoom, clamped to the map, smooth frame-rate
  independent follow
- **Sprite sheets and animation**: frame lookup by column and row, timed
  animation driven by an ECS system
- **Text and UI**: bitmap font rendering and a screen-space UI pass
- **Tilemaps**: multi-layer CSV maps with a collision layer, validated on load
- **Physics and collision**: AABB collision with layer masks and triggers,
  knockback, wall sliding, and three interchangeable broad phases (brute force,
  uniform grid, quadtree)
- **Particles**: fixed-size pool, no allocation per frame, additive blending
- **Audio**: miniaudio wrapper for sounds, music loops and rate-limited effects
- **Assets**: load-once asset store shared by name

## Layout

```
vertex/   the engine, built as a static library
  include/vertex/   public headers, the only part glade can see
  src/              implementation
  tests/            unit tests (ctest)
  bench/            benchmarks
glade/    the game executable and its assets
vendor/   third-party dependencies (GLFW, GLM, stb, glad, miniaudio)
```

The dependency only goes one way: glade uses vertex, vertex never includes
anything from glade. GLFW and OpenGL are private to the engine, so game code
cannot call them directly.

## Tests

```sh
ctest --test-dir build --output-on-failure
```

## Benchmarks

Frame time to draw N sprites with one texture. Unbatched issues one draw call per
sprite, batched issues one draw call per frame.

| Sprites | Unbatched median | Batched median | Unbatched p95 | Batched p95 |
|--------:|-----------------:|---------------:|--------------:|------------:|
| 100 | 0.51 ms | 0.61 ms | 1.45 ms | 3.68 ms |
| 1,000 | 1.68 ms | 0.54 ms | 3.52 ms | 1.57 ms |
| 5,000 | 7.86 ms | 0.57 ms | 9.56 ms | 1.49 ms |
| 10,000 | 16.62 ms | 0.65 ms | 17.32 ms | 1.47 ms |

Culling skips sprites outside the camera. Sprites are spread over a world 2x wider
and 2x taller than the screen, so about a quarter are visible.

| Sprites | Drawn | Unculled median | Culled median | Unculled p95 | Culled p95 |
|--------:|------:|----------------:|--------------:|-------------:|-----------:|
| 10,000 | 2,596 | 0.69 ms | 0.58 ms | 3.01 ms | 3.33 ms |
| 50,000 | 12,826 | 3.98 ms | 1.34 ms | 5.91 ms | 3.03 ms |

Apple M3, Release build, vsync off. 60 warmup frames discarded, then median and
p95 of the next 500.

```sh
cmake -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --parallel
./bin/vertex_SpriteBench 10000
./bin/vertex_SpriteBench 50000 2
./bin/vertex_CollisionBench grid 5000
```

`vertex_CollisionBench` takes `brute`, `grid` or `quad` and a body count, and
reports frame time and pair checks per frame.

## Credits

Glade's art (characters, monsters, tileset, particles, UI, font) is from the
[Ninja Adventure asset pack](https://pixel-boy.itch.io/ninja-adventure-asset-pack)
by Pixel-boy and AAA, released under CC0.

## License

See [LICENSE](LICENSE).
