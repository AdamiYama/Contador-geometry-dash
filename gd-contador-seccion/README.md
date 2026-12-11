# Contador de Sección (OBS): mod para Geometry Dash

Mod de **Geode** que detecta en tiempo real cuándo pasas un % de un nivel (por ejemplo, el 62%) y suma +1.
Un overlay para OBS muestra el contador con animación, tus intentos, tu mejor % y una barra de progreso en vivo.

Requiere: **Geometry Dash 2.2091 + Geode 6.1.0** (PC/Windows).

---

## 1. Compilar el mod (sin instalar nada, con GitHub)

1. Crea un repositorio nuevo en GitHub y sube **todo** el contenido de esta carpeta (incluida `.github/`).
2. Ve a la pestaña **Actions**. La compilación empieza sola (o dale a *Run workflow*).
3. Al terminar (unos 5–10 min), entra a la ejecución y descarga **Build Output**.
4. Dentro viene `edugamr.contador-seccion.geode`.

> ¿Prefieres compilar en tu PC? Instala el Geode SDK y la CLI (https://docs.geode-sdk.org), y luego:
> `geode build` en esta carpeta.

## 2. Instalar en Geometry Dash

Copia el `.geode` a la carpeta `geode/mods` dentro de la carpeta de GD
(Steam → clic derecho en GD → Administrar → Ver archivos locales). Abre el juego.

## 3. Configurar el mod

En GD: botón de Geode → **Contador de Sección (OBS)** → engrane de configuración:

| Opción | Para qué sirve |
|---|---|
| Porcentaje objetivo | El % que quieres contar (ej. 62). Acepta decimales. |
| ID del nivel | 0 = cuenta en cualquier nivel. Si pones el ID, solo en ese. |
| Contar con Start Pos / checkpoints | Apágalo si solo quieres contar runs desde 0%. |
| Contar en modo práctica | Apagado por defecto. |
| Texto del overlay | Título del overlay. `{target}` = el porcentaje. |
| Formato de contador.txt | Para usar una fuente de Texto simple en OBS. |
| Aviso dentro del juego | Notificación en GD con cada +1. |
| Tecla para reiniciar | **Ctrl+Shift+R** por defecto. |
| Botones | *Abrir carpeta del overlay* y *Reiniciar contador*. |

El contador se guarda **por nivel y por porcentaje**: si cambias de 62% a 80%, verás el conteo del 80%,
y si vuelves al 62% sigue donde lo dejaste. Se conserva al cerrar el juego.

## 4. Agregar el overlay a OBS

1. En la configuración del mod, pulsa **Abrir carpeta del overlay**. Ahí están `overlay.html`, `contador.json` y `contador.txt`.
   (Normalmente: `%LOCALAPPDATA%\GeometryDash\geode\mods\edugamr.contador-seccion\`)
2. En OBS: **Fuentes → + → Navegador**.
3. Marca **Archivo local** y selecciona `overlay.html` de esa carpeta.
4. Tamaño recomendado: **420 × 200**. El fondo es transparente.

**Opciones en la URL:** si quieres usarlas, desmarca "Archivo local" y pega la ruta como URL, por ejemplo:
`file:///C:/Users/TU_USUARIO/AppData/Local/GeometryDash/geode/mods/edugamr.contador-seccion/overlay.html?accent=ff3b6b&scale=1.3`

| Parámetro | Efecto |
|---|---|
| `bar=0` | Oculta la barra de progreso |
| `stats=0` | Oculta Hoy / Intentos / Mejor |
| `level=0` | Oculta el nombre del nivel |
| `accent=ff3b6b` | Cambia el color principal |
| `scale=1.5` | Lo hace más grande |
| `demo=1` | Datos falsos animados, para acomodarlo sin abrir el juego |

> ⚠️ Con una URL `file:///`, algunas versiones de OBS bloquean la lectura del JSON. Si el overlay dice
> "Esperando a Geometry Dash…", regresa a **Archivo local** (sin parámetros) o edita los valores
> directamente en `overlay.html`.

### Alternativa simple (sin overlay HTML)
**Fuentes → + → Texto (GDI+)** → marca **Leer desde archivo** → elige `contador.txt`.

## Cómo cuenta

- Cada intento cuenta **una sola vez**, en el momento en que tu porcentaje cruza el objetivo.
- Si el intento empezó **después** del objetivo (Start Pos o checkpoint más adelante), no cuenta.
- Si completas el nivel, también cuenta (útil con objetivo 100%).
- Los niveles de plataforma se ignoran porque no tienen porcentaje.
- "Hoy" e "Intentos" se reinician al cambiar de nivel o al reiniciar el juego. El total no.

## Personalizar el diseño

Edita `overlay.html` en la carpeta del mod; el mod **no lo sobrescribe**. Si lo borras, se vuelve a crear con el diseño original.
Si cambias `overlay/overlay.html` del proyecto, ejecuta `python tools/embed_overlay.py` antes de compilar.
