#include "arcade/game.hpp"

#include <algorithm>
#include <string>

namespace arcade {

Game::Game(GameConfig config) : config_(config), random_(config.seed) {
  if (!config_.isValid()) {
    throw std::invalid_argument(
        "GameConfig no valida: revisa gridWidth, gridHeight, initialLength, foodToWin y la "
        "velocidad base");
  }
  reset();
}

void Game::reset() {
  body_.clear();
  const int headX = config_.gridWidth / 2;
  const int headY = config_.gridHeight / 2;
  body_.reserve(static_cast<std::size_t>(config_.gridWidth) *
                static_cast<std::size_t>(config_.gridHeight));
  for (int index = 0; index < config_.initialLength; ++index) {
    body_.push_back({headX - index, headY});
  }

  direction_ = Direction::Right;
  pendingDirections_.clear();
  score_ = 0;
  foodEaten_ = 0;
  ticks_ = 0;
  state_ = GameState::Ready;
  random_.reseed(config_.seed);
  spawnFood();
}

bool Game::start() {
  if (state_ != GameState::Ready) {
    return false;
  }
  state_ = GameState::Running;
  return true;
}

void Game::pause() {
  if (state_ == GameState::Running) {
    state_ = GameState::Paused;
  }
}

void Game::resume() {
  if (state_ == GameState::Paused) {
    state_ = GameState::Running;
  }
}

void Game::togglePause() {
  if (state_ == GameState::Running) {
    pause();
  } else if (state_ == GameState::Paused) {
    resume();
  }
}

bool Game::requestDirection(Direction direction) {
  if (state_ != GameState::Running) {
    return false;
  }
  if (pendingDirections_.size() >= 2) {
    return false;
  }

  // Se compara con el ultimo giro aceptado (o con la direccion actual si no
  // hay giros en cola). No se acepta repetir el mismo sentido ni darse la
  // vuelta 180 grados, porque la cabeza chocaria contra su propio cuello.
  // Antes no se revisaba nada, aunque el comentario de game.hpp lo prometia.
  const Direction last = pendingDirections_.empty() ? direction_ : pendingDirections_.back();
  if (direction == last || isOpposite(direction, last)) {
    return false;
  }

  pendingDirections_.push_back(direction);
  return true;
}

void Game::step() {
  if (state_ != GameState::Running) {
    return;
  }

  ++ticks_;
  if (!pendingDirections_.empty()) {
    direction_ = pendingDirections_.front();
    pendingDirections_.pop_front();
  }

  const Point delta = offsetOf(direction_);
  const Point next{head().x + delta.x, head().y + delta.y};
  const bool growing = (next == food_);

  if (!isInside(next) || collidesWithBody(next, growing)) {
    finish(GameState::GameOver);
    return;
  }

  body_.insert(body_.begin(), next);
  if (!growing) {
    body_.pop_back();
    return;
  }

  ++foodEaten_;
  // El puntaje depende solo de cuantas comidas lleva (10 por comida).
  // Antes se usaba el largo de la serpiente, que ya empieza en 3.
  score_ = foodEaten_ * config_.pointsPerFood;

  // Se gana al llegar a la meta de la configuracion (foodToWin).
  // Antes estaba fijo en 50 y la partida no terminaba cuando debia.
  if (foodEaten_ >= config_.foodToWin) {
    finish(GameState::Victory);
    return;
  }
  spawnFood();
}

int Game::ticksPerSecond() const noexcept {
  const int accelerated = config_.baseTicksPerSecond + (level() - 1) * 2;
  return std::min(accelerated, config_.maxTicksPerSecond);
}

bool Game::placeFood(Point cell) noexcept {
  if (!isInside(cell) || isOccupied(cell)) {
    return false;
  }
  food_ = cell;
  return true;
}

bool Game::isInside(Point point) const noexcept {
  // Las celdas validas van de 0 a ancho-1 y de 0 a alto-1. Con <= la
  // serpiente podia salir una celda por la derecha y por abajo.
  return point.x >= 0 && point.y >= 0 && point.x < config_.gridWidth &&
         point.y < config_.gridHeight;
}

bool Game::isOccupied(Point point) const noexcept {
  return std::find(body_.begin(), body_.end(), point) != body_.end();
}

bool Game::collidesWithBody(Point next, bool growing) const noexcept {
  // Si la serpiente no esta comiendo, la cola se mueve en este mismo tick,
  // asi que esa ultima celda queda libre y no cuenta como choque.
  // Si esta comiendo, la cola no se mueve y todo el cuerpo cuenta.
  // Antes se ignoraban siempre las dos ultimas celdas, aunque estuviera comiendo.
  const std::size_t checked = growing ? body_.size() : body_.size() - 1;
  for (std::size_t index = 0; index < checked; ++index) {
    if (body_[index] == next) {
      return true;
    }
  }
  return false;
}

void Game::spawnFood() {
  // La comida solo puede caer en una celda libre. Antes se elegia una
  // celda al azar sin revisar si la serpiente ya estaba ahi.
  std::vector<Point> freeCells;
  for (int y = 0; y < config_.gridHeight; ++y) {
    for (int x = 0; x < config_.gridWidth; ++x) {
      const Point cell{x, y};
      if (!isOccupied(cell)) {
        freeCells.push_back(cell);
      }
    }
  }

  // Tablero lleno: no hay donde poner comida, se deja donde estaba.
  if (freeCells.empty()) {
    return;
  }

  // Se usa el mismo generador con semilla, asi la partida se puede repetir.
  const int index = random_.nextInt(static_cast<int>(freeCells.size()));
  food_ = freeCells[static_cast<std::size_t>(index)];
}

void Game::finish(GameState result) {
  state_ = result;
  updateHighScore();
}

void Game::updateHighScore() {
  if (score_ > highScore_) {
    highScore_ = score_;
  }
}

} // namespace arcade
