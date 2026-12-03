# The enemy, explained simply

Imagine the map is a board game. The player is looking at the board through a
camera, and the enemy is a picture standing on one square. The `M` in a `.cub`
map tells the game which square to use.

## 1. Putting an enemy on the map

Write `M` on a floor square in the map:

```text
111111
1N0M01
111111
```

`N` is the player facing north, and `M` is the enemy. The map must have exactly
one player and can have zero or one enemy. The map checker accepts `M` as an
open square when checking that the map is enclosed by walls.

When the game starts, it looks for `M`, saves the middle of that square as the
enemy's position, and changes the map character from `M` to `0`. This is
important: the wall-finding code should see floor there, not mistake the letter
`M` for a wall.

If there is no `M`, the enemy stays inactive and its pictures are not loaded.

## 2. Loading and animating the pictures

The enemy is made from seven XPM pictures in `textures_xpm/Enemy/`. At startup,
the game loads them into memory. The first picture is shown first.

The enemy does not walk around or chase the player. It stays on its map square,
but its picture changes to make it look animated:

1. The game measures how much time passed since the previous frame.
2. Every `0.12` seconds, it moves to the next picture.
3. After picture seven, it starts again at picture one.

This update happens before each new scene is drawn. If a frame took unusually
long, the animation clock is skipped so it does not try to catch up in one big
jump.

## 3. Turning the map position into a picture on screen

For each screen frame, the game first draws the floor, ceiling, and walls. It
then works out where the enemy should appear from the player's current
position and viewing direction.

The game uses a simple camera trick:

- An enemy in front of the camera can be drawn; one behind the camera is
  skipped.
- The enemy's distance controls its size: close looks large, far looks small.
- Its picture keeps its original width-to-height shape.
- Its horizontal position depends on whether it is to the left or right of the
  camera's view.
- The picture is clipped at the screen edges so drawing stays inside the
  window.

In the code, this calculation is called a **projection**. It does not move the
enemy; it only decides where and how large to draw its picture.

## 4. Making walls hide the enemy

While drawing the walls, the raycaster remembers the nearest wall distance for
each screen column in a depth buffer (called `zbuffer`).

When the enemy is drawn, the game compares its distance with that wall distance
for each column:

- If the wall is closer, that part of the enemy is hidden.
- If the enemy is closer, that part can be drawn in front of the wall.

Some pixels in the XPM pictures are transparent. Those pixels are skipped, so
the wall or floor behind the enemy remains visible through the empty parts of
the picture.

## 5. Darkening with distance

The enemy and floor use the same distance fog as the wall textures. For the
floor, the game estimates how far away each screen row is; rows near the
horizon are far away and get darker, while nearby floor stays bright. This
works for both a floor texture and a plain floor color.

Up close, colors stay bright. Starting at distance `2`, they gradually get
darker. At distance `14` and beyond, they keep about `2%` of their original
brightness. The change is smooth rather than an abrupt switch.

This is distance-based darkening, not a full shadow system: the enemy does not
cast a shadow onto the floor or walls.

The minimap does not draw a separate enemy marker either; it shows the map and
the player.

## 6. The main pieces of code

- [`src/utils/utils_map_bonus.c`](src/utils/utils_map_bonus.c) accepts `M` and
  checks that there is no more than one enemy marker.
- [`src/validation/validation_parse_bonus.c`](src/validation/validation_parse_bonus.c)
  treats the enemy square as open when checking map enclosure.
- [`src/engine/enemy_bonus.c`](src/engine/enemy_bonus.c) finds the enemy,
  loads its pictures, advances the animation, projects it onto the screen,
  hides it behind walls, and draws it.
- [`src/engine/render_bonus.c`](src/engine/render_bonus.c) updates the enemy
  animation on each game-loop frame.
- [`src/engine/raycasting_bonus.c`](src/engine/raycasting_bonus.c) records wall
  distances, then draws the enemy over the scene.
- [`src/engine/texture_bonus.c`](src/engine/texture_bonus.c) contains the
  shared distance-darkening calculation.
- [`config_bonus.h`](config_bonus.h) sets the number of pictures, animation
  timing, and fog distances.
- [`cubo_bonus.h`](cubo_bonus.h) stores the enemy position, pictures, and
  animation state.
- [`src/destroy/destroyer_bonus.c`](src/destroy/destroyer_bonus.c) frees the
  loaded enemy pictures when the game closes.

The pictures have many colors, so MiniLibX also uses a fast color lookup while
loading them: [`minilibx-linux/mlx_xpm.c`](minilibx-linux/mlx_xpm.c).
