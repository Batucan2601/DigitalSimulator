#include <core/Util/Paths.h>
#include <core/ClassLogger.h>

#include <cstdlib>
#include <raylib.h>
#include <vector>

namespace Paths
{
    namespace
    {
        std::filesystem::path resolveAssetsDir()
        {
            ClassLogger logger("Paths");
            std::vector<std::filesystem::path> candidates;

            if (const char* env = std::getenv("DIGIKROM_ASSETS_DIR"); env && *env)
            {
                candidates.emplace_back(env);
            }
            const std::filesystem::path exeDir = GetApplicationDirectory();
            candidates.push_back(exeDir / "assets");
            candidates.push_back(exeDir / ".." / "share" / "digikrom" / "assets");
            candidates.push_back(exeDir / ".." / "Resources" / "assets");
#ifdef DIGIKROM_SOURCE_ASSETS_DIR
            candidates.emplace_back(DIGIKROM_SOURCE_ASSETS_DIR);
#endif

            for (const auto& candidate : candidates)
            {
                std::error_code ec;
                if (std::filesystem::is_directory(candidate / "gates", ec))
                {
                    auto resolved = std::filesystem::weakly_canonical(candidate, ec);
                    if (ec)
                    {
                        resolved = candidate;
                    }
                    logger.info("Using assets from " + resolved.string());
                    return resolved;
                }
            }
            logger.error("Assets directory not found; set DIGIKROM_ASSETS_DIR. Gates will not be drawn.");
            return exeDir / "assets";
        }
    }  // namespace

    const std::filesystem::path& assetsDir()
    {
        static const std::filesystem::path dir = resolveAssetsDir();
        return dir;
    }

    std::string asset(const std::string& relativePath)
    {
        return (assetsDir() / relativePath).string();
    }
}  // namespace Paths
