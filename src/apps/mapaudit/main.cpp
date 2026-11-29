// openhogs-mapaudit - checks how the maps are built (block 28).
//
// Usage:
//   openhogs-mapaudit [options] [MAP...]
//
// Without maps it checks every map. For each map it writes <out>/<MAP>.md
// (see mapaudit/MapAudit.h for what is checked) and at the end
// <out>/summary.md, and prints the summary.
//
// Options:
//   --config <file>   OpenHogs configuration (default: config/openhogs.ini)
//   --game <folder>   use this game folder directly, without config or packs
//   --out <folder>    where the reports go (default: debug/mapaudit, outside git:
//                     the gallery shows the game's graphics)
//   --gallery         also render five views of each map (from above and from
//                     the four sides, with the level's sky, without fog) as
//                     <out>/<MAP>-<view>.png
//   --size <W>x<H>    size of the gallery's pictures (default 1280x720)

#include "openhogs/apps/GameFiles.h"
#include "openhogs/apps/GlWindow.h"
#include "openhogs/core/PathUtils.h"
#include "openhogs/game/Levels.h"
#include "openhogs/mapaudit/MapAudit.h"
#include "openhogs/render/Camera.h"
#include "openhogs/render/GlObjects.h"
#include "openhogs/render/MapRenderer.h"
#include "openhogs/scene/MapScene.h"
#include "openhogs/scene/SkyDome.h"

// SDL_main.h turns main() into the right entry point on every platform.
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <cmath>
#include <exception>
#include <fstream>
#include <iostream>
#include <optional>
#include <string>
#include <vector>

using namespace openhogs;

