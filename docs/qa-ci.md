# Documentación de QA, Pruebas Unitarias y CI/CD — Arcade Rescue

## 1. Resumen de la implementación

Se implementó una suite de pruebas unitarias sobre el núcleo del juego (`arcade::Game`, C++17) y un pipeline de Integración Continua (CI) en GitHub Actions para validar formato, compilación multiplataforma, pruebas automatizadas, pruebas de humo (*smoke tests*) y generación de artefactos descargables.

---

## 2. Suite de pruebas unitarias (`tests/test_game.cpp`)

Además de las 2 pruebas base en `tests/test_smoke.cpp` (`default_config_is_valid` y `game_starts_in_ready_state`), se agregaron 5 pruebas unitarias enfocadas en los defectos críticos detectados en el juego (total: **7 pruebas ejecutadas mediante CTest**):

| Prueba | Comportamiento validado | Defecto que detecta |
| :--- | :--- | :--- |
| `score_equals_food_eaten_times_points` | Verifica que el puntaje sea exactamente `foodEaten * pointsPerFood` tras consumir comida. | Error en el cálculo acumulado de puntuación. |
| `victory_when_food_to_win_reached` | Comprueba que la partida cambie a `GameState::Victory` al alcanzar `foodToWin`. | Falta de transición al estado de victoria. |
| `food_never_spawns_on_snake` | Evalúa 200 semillas distintas para asegurar que la comida nunca aparezca sobre el cuerpo de la serpiente. | Colisión al generar comida en celdas ocupadas. |
| `hitting_right_wall_is_game_over` | Avanza la serpiente hasta cruzar el borde derecho y valida la transición a `GameState::GameOver`. | Fallo en detección de colisión con bordes del tablero. |
| `reverse_direction_is_ignored` | Valida que un giro de 180° (`Right` hacia `Left`) sea rechazado y mantenga la trayectoria válida. | Permiso indebido de giro en reversa instantáneo. |

---

## 3. Pipeline de Integración Continua (`.github/workflows/ci.yml`)

El workflow se ejecuta automáticamente en cada `push` y `pull_request` hacia `main` y está compuesto por los siguientes trabajos:

* **Format & Lint:** verifica el estilo de código con `clang-format` en `src/`, `include/` y `tests/`.
* **Build & Test (Matrix multiplataforma):** compila en modo `Release` bajo C++17 con CMake, ejecuta `ctest --test-dir build -C Release --output-on-failure`, corre un *smoke test* headless (`--headless --ticks 300 --seed 7`) y empaqueta los ejecutables como artefactos:
  * `ubuntu-latest` — genera el artefacto `arcade-rescue-linux`.
  * `windows-latest` — genera el artefacto `arcade-rescue-windows`.
* **Sanitizers:** ejecuta validaciones de memoria y comportamiento indefinido (`ASan + UBSan (ubuntu-latest)`).

---

## 4. Protección de rama en `main`

Se configuró una regla de protección sobre la rama `main` con los siguientes requisitos obligatorios para permitir cualquier *merge*:

* **Pull Request obligatorio** con al menos **1 aprobación** de revisión (*Approve*).
* **4 status checks obligatorios en verde:**
  1. `Format & Lint`
  2. `Build & Test (ubuntu-latest)`
  3. `Build & Test (windows-latest)`
  4. `ASan + UBSan (ubuntu-latest)`

---

## 5. Evidencias de validación (Rojo -> Verde)

1. **Run rojo (PR #1 `test/game-tests` contra código con bugs):**
   - Resultado: `2/7 pruebas correctas, 36 comprobaciones fallidas` (las 5 pruebas nuevas atraparon los 5 defectos en `src/game.cpp`).
   - Evidencia: [Ver run rojo en GitHub Actions](https://github.com/ArmandoYanez/arcade-rescue-proyecto/actions/runs/46781880195/job/143121882147?pr=1)
2. **Run verde tras correcciones (PR #1 actualizado con los fixes #5–#13 de `main`):**
   - Resultado: `7/7 pruebas correctas` y `Format & Lint` en verde.
   - Evidencia: [Ver run verde del PR #1 en GitHub Actions](https://github.com/ArmandoYanez/arcade-rescue-proyecto/actions/runs/46807928458/job/143210530149)
3. **Run final en `main` (Linux + Windows + Artefactos):**
   - Resultado: todos los checks en verde y artefactos `arcade-rescue-linux` y `arcade-rescue-windows` disponibles para descarga.
   - Evidencia: [Ver run final en main](https://github.com/ArmandoYanez/arcade-rescue-proyecto/actions/runs/46809432593)


## Disclaimer:
Se empleo la ayuda y soporte de la IA Gemini 4 Neon, para la realización de mi parte del trabajo
