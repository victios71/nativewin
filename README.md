# nativewin 2.0

Ventanas **SDL2** para Whale, API inspirada en **Love2D**.

## Modelo

```
Whale  --FIFO-->  nwin serve (SDL2 daemon persistente)
```

Un proceso SDL mantiene la ventana; Whale envía comandos por `/tmp/nwin.in`
y lee respuestas en `/tmp/nwin.out`.

## Requisitos

- Linux + `libSDL2`
- `sea exec ... --trust` (shell)
- `DISPLAY` o driver SDL válido

## Compilar el daemon

```bash
cc -O2 -o native/nwin native/nwin.c $(pkg-config --cflags --libs sdl2)
# si el FS es noexec: cp native/nwin /tmp/nwin && chmod 755 /tmp/nwin
```

## API (Love2D-style)

```whale
nwin_start();
love_window_set_mode("Hola", 640, 400);
love_graphics_clear(30, 30, 40);
love_graphics_set_color(80, 160, 255);
love_graphics_rectangle(40, 40, 200, 120);
love_graphics_circle(320, 200, 40);
love_graphics_present();

var i: i64 = 0;
while (i < 300) {
  var ev: ptr = love_event_pump(16);
  if (love_event_is_quit(ev) == 1) { i = 9999; }
  i = i + 1;
}
love_quit();
```

| Función | Love2D ≈ |
|---------|----------|
| `love_window_set_mode` | `love.window.setMode` |
| `love_graphics_clear` | `love.graphics.clear` |
| `love_graphics_set_color` | `love.graphics.setColor` |
| `love_graphics_rectangle` | `rectangle("fill",…)` |
| `love_graphics_circle` | `circle("fill",…)` |
| `love_graphics_line` | `line` |
| `love_graphics_present` | fin de frame |
| `love_event_pump` | `love.event.pump` + poll |
| `love_keyboard_is_down` | `love.keyboard.isDown` |
| `love_mouse_get` | posición + botones |
| `love_quit` | salir |

## Eventos (`PUMP`)

Líneas: `KEYDOWN`, `KEYUP`, `BTNDOWN`, `BTNUP`, `MOVE`, `QUIT`, terminador `END`.

## Licencia

MIT · victios71
