# ARCADE RESCUE

Snake retro en C++17 con raylib. Lo heredamos roto y lo rescatamos: ahora compila,
tiene pruebas y un pipeline que lo revisa y lo publica solo.

## Introducción

Para este proyecto se buscó dividir el trabajo de forma equitativa, para que cada
integrante tuviera sus propias responsabilidades y tareas independientes, sin tener
que esperar a los demás.

Como al principio no sabíamos bien por dónde empezar, nos apoyamos en una IA, en
este caso Claude, para armar un plan y dividir el trabajo. Con esa guía separamos
el proyecto en tres partes, una para cada uno:

- **Armando Yáñez:** configuró el repositorio al inicio y arregló el código para que
  compilara y funcionara bien.
- **Nicho:** hizo las pruebas y el CI, que revisa solo que el código no se rompa.
- **Mia:** se encargó de la entrega: la versión 1.0.0 del juego y el README.

De esta forma se realizó el proyecto completo: primero se dejó el código
funcionando, después se aseguró que se mantuviera funcionando con las pruebas y el
CI, y al final se preparó la entrega.

## Documentación del equipo

| Integrante | Documentación |
|---|---|
| Armando Yáñez | [Bitácora de Armando](https://docs.google.com/document/d/1g8-CML0YzbDGHfxoHg5MQXcidDsojbGS3Z0eK0teSTY/edit?usp=sharing) |
| Nicho | [QA, pruebas y CI](https://github.com/ArmandoYanez/arcade-rescue-proyecto/blob/docs/qa-ci/docs/qa-ci.md) |
| Mia | [Documentación de Mia (Notion)](https://app.notion.com/p/Documentaci-n-de-Trabajo-realizado-ad2ff9d6f2b0826bb59401b0ef0f0412?source=copy_link) |

Investigación (Sanitizers): [docs/investigacion.md](docs/investigacion.md)

## Enlaces

- Página del juego: https://armandoyanez.github.io/arcade-rescue-proyecto/
- Descargas: [Releases](https://github.com/ArmandoYanez/arcade-rescue-proyecto/releases/latest)

## Cómo compilarlo

Necesitas CMake 3.20 o más nuevo, un compilador con C++17 y Git.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release
```

Controles: **flechas/WASD** mover, **Espacio** iniciar, **P** pausa, **R** reiniciar,
**Esc** salir.

---

Licencia MIT. Fuente *Press Start 2P* bajo SIL Open Font License 1.1
(`assets/fonts/OFL.txt`).