namespace {

struct Options {
    std::filesystem::path configPath = "config/openhogs.ini";
    std::optional<std::filesystem::path> gameFolder;
    std::filesystem::path out = "debug/mapaudit";
    std::vector<std::string> maps;
    bool gallery = false;
    int width = 1280;
    int height = 720;
};

void printUsage() {
    std::cout << "OpenHogs map audit\n\n"
                 "Usage: openhogs-mapaudit [options] [MAP...]\n\n"
                 "  --config <file>   configuration file (default: config/openhogs.ini)\n"
                 "  --game <folder>   read this game folder directly (no config, no packs)\n"
                 "  --out <folder>    where the reports go (default: debug/mapaudit)\n"
                 "  --gallery         also save five views of each map as PNG pictures\n"
                 "  --size <W>x<H>    size of the gallery's pictures (default 1280x720)\n\n"
                 "Without maps every map is checked; the reports are <out>/<MAP>.md and <out>/summary.md.\n";
}

std::optional<Options> parseArguments(const std::vector<std::string>& args) {
    Options options;
    for (std::size_t i = 0; i < args.size(); ++i) {
        const std::string& arg = args[i];
        const bool hasValue = i + 1 < args.size();
        if (arg == "--gallery") {
            options.gallery = true;
        } else if (arg == "--config" && hasValue) {
            options.configPath = args[++i];
        } else if (arg == "--game" && hasValue) {
            options.gameFolder = args[++i];
        } else if (arg == "--out" && hasValue) {
            options.out = args[++i];
        } else if (arg == "--size" && hasValue) {
            const std::string& size = args[++i];
            const auto x = size.find('x');
            if (x == std::string::npos) return std::nullopt;
            try {
                options.width = std::stoi(size.substr(0, x));
                options.height = std::stoi(size.substr(x + 1));
            } catch (const std::exception&) {
                return std::nullopt;
            }
        } else if (!arg.empty() && arg[0] == '-') {
            return std::nullopt;
        } else {
            options.maps.push_back(core::toUpper(arg));
        }
    }
    return options;
}

void writeText(const std::filesystem::path& path, const std::string& text) {
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    if (!file) throw std::runtime_error("cannot write " + path.string());
    file << text;
}

// Five fixed views of a map: from high above, then from each side looking
// in, so the same pictures can be compared before and after a change.
struct View {
    const char* name;
    render::Camera camera;
};

std::vector<View> galleryViews(const scene::MapScene& scene) {
    const glm::vec3 low = scene.boundsMin;
    const glm::vec3 high = scene.boundsMax;
    const glm::vec3 centre = (low + high) / 2.0f;
    const float size = std::max(high.x - low.x, high.z - low.z);

    std::vector<View> views;
    View above{"above", {}};
    above.camera.frame(low, high);
    views.push_back(above);
    // From each side: a third of the map out from the middle, well above
    // the highest ground, looking at the middle.
    const struct {
        const char* name;
        glm::vec3 direction;
    } sides[] = {{"north", {0, 0, -1}}, {"east", {1, 0, 0}}, {"south", {0, 0, 1}}, {"west", {-1, 0, 0}}};
    for (const auto& side : sides) {
        View view{side.name, {}};
        view.camera.position = centre + side.direction * (size / 3.0f);
        view.camera.position.y = high.y + 1500.0f;
        const glm::vec3 look = glm::normalize(centre - view.camera.position);
        view.camera.yawDegrees = glm::degrees(std::atan2(look.x, -look.z));
        view.camera.pitchDegrees = glm::degrees(std::asin(look.y));
        views.push_back(view);
    }
    return views;
}

void saveGallery(const core::VirtualFileSystem& vfs, const std::string& map, const Options& options) {
    const auto level = game::findLevel(map);
    const auto scene = scene::loadMapScene(vfs, map, level ? level->grading : scene::PaletteGrading{});
    render::MapRenderer renderer(scene);
    if (level) {
        const auto look = game::skyLook(level->sky);
        try {
            renderer.setSky(scene::loadSkyDome(vfs, look.domePictures));
        } catch (const std::exception& error) {
            std::cerr << "Warning: " << map << ": no sky dome (" << error.what() << ")\n";
        }
        // No fog: from these distances it would hide the map, and the
        // audit is about how it is built.
    }
    render::DrawOptions draw;
    draw.showMarkers = true;  // the hogs' starts are worth seeing in an audit
    for (const auto& view : galleryViews(scene)) {
        render::GlFramebuffer target(options.width, options.height);
        target.bind();
        renderer.draw(view.camera, options.width, options.height, draw);
        const auto image = render::captureFramebuffer(options.width, options.height);
        render::GlFramebuffer::unbind();
        apps::savePng(image, options.out / (map + "-" + view.name + ".png"));
    }
}

int run(Options options) {
    if (!options.gameFolder) options.configPath = apps::findConfig(options.configPath);
    const auto vfs = apps::openGameFiles(options.gameFolder, options.configPath);
    if (options.maps.empty()) options.maps = scene::listMaps(vfs);
    if (options.maps.empty()) throw std::runtime_error("No maps found: is the game folder correct?");
    std::filesystem::create_directories(options.out);

    // The gallery needs an OpenGL context: a hidden window gives one.
    std::optional<apps::GlWindow> window;
    if (options.gallery) window.emplace("OpenHogs map audit", options.width, options.height, true);

    std::vector<mapaudit::MapAudit> audits;
    for (const auto& map : options.maps) {
        try {
            audits.push_back(mapaudit::auditMap(vfs, map));
            writeText(options.out / (map + ".md"), mapaudit::formatAudit(audits.back()));
            if (options.gallery) saveGallery(vfs, map, options);
            std::cout << map << ": " << audits.back().problemCount() << " problems\n";
        } catch (const std::exception& error) {
            std::cerr << "Error: " << map << ": " << error.what() << "\n";
        }
    }
    const std::string summary = mapaudit::formatSummary(audits);
    writeText(options.out / "summary.md", summary);
    std::cout << "\nReports in " << options.out.string() << "\n";
    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
    const std::vector<std::string> args(argv + 1, argv + argc);
    const auto options = parseArguments(args);
    if (!options || (!args.empty() && args[0] == "--help")) {
        printUsage();
        return options ? 0 : 1;
    }
    try {
        return run(*options);
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << "\n";
        return 1;
    }
}
