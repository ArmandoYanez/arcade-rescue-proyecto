# Investigación: Sanitizers (AddressSanitizer y UndefinedBehaviorSanitizer)

Responsable: Armando Yáñez · Equipo: Armando, Nicho y Mia

## 1. ¿Qué es y qué problema resuelve?

Los sanitizers son herramientas que vienen dentro de GCC y Clang. Se activan con una
opción al compilar (`-fsanitize=...`) y agregan revisiones extra al programa mientras corre.

- **AddressSanitizer (ASan)** avisa cuando el programa toca memoria que no debe: leer
  fuera de un `std::vector`, usar memoria que ya se liberó o dejar memoria sin liberar.
- **UndefinedBehaviorSanitizer (UBSan)** avisa de "comportamiento indefinido": cosas que
  C++ no define qué pasa, como desbordar un `int` o restarle a un `size_t` y obtener un
  número gigante.

El problema que resuelven: estos errores muchas veces **no truenan** en tu máquina. El
programa "funciona" por suerte y falla en otra computadora o en otro momento. Eso encaja
con el reporte de QA: "compila a veces", "nadie lo pudo reproducir dos veces seguidas".
Con los sanitizers el error truena siempre, en el momento y con el archivo y la línea.

## 2. ¿Por qué la elegimos frente a otras alternativas?

- **Ya estaba medio preparada en el proyecto:** el `CMakeLists.txt` heredado traía la
  opción `ARCADE_RESCUE_SANITIZERS`, pero nadie la usaba.
- **Encaja con el tipo de bugs del juego:** el código trabaja con índices de un tablero
  (`x`, `y`, `body_[index]`, `body_.size() - 2`). Un índice mal calculado es justo lo que
  ASan y UBSan detectan.
- **No cuesta nada instalar:** vienen con GCC, que ya está en el runner de Ubuntu.
- **Alternativas que descartamos:**
  - *Valgrind:* detecta parecido a ASan, pero es mucho más lento (10 a 50 veces) y no
    revisa comportamiento indefinido.
  - *clang-tidy:* revisa el código sin ejecutarlo. Sirve, pero no ve lo que pasa cuando el
    programa ya está corriendo con datos reales.
  - *Cobertura (gcovr):* dice qué líneas se ejecutaron, no si tienen errores.

## 3. ¿Cómo se integra en nuestro pipeline o repositorio?

Con un workflow propio: `.github/workflows/sanitizers.yml`. Corre en cada pull request y en
cada push a `main`, separado del CI principal (`ci.yaml`) para no mezclar
responsabilidades.

Pasos del job:

1. Configura CMake con `-DARCADE_RESCUE_SANITIZERS=ON`, en modo `Debug` y sin raylib (solo
   nos interesa revisar la lógica del juego, no la ventana).
2. Compila.
3. Corre las pruebas unitarias (`ctest`) con los sanitizers activos.
4. Juega 5 partidas en modo `--headless` con semillas distintas (1, 7, 42, 99 y 2026).

Si ASan o UBSan encuentran algo, el programa se detiene y el job sale en rojo.

## 4. ¿Qué configuración mínima necesitó?

- **En `CMakeLists.txt`:** la opción ya existía. Le agregamos `-fno-sanitize-recover=all`.
  Sin eso, UBSan solo imprime un aviso y deja seguir el programa, así que el job saldría
  verde aunque hubiera un error.
- **En el workflow:** dos variables de entorno para que se detenga al primer error y muestre
  dónde pasó:
  ```yaml
  ASAN_OPTIONS: halt_on_error=1:detect_leaks=1
  UBSAN_OPTIONS: halt_on_error=1:print_stacktrace=1
  ```
- **Solo Linux:** en Windows (MSVC) la opción no aplica, por eso el job corre en
  `ubuntu-latest`.

## 5. ¿Qué evidencia demuestra que funciona? (URL, run, captura)

- Workflow versionado: `.github/workflows/sanitizers.yml`
- Pull request donde se agregó: [PR #13](https://github.com/ArmandoYanez/arcade-rescue-proyecto/pull/13)
- Run en verde en `main` con los sanitizers activos (ctest + 5 partidas headless):
  [run 46785721368](https://github.com/ArmandoYanez/arcade-rescue-proyecto/actions/runs/46785721368)
- Run del mismo workflow **antes** de mergear los arreglos del juego: compilaba y las pruebas
  pasaban sin errores de memoria, pero las partidas fallaban por el bug del marcador
  (`INVARIANT VIOLATION: la puntuacion no coincide con las comidas`):
  [run 46569954461](https://github.com/ArmandoYanez/arcade-rescue-proyecto/actions/runs/46569954461)
- En el log del paso **Configure** se ve que la opción está activa, y en **Build** aparecen
  las banderas `-fsanitize=address,undefined`.

## 6. ¿Qué limitaciones, costos o riesgos tiene?

- **Más lento:** el programa con ASan corre unas 2 veces más lento y usa más memoria. Por
  eso es un job aparte y no reemplaza al build normal.
- **Solo encuentra errores en el código que se ejecuta.** Si ninguna prueba ni partida
  pasa por una línea, esa línea no se revisa. Por eso jugamos varias semillas.
- **No funciona igual en Windows:** MSVC tiene su propio ASan, pero la opción del proyecto
  es solo para GCC/Clang. Lo dejamos en Linux.
- **No encuentra errores de lógica.** Un puntaje mal calculado no es un error de memoria.
  Esos los atrapan las pruebas unitarias y las revisiones del modo headless.

## 7. ¿Qué aprendimos y qué haríamos distinto?

- Que un programa que "funciona" no significa que esté bien: puede estar tocando memoria
  que no debe y tener suerte.
- Que vale la pena revisar las opciones que ya trae un proyecto heredado antes de agregar
  herramientas nuevas. Esta ya estaba en el `CMakeLists.txt`.
- Que UBSan, por defecto, no hace fallar el programa. Sin `-fno-sanitize-recover` el job
  habría salido verde aunque encontrara algo, y nos habríamos confiado.
- **Qué haríamos distinto:** activarlo desde el primer día del rescate, antes de corregir
  los bugs, para ver si alguno de los síntomas de QA era también un error de memoria.
