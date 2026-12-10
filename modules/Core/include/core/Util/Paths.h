#ifndef PATHS_H
#define PATHS_H

#include <filesystem>
#include <string>

namespace Paths
{
    // Directory that contains the application's assets (gates/, fonts/), resolved once:
    //   1. $DIGIKROM_ASSETS_DIR
    //   2. <executable dir>/assets                  (build tree, Windows install)
    //   3. <executable dir>/../share/digikrom/assets (Linux / macOS install prefix)
    //   4. <executable dir>/../Resources/assets      (macOS app bundle)
    //   5. the source tree's assets/                 (development fallback)
    const std::filesystem::path& assetsDir();

    // Full path of a file below the assets directory, e.g. asset("gates/filled_gates/and.png").
    std::string asset(const std::string& relativePath);
}  // namespace Paths

#endif  // PATHS_H
