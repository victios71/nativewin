# nativewin 1.0

Ventanas **nativas X11** para aplicaciones Whale/Sea de escritorio.

No sustituye a Wave (web) ni a Whale3D (escenas 3D rasterizadas). Sirve para
herramientas de escritorio: paneles, demos, herramientas locales.

## Requisitos

- Linux con X11 (`DISPLAY` activo)
- Binario `nwin` (incluido en `native/nwin`, compilar con `make -C native`)
- Ejecutar con permisos de shell: `sea exec ... --trust` o `--allow-exec`

## API Whale

```whale
use "nativewin";

fn main() i64 {
  var win: ptr = nwin_open("Hola", 640, 400);
  nwin_fill(win, 30, 30, 40);
  nwin_rect(win, 40, 40, 200, 120, 80, 160, 255);
  var i: i64 = 0;
  while (i < 200) {
    var ev: ptr = nwin_pump(win, 16);
    if (nwin_event_is_close(ev) == 1) { i = 9999; }
    i = i + 1;
  }
  nwin_close(win);
  return 0;
}
```

| Función | Descripción |
|---------|-------------|
| `nwin_open(title,w,h)` | Crea ventana; devuelve id |
| `nwin_fill(win,r,g,b)` | Rellena fondo |
| `nwin_rect(win,x,y,w,h,r,g,b)` | Rectángulo RGB |
| `nwin_title(win, title)` | Cambia título |
| `nwin_pump(win, ms)` | Eventos (KEY/BTN/CLOSE/MOVE) |
| `nwin_close(win)` | Cierra |
| `nwin_event_is_*` | Helpers de eventos |

## Compilar nwin

```bash
cc -O2 -o native/nwin native/nwin.c -lX11
```

## Diseño

Whale no tiene FFI genérico a `.so`. El patrón de la comunidad Sea para nativo
pesado es **binario compañero** (como `w3d` en Whale3D). `nwin` es ese
compañero para el escritorio 2D/X11.

## Licencia

MIT · victios71
