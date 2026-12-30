#pragma once

#include "editor_resource_validation.hpp"
#include "thandor/access_routes.hpp"
#include "thandor/map_document.hpp"

#include <string>
#include <variant>

namespace editor {

struct FactionSlotValidation {
    uint32_t active{};
    uint32_t human_assignable{};
    uint32_t default_player{};
    uint32_t authored_default{};
    uint32_t other_legacy_human_slots{};
    bool invalid_counts{};
    bool default_is_last{};

    bool has_error() const noexcept {
        return invalid_counts || (authored_default != 0U && authored_default != default_player);
    }

    bool has_warning() const noexcept {
        return default_is_last || other_legacy_human_slots != 0U;
    }
};

inline FactionSlotValidation validate_faction_slots(thandor::PlayerAiConfiguration config,
                                                   uint32_t default_player, uint32_t authored_default) {
    FactionSlotValidation result;
    result.active = config.active_factions;
    result.human_assignable = config.human_assignable_factions;
    result.default_player = default_player;
    result.authored_default = authored_default;
    result.invalid_counts = result.active == 0U || result.active > 7U ||
        result.human_assignable == 0U || result.human_assignable > result.active;
    if (!result.invalid_counts) {
        result.default_is_last = result.active > 1U && default_player == result.active;
        for (uint32_t faction = 1; faction <= result.human_assignable; ++faction)
            if (faction != default_player) result.other_legacy_human_slots |= 1U << faction;
    }
    return result;
}

struct FactoryExitIssue {
    std::size_t placement_index;
    uint32_t army_asset_id;
    uint32_t faction;
    std::optional<thandor::FogPreviewCell> cell;
    thandor::FactoryExitStatus status;
};

struct MapValidationReport {
    ResourceDepositFlagValidation resources;
    FactionSlotValidation factions;
    std::size_t factory_count{};
    std::vector<FactoryExitIssue> factories;

    bool has_errors() const noexcept {
        return !resources.issues.empty() || factions.has_error() || !factories.empty();
    }
};

inline MapValidationReport validate_map(const thandor::AssetCatalog& catalog, const thandor::MapDocument& map) {
    MapValidationReport report;
    const auto placements = map.level().placements();
    report.resources = validate_resource_deposit_flags(map.field(), placements);
    report.factions = validate_faction_slots(map.player_ai_configuration(),
        map.default_human_faction(), map.authored_default_human_faction());
    const auto routes = thandor::plan_map_access_routes(catalog, map, {.factory_exits_only = true});
    report.factory_count = routes.factory_count;
    for (const auto& check : routes.map_factory_exits) {
        if (check.status == thandor::FactoryExitStatus::Clear) continue;
        const auto& placement = placements[check.placement_index];
        report.factories.push_back({check.placement_index, placement.army_asset_id, placement.faction_index,
            thandor::retail_fog_world_to_cell(map.field(), placement.world_y_q12, placement.world_x_q12),
            check.status});
    }
    return report;
}

using ValidationMapSource = std::variant<std::monostate, std::size_t, std::filesystem::path>;

struct ValidationPlacementTarget {
    std::size_t placement_index;
    uint32_t army_asset_id;
    std::optional<thandor::FogPreviewCell> cell;
    std::optional<uint32_t> faction;
};

enum class FactionValidationControl { ActiveCount, DefaultPlayer, LegacySlots };
struct FactionValidationTarget {
    FactionValidationControl control;
    uint32_t faction;
};

using ValidationFocus = std::variant<std::monostate, ValidationPlacementTarget, FactionValidationTarget>;

struct ValidationNavigation {
    ValidationMapSource source;
    ValidationFocus focus;
};

inline std::optional<std::size_t> resolve_validation_placement(const thandor::FieldGrid& field,
    std::span<const thandor::LevelPlacement> placements, const ValidationPlacementTarget& target) {
    const auto matches = [&](const thandor::LevelPlacement& placement) {
        if (placement.army_asset_id != target.army_asset_id ||
            (target.faction && placement.faction_index != *target.faction)) return false;
        if (!target.cell) return true;
        const auto cell = thandor::retail_fog_world_to_cell(field, placement.world_y_q12, placement.world_x_q12);
        return cell && cell->x == target.cell->x && cell->y == target.cell->y;
    };
    if (target.placement_index < placements.size() && matches(placements[target.placement_index]))
        return target.placement_index;
    if (!target.cell) return std::nullopt;
    std::optional<std::size_t> match;
    for (std::size_t i = 0; i < placements.size(); ++i) {
        if (!matches(placements[i])) continue;
        if (match) return std::nullopt;
        match = i;
    }
    return match;
}

struct MapValidationEntry {
    std::string label;
    ValidationMapSource source;
    MapValidationReport report;
    std::string load_error;
};

enum class MapValidationFilter { Errors, Resources, FactionErrors, Factories, Unreadable, FactionWarnings };

inline bool matches_map_validation(const MapValidationEntry& entry, MapValidationFilter filter) {
    if (!entry.load_error.empty())
        return filter == MapValidationFilter::Errors || filter == MapValidationFilter::Unreadable;
    const auto& report = entry.report;
    switch (filter) {
    case MapValidationFilter::Errors: return report.has_errors();
    case MapValidationFilter::Resources: return !report.resources.issues.empty();
    case MapValidationFilter::FactionErrors: return report.factions.has_error();
    case MapValidationFilter::Factories: return !report.factories.empty();
    case MapValidationFilter::Unreadable: return false;
    case MapValidationFilter::FactionWarnings: return report.factions.has_warning();
    }
    return false;
}

struct MapValidationScan {
    std::vector<MapValidationEntry> maps;
    bool cancelled{};
};

} // namespace editor
