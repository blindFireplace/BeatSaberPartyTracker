#include "scene_diagnostics.hpp"
#include "main.hpp"

#include "GlobalNamespace/MainMenuViewController.hpp"
#include "beatsaber-hook/shared/utils/hooking.hpp"
#include "beatsaber-hook/shared/utils/typedefs-string.hpp"
#include "UnityEngine/GameObject.hpp"
#include "UnityEngine/Transform.hpp"

#include <algorithm>
#include <cctype>
#include <string>
#include <utility>
#include <vector>

namespace partytracker_runtime::scene_diagnostics {
namespace {

constexpr int kMaxVisitedObjects = 3500;
constexpr int kMaxLoggedObjects = 650;
constexpr int kMaxPathDepth = 14;

std::string ToUtf8(const StringW& value) {
    if (!value) return {};
    return static_cast<std::string>(value);
}

std::string Lower(std::string value) {
    std::transform(value.begin(), value.end(), value.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return value;
}

bool IsInterestingName(const std::string& rawName) {
    const auto name = Lower(rawName);
    static const char* terms[] = {
        "menu", "solo", "song", "level", "player", "hud", "score", "combo",
        "energy", "health", "pause", "result", "canvas", "viewcontroller",
        "flowcoordinator", "environment", "setting", "container", "panel",
        "screen", "table", "content", "header", "text", "title", "button",
        "gameplay", "installer", "multiplier", "counter"
    };

    for (const auto* term : terms) {
        if (name.find(term) != std::string::npos) return true;
    }
    return false;
}

std::string BuildPath(UnityEngine::Transform* transform) {
    std::vector<std::string> parts;
    auto* current = transform;

    while (current && static_cast<int>(parts.size()) < kMaxPathDepth) {
        auto* gameObject = current->get_gameObject();
        if (gameObject) {
            auto name = ToUtf8(gameObject->get_name());
            parts.push_back(name.empty() ? "<unnamed>" : name);
        }
        current = current->get_parent();
    }

    std::string result;
    for (auto it = parts.rbegin(); it != parts.rend(); ++it) {
        if (!result.empty()) result += "/";
        result += *it;
    }
    return result;
}

struct PendingNode {
    UnityEngine::Transform* transform;
    int depth;
};

void ScanTree(UnityEngine::Transform* root, const char* stage) {
    if (!root) {
        getLogger().warn("[SceneDiag][{}] No root transform supplied", stage ? stage : "unknown");
        return;
    }

    std::vector<PendingNode> pending;
    pending.push_back({root, 0});

    int visited = 0;
    int logged = 0;

    while (!pending.empty() && visited < kMaxVisitedObjects) {
        const auto node = pending.back();
        pending.pop_back();

        auto* transform = node.transform;
        if (!transform) continue;

        ++visited;

        auto* gameObject = transform->get_gameObject();
        const std::string name = gameObject ? ToUtf8(gameObject->get_name()) : "<no-gameobject>";
        const bool shouldLog = node.depth <= 1 || IsInterestingName(name);

        if (shouldLog && logged < kMaxLoggedObjects) {
            const auto world = transform->get_position();
            const auto local = transform->get_localPosition();
            getLogger().info(
                "[SceneDiag][{}] depth={} path='{}' world=({:.3f},{:.3f},{:.3f}) local=({:.3f},{:.3f},{:.3f})",
                stage ? stage : "unknown",
                node.depth,
                BuildPath(transform),
                world.x, world.y, world.z,
                local.x, local.y, local.z
            );
            ++logged;
        }

        const int childCount = transform->get_childCount();
        for (int i = childCount - 1; i >= 0; --i) {
            auto* child = transform->GetChild(i);
            if (child) pending.push_back({child, node.depth + 1});
        }
    }

    getLogger().info(
        "[SceneDiag][{}] scan finished: visited={} logged={} limits=({}, {})",
        stage ? stage : "unknown",
        visited,
        logged,
        kMaxVisitedObjects,
        kMaxLoggedObjects
    );
}

MAKE_HOOK_MATCH(
    MainMenuViewController_DidActivate_SceneDiagnostics,
    &GlobalNamespace::MainMenuViewController::DidActivate,
    void,
    GlobalNamespace::MainMenuViewController* self,
    bool firstActivation,
    bool addedToHierarchy,
    bool screenSystemEnabling
) {
    MainMenuViewController_DidActivate_SceneDiagnostics(
        self, firstActivation, addedToHierarchy, screenSystemEnabling
    );

    if (self) {
        ScanFromTransform(self->get_transform(), "menu_did_activate");
    } else {
        getLogger().warn("[SceneDiag][menu_did_activate] MainMenuViewController was null");
    }
}

} // namespace

void ScanFromTransform(UnityEngine::Transform* transform, const char* stage) {
    if (!transform) {
        getLogger().warn("[SceneDiag][{}] Scan skipped: source transform is null",
                         stage ? stage : "unknown");
        return;
    }

    // Move to the topmost parent so the scan includes siblings of the source
    // component as well as its own subtree.
    auto* root = transform;
    int parentSteps = 0;
    while (root->get_parent() && parentSteps < 64) {
        root = root->get_parent();
        ++parentSteps;
    }

    auto* rootObject = root->get_gameObject();
    getLogger().info(
        "[SceneDiag][{}] scan started from '{}' (parentSteps={})",
        stage ? stage : "unknown",
        rootObject ? ToUtf8(rootObject->get_name()) : "<no-gameobject>",
        parentSteps
    );

    ScanTree(root, stage);
}

void InstallHooks() {
    INSTALL_HOOK(getLogger(), MainMenuViewController_DidActivate_SceneDiagnostics);
    getLogger().info("[SceneDiag] Main-menu diagnostic hook installed");
}

} // namespace partytracker_runtime::scene_diagnostics
