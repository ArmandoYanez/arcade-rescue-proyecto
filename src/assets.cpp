#include "arcade/assets.hpp"

#include <cstddef>
#include <cstdlib>
#include <filesystem>
#include <system_error>
#include <vector>

#if defined(_WIN32)
#include <windows.h>
#elif defined(__APPLE__)
#include <mach-o/dyld.h>
#else
#include <unistd.h>
#endif

namespace arcade {
namespace {

namespace fs = std::filesystem;

bool isRegularFile(const fs::path& path) {
  std::error_code error;
  return fs::is_regular_file(path, error);
}

// Lee una variable de entorno. En Windows se usa _dupenv_s porque
// std::getenv genera un aviso del compilador (C4996).
std::string readEnvironment(const char* name) {
#if defined(_MSC_VER)
  char* value = nullptr;
  std::size_t length = 0;
  if (_dupenv_s(&value, &length, name) != 0 || value == nullptr) {
    return {};
  }
  std::string result(value);
  std::free(value);
  return result;
#else
  const char* value = std::getenv(name);
  return value != nullptr ? std::string(value) : std::string{};
#endif
}

} // namespace

std::string executableDirectory() {
#if defined(_WIN32)
  std::vector<char> buffer(MAX_PATH);
  DWORD length = GetModuleFileNameA(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
  if (length == 0 || length >= buffer.size()) {
    return {};
  }
  return fs::path(std::string(buffer.data(), length)).parent_path().string();
#elif defined(__APPLE__)
  std::uint32_t size = 0;
  _NSGetExecutablePath(nullptr, &size);
  std::vector<char> buffer(size + 1, '\0');
  if (_NSGetExecutablePath(buffer.data(), &size) != 0) {
    return {};
  }
  std::error_code error;
  const fs::path canonical = fs::weakly_canonical(fs::path(buffer.data()), error);
  return error ? std::string{} : canonical.parent_path().string();
#else
  std::vector<char> buffer(1024);
  const ssize_t length = readlink("/proc/self/exe", buffer.data(), buffer.size() - 1);
  if (length <= 0) {
    return {};
  }
  return fs::path(std::string(buffer.data(), static_cast<std::size_t>(length)))
      .parent_path()
      .string();
#endif
}

std::string findAsset(const std::string& relativePath, const std::string& explicitDirectory) {
  if (relativePath.empty()) {
    return {};
  }

  // Antes solo se buscaba en "assets/" desde la carpeta donde se abria la
  // terminal, por eso la fuente no cargaba al ejecutar desde build/.
  // Ahora se sigue el orden que promete assets.hpp: se prueba cada carpeta
  // y se usa la primera donde exista el archivo.
  std::vector<fs::path> folders;

  // 1. Carpeta indicada con --assets
  if (!explicitDirectory.empty()) {
    folders.emplace_back(explicitDirectory);
  }

  // 2. Variable de entorno ARCADE_RESCUE_ASSETS
  const std::string fromEnvironment = readEnvironment("ARCADE_RESCUE_ASSETS");
  if (!fromEnvironment.empty()) {
    folders.emplace_back(fromEnvironment);
  }

  // 3. Rutas relativas a la carpeta actual (repo, build/ o build/Release/)
  folders.emplace_back("assets");
  folders.emplace_back("../assets");
  folders.emplace_back("../../assets");

  // 4 y 5. Junto al ejecutable y en la carpeta de instalacion (cmake --install)
  const std::string exeFolder = executableDirectory();
  if (!exeFolder.empty()) {
    folders.push_back(fs::path(exeFolder) / "assets");
    folders.push_back(fs::path(exeFolder) / ".." / "share" / "arcade-rescue" / "assets");
  }

  for (const fs::path& folder : folders) {
    const fs::path candidate = folder / relativePath;
    if (isRegularFile(candidate)) {
      return candidate.string();
    }
  }
  return {};
}

} // namespace arcade
