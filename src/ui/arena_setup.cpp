#include "ui/arena_setup.h"

#include <algorithm>
#include <array>
#include <utility>

#include "engine/pc_text.h"

namespace nf::ui {
namespace {

using solo_arena::kArenaScenario;
using solo_arena::kCaptureTheFlagScenario;
using solo_arena::kTeamArenaScenario;
using solo_arena::kTopAgentScenario;
using solo_arena::kUplinkScenario;
using solo_arena::kIndustrialEspionageScenario;
using solo_arena::kUplinkScoreLimit;
using solo_arena::kHillScoreLimit;
using solo_arena::is_hill_scenario;
using solo_arena::Team;
using solo_arena::team_name;
constexpr int kVisibleRows = 8;
constexpr float kRowHeight = 66.0f;
constexpr float kRowsTop = 202.0f;
constexpr float kValueWidth = 204.0f;
constexpr float kArrowWidth = 54.0f;
constexpr float kWeaponRowsTop = 347.0f;
constexpr float kWeaponRowHeight = 98.0f;
constexpr std::array<PcText, kPickupSlotsPerSet> kWeaponSlotLabels{
    PcText::ArenaStartingSlot, PcText::ArenaCommonSlot, PcText::ArenaStandardSlot,
    PcText::ArenaSpecialistSlot, PcText::ArenaSignatureSlot};

Rect weapon_set_arrow(const Tokens& tokens, int direction) {
    const float center = (tokens.space.left_x + tokens.space.desc_x1) * 0.5f;
    const float x = center + float(direction) * 350.0f;
    return {x - 36.0f, 173.0f, x + 36.0f, 245.0f};
}

Rect confirm_weapon_set(const Tokens& tokens) {
    const float right = tokens.space.desc_x1;
    return {right - 320.0f, 939.0f, right, 1007.0f};
}
constexpr std::array kSpeedLabels{PcText::ArenaVerySlow, PcText::ArenaSlow, PcText::ArenaNormal,
                                  PcText::ArenaFast, PcText::ArenaVeryFast};
constexpr std::array kAggressionLabels{PcText::ArenaPassive, PcText::ArenaCautious, PcText::ArenaNormal,
                                       PcText::ArenaAggressive, PcText::ArenaRelentless};
constexpr std::array kAccuracyLabels{PcText::ArenaPoorAim, PcText::ArenaFairAim, PcText::ArenaAverageAim,
                                     PcText::ArenaGoodAim, PcText::ArenaExpertAim};
constexpr std::array<PcText, size_t(solo_arena::BotPersonality::Count)> kPersonalityLabels{
    PcText::ArenaCollector, PcText::ArenaGuardian, PcText::ArenaTeamPlayer, PcText::ArenaJudge, PcText::ArenaBerserker,
    PcText::ArenaGreedy, PcText::ArenaVengeful, PcText::ArenaAssassin};
constexpr std::array kHealth{50, 75, 100, 125, 150};
// The console offers 1–10 in single steps, then increments of five.
constexpr std::array kMatchLimits{1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 15, 20, 25, 30, 35, 40,
                                  45, 50, 55, 60, 65, 70, 75, 80, 85, 90, 95, 100, 105, 110, 115, 120};
constexpr std::array kDurations{0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 15, 20, 25, 30, 35, 40, 45, 50, 55, 60};
constexpr std::array<PcText, solo_arena::kMiniVehicleModeCount> kMiniVehicleLabels{
    PcText::Off, PcText::ArenaTanks, PcText::ArenaHelicopters, PcText::ArenaRandomVehicles};

std::wstring text(PcText label) { return widen(PcText_Utf8(label, PcText_Language())); }
std::wstring toggle(bool on) { return text(on ? PcText::On : PcText::Off); }

template <size_t N>
int next_value(const std::array<int, N>& values, int current, int direction) {
    const int index = int(std::lower_bound(values.begin(), values.end(), current) - values.begin());
    return values[std::clamp(index + direction, 0, int(N) - 1)];
}

PcText title(ArenaSetup::Page page) {
    using Page = ArenaSetup::Page;
    switch (page) {
        case Page::Players: return PcText::ArenaPlayers;
        case Page::Map: return PcText::ArenaHeading;
        case Page::Scenario: return PcText::ArenaScenario;
        case Page::Team: return PcText::ArenaChooseTeam;
        case Page::Character: return PcText::ArenaCharacter;
        case Page::Handicap: return PcText::ArenaHandicap;
        case Page::Options: return PcText::ArenaOptions;
        case Page::Bots: return PcText::ArenaBots;
        case Page::BotCharacter: return PcText::ArenaBotCharacter;
        case Page::BotSettings: return PcText::ArenaBotSettings;
        case Page::Rules: return PcText::ArenaRules;
        case Page::PlayerMods: return PcText::ArenaPlayerMods;
        case Page::WeaponSets: return PcText::ArenaWeaponSet;
        case Page::Environment: return PcText::ArenaEnvironment;
    }
    return PcText::ArenaMultiplayer;
}

}  // namespace

void ArenaSetup::open(std::vector<Entry> maps, std::vector<Entry> scenarios, std::vector<Entry> characters,
                      std::vector<Entry> weapon_sets, RespawnChoices respawn_choices, solo_arena::Launch resume,
                      std::vector<WeaponSet> weapon_details) {
    maps_ = std::move(maps);
    scenarios_ = std::move(scenarios);
    characters_ = std::move(characters);
    weapon_sets_ = std::move(weapon_sets);
    weapon_details_ = std::move(weapon_details);
    preview_weapon_set_ = 0;
    respawn_choices_ = std::move(respawn_choices);
    history_.clear();
    setup_ = {};
    page_ = Page::Players;
    focus_ = first_ = bot_slot_ = 0;
    nav_.reset();
    if (scenarios_.empty()) scenarios_.push_back({kArenaScenario, L"Arena", {}});
    if (characters_.empty()) characters_.push_back({0, L"Bond", {}, 0, solo_arena::kBondSkin});
    open_ = !maps_.empty();
    if (!open_ || resume.level == 0) return;

    const auto map = std::find_if(maps_.begin(), maps_.end(), [&](const Entry& e) { return e.id == resume.level; });
    const auto scenario = std::find_if(scenarios_.begin(), scenarios_.end(), [&](const Entry& e) {
        return e.id == resume.rules.scenario;
    });
    if (map == maps_.end() || scenario == scenarios_.end()) return;
    setup_ = resume;
    setup_.rules.weapon_set = std::clamp(resume.rules.weapon_set, 0, std::max(0, int(weapon_sets_.size()) - 1));
    go(Page::Map, int(map - maps_.begin()));
    go(Page::Scenario, int(scenario - scenarios_.begin()));
    if (resume.rules.team_game()) go(Page::Team, resume.rules.player_team == Team::MI6 ? 0 : 1);
    go(Page::Character);
    go(Page::Handicap, 1);
    go(Page::Options);
}

std::vector<ArenaSetup::Row> ArenaSetup::rows() const {
    using enum Action;
    const auto& rules = setup_.rules;
    const bool ravine = setup_.level == solo_arena::kRavine;
    const std::wstring later = text(PcText::ComingSoon);
    const auto choices = [&](const std::vector<Entry>& entries, Action action, uint32_t allowed) {
        std::vector<Row> list;
        for (const Entry& entry : entries) {
            const bool needs_bots = action == Scenario &&
                                    (entry.id == kTeamArenaScenario || entry.id == kCaptureTheFlagScenario ||
                                     entry.id == kTopAgentScenario || entry.id == kUplinkScenario ||
                                     entry.id == kIndustrialEspionageScenario ||
                                     is_hill_scenario(entry.id));
            const bool enabled = needs_bots ? !ravine :
                                 action == Map || (action == BotCharacter ? entry.skin != 0 : entry.id == allowed);
            list.push_back({entry.title, enabled ? action : Locked,
                            enabled ? L"" : (needs_bots ? text(PcText::ArenaUnavailable) : later),
                            needs_bots && ravine ? text(PcText::ArenaNoBots) : entry.description, entry.image, entry.id});
        }
        return list;
    };
    switch (page_) {
        case Page::Players: {
            std::vector<Row> list{{L"1 " + text(PcText::ArenaPlayer), Next}};
            for (int i = 2; i <= 4; ++i) {
                list.push_back({std::to_wstring(i) + L" " + text(PcText::ArenaLocalPlayers), Locked, later});
            }
            return list;
        }
        case Page::Map:
            return choices(maps_, Map, 0);
        case Page::Scenario:
            return choices(scenarios_, Scenario, kArenaScenario);
        case Page::Team:
            return {{widen(team_name(Team::MI6)), PlayerTeam, {}, {}, 0, uint32_t(Team::MI6)},
                    {widen(team_name(Team::Phoenix)), PlayerTeam, {}, {}, 0, uint32_t(Team::Phoenix)}};
        case Page::Character:
            return choices(characters_, Character, 0);
        case Page::BotCharacter:
            return choices(characters_, BotCharacter, 0);
        case Page::Handicap: {
            const int bonus = rules.player_health - 100;
            const std::wstring value = (bonus > 0 ? L"+" : L"") + std::to_wstring(bonus);
            return {{text(PcText::ArenaHandicap), PlayerHealth, value, text(PcText::ArenaHandicapHelp)},
                    {text(PcText::ArenaContinue), Next}};
        }
        case Page::Options: {
            const int count = rules.bot_count();
            const auto bot_count = std::to_wstring(count) + L" / " + std::to_wstring(solo_arena::kMaxBots);
            const bool waiting_for_opponent = rules.team_game() ? !rules.has_opposing_bot() :
                                              (rules.hill_game() || rules.top_agent()) && count == 0;
            const PcText missing_opponent = rules.team_game() ? PcText::ArenaNeedsOpponent : PcText::ArenaNeedsBot;
            const PcText launch = ravine || (!rules.team_game() && count == 0) ? PcText::ArenaExplore : PcText::ArenaStart;
            return {{text(launch), waiting_for_opponent ? Locked : Start,
                     waiting_for_opponent ? text(PcText::ArenaUnavailable) : L"",
                     waiting_for_opponent ? text(missing_opponent) : L""},
                    {text(PcText::ArenaBots), ravine ? Locked : Bots, ravine ? L"" : bot_count,
                     ravine ? text(PcText::ArenaNoBots) : L""},
                    {text(PcText::ArenaRules), ravine ? Locked : Rules,
                     ravine ? L"" : text(rules.top_agent() ? PcText::ArenaLives : PcText::ArenaScoreLimit) +
                                     L"  " + std::to_wstring(rules.top_agent() ? rules.lives : rules.score_limit)},
                    {text(PcText::ArenaPlayerMods), PlayerMods},
                    {text(PcText::ArenaEnvironment), Environment}};
        }
        case Page::Bots: {
            std::vector<Row> list;
            for (uint32_t i = 0; i < rules.bots.size(); ++i) {
                const auto& bot = rules.bots[i];
                const Entry& character = bot_character(bot);
                const auto team = rules.team_game() ? widen(team_name(rules.team_of(int(i) + solo_arena::kFirstBot))) : L"";
                list.push_back({L"Bot " + std::to_wstring(i + 1), BotSlot, bot.enabled ? character.title : toggle(false),
                                team, character.image, i});
            }
            return list;
        }
        case Page::BotSettings: {
            const auto& bot = rules.bots[bot_slot_];
            std::vector<Row> list{{text(PcText::ArenaPlaying), BotEnabled, toggle(bot.enabled)},
                    {text(PcText::ArenaHealth), BotHealth, std::to_wstring(bot.health)},
                    {text(PcText::ArenaMoveSpeed), BotMoveSpeed, text(kSpeedLabels[bot.move_speed])},
                    {text(PcText::ArenaPersonality), BotPersonality, text(kPersonalityLabels[size_t(bot.personality)])},
                    {text(PcText::ArenaAggression), BotAggression, text(kAggressionLabels[bot.aggression])},
                    {text(PcText::ArenaAccuracy), BotAccuracy, text(kAccuracyLabels[bot.accuracy])},
                    {text(PcText::ArenaReaction), BotReaction, std::to_wstring(bot.reaction) + L"%"},
                    {text(PcText::ArenaRecovery), BotRecovery, std::to_wstring(bot.recovery) + L"%"}};
            if (rules.team_game()) {
                const Team team = rules.team_of(bot_slot_ + solo_arena::kFirstBot);
                list.insert(list.begin() + 1, {text(PcText::ArenaBotTeam), BotTeam, widen(team_name(team))});
            }
            return list;
        }
        case Page::Rules: {
            const Row duration{text(PcText::ArenaDuration), Duration,
                               rules.duration_minutes == 0 ? text(PcText::ArenaUnlimited) :
                                   std::to_wstring(rules.duration_minutes) + L" " + text(PcText::ArenaMinutes),
                               text(PcText::ArenaDurationHelp)};
            if (rules.top_agent()) {
                return {{text(PcText::ArenaLives), Lives, std::to_wstring(rules.lives), text(PcText::ArenaLivesHelp)}, duration};
            }
            const PcText help = rules.hill_game() ? PcText::ArenaHillRule :
                                rules.uplink_game() ? PcText::ArenaUplinkRule :
                                rules.espionage_game() ? PcText::ArenaEspionageRule :
                                rules.capture_the_flag() ? PcText::ArenaCaptureRule : PcText::ArenaFinishRule;
            return {{text(PcText::ArenaScoreLimit), ScoreLimit, std::to_wstring(rules.score_limit), text(help)}, duration};
        }
        case Page::PlayerMods: {
            Row weapon_set{text(PcText::ArenaWeaponSet), Locked, later};
            if (!weapon_sets_.empty()) {
                const Entry& set = weapon_sets_[rules.weapon_set];
                const bool browse = weapon_sets_.size() == weapon_details_.size();
                weapon_set = {text(PcText::ArenaWeaponSet), browse ? BrowseWeaponSets : Action::WeaponSet,
                              set.title, browse ? text(PcText::ArenaWeaponPreviewHelp) : set.description};
            }
            const PcText friendly_fire_help = rules.capture_the_flag() ? PcText::ArenaCaptureFriendlyFireHelp
                                                                       : PcText::ArenaFriendlyFireHelp;
            return {{text(PcText::ArenaFriendlyFire), rules.team_game() ? FriendlyFire : Locked,
                     rules.team_game() ? toggle(rules.friendly_fire) : later,
                     rules.team_game() ? text(friendly_fire_help) : L""}, std::move(weapon_set),
                    {text(PcText::ArenaProfessional), Professional, toggle(rules.professional), text(PcText::ArenaProfessionalHelp)},
                    {text(PcText::ArenaLocationDamage), LocationDamage, toggle(rules.location_damage), text(PcText::ArenaLocationHelp)}};
        }
        case Page::WeaponSets:
            return {};
        case Page::Environment: {
            const Entry& choice = respawn_choices_[int(rules.spawn_mode)];
            return {{text(PcText::ArenaRespawn), Respawn, choice.title, choice.description},
                    {text(PcText::ArenaFixedGuns), FixedGuns, toggle(rules.fixed_gun_emplacements),
                     text(PcText::ArenaFixedGunsHelp)},
                    {text(PcText::ArenaExplosiveScenery), ExplosiveScenery, toggle(rules.explosive_scenery),
                     text(PcText::ArenaExplosiveSceneryHelp)},
                    {text(PcText::ArenaGrapple), Grapple, toggle(rules.grapple), text(PcText::ArenaGrappleHelp)},
                    {text(PcText::ArenaMiniVehicles), MiniVehicles, text(kMiniVehicleLabels[int(rules.mini_vehicles)]),
                     text(PcText::ArenaMiniVehiclesHelp)}};
        }
    }
    return {};
}

void ArenaSetup::align_scroll() {
    first_ = std::clamp(first_, std::max(0, focus_ - kVisibleRows + 1), focus_);
}

void ArenaSetup::go(Page page, int focus) {
    history_.push_back({page_, focus_});
    page_ = page;
    focus_ = focus;
    first_ = 0;
    align_scroll();
    nav_.reset();
}

void ArenaSetup::back() {
    if (history_.empty()) {
        close();
        return;
    }
    page_ = history_.back().page;
    focus_ = history_.back().focus;
    first_ = 0;
    align_scroll();
    history_.pop_back();
    nav_.reset();
}

solo_arena::Launch ArenaSetup::choose(const Row& row) {
    using enum Action;
    switch (row.action) {
        case Locked: break;
        case Next: go(page_ == Page::Players ? Page::Map : Page::Options); break;
        case Map: {
            setup_.level = row.id;
            const auto entry = std::find_if(scenarios_.begin(), scenarios_.end(), [](const Entry& e) { return e.id == kArenaScenario; });
            go(Page::Scenario, entry != scenarios_.end() ? int(entry - scenarios_.begin()) : 0);
            break;
        }
        case Scenario: {
            const auto score_limit = [](uint32_t scenario) {
                if (scenario == kUplinkScenario) return kUplinkScoreLimit;
                return is_hill_scenario(scenario) ? kHillScoreLimit : solo_arena::kScoreLimit;
            };
            if (score_limit(setup_.rules.scenario) != score_limit(row.id)) {
                setup_.rules.score_limit = score_limit(row.id);
            }
            setup_.rules.scenario = row.id;
            if (setup_.rules.team_game()) {
                go(Page::Team, setup_.rules.player_team == Team::MI6 ? 0 : 1);
            } else {
                go(Page::Character);
            }
            break;
        }
        case PlayerTeam:
            setup_.rules.player_team = Team(row.id);
            go(Page::Character);
            break;
        case Character: go(Page::Handicap); break;
        case Bots: go(Page::Bots); break;
        case BotSlot:
            bot_slot_ = int(row.id);
            go(Page::BotCharacter, int(&bot_character(setup_.rules.bots[bot_slot_]) - characters_.data()));
            break;
        case BotCharacter: {
            const auto character = std::find_if(characters_.begin(), characters_.end(),
                                                [&](const Entry& entry) { return entry.id == row.id; });
            if (character != characters_.end()) {
                auto& bot = setup_.rules.bots[bot_slot_];
                bot.skin = character->skin;
                bot.name_label = character->name_label;
                go(Page::BotSettings);
            }
            break;
        }
        case Rules: go(Page::Rules); break;
        case PlayerMods: go(Page::PlayerMods); break;
        case BrowseWeaponSets:
            preview_weapon_set_ = setup_.rules.weapon_set;
            go(Page::WeaponSets);
            break;
        case Environment: go(Page::Environment); break;
        case Start: close(); return setup_;
        default: adjust(row.action, 1); break;
    }
    return {};
}

bool ArenaSetup::adjustable(Action action) { return action >= Action::PlayerHealth; }

void ArenaSetup::adjust(Action action, int direction) {
    auto& rules = setup_.rules;
    auto& bot = rules.bots[bot_slot_];
    switch (action) {
        case Action::PlayerHealth: rules.player_health = next_value(kHealth, rules.player_health, direction); break;
        case Action::BotHealth: bot.health = next_value(kHealth, bot.health, direction); break;
        case Action::BotMoveSpeed: bot.move_speed = std::clamp(bot.move_speed + direction, 0, 4); break;
        case Action::BotAggression: bot.aggression = std::clamp(bot.aggression + direction, 0, 4); break;
        case Action::BotAccuracy: bot.accuracy = std::clamp(bot.accuracy + direction, 0, 4); break;
        case Action::BotReaction: bot.reaction = std::clamp(bot.reaction + direction * 25, 25, 200); break;
        case Action::BotRecovery: bot.recovery = std::clamp(bot.recovery + direction * 25, 25, 200); break;
        case Action::BotPersonality: {
            const int count = int(kPersonalityLabels.size());
            bot.personality = solo_arena::BotPersonality((int(bot.personality) + direction + count) % count);
            break;
        }
        case Action::ScoreLimit: rules.score_limit = next_value(kMatchLimits, rules.score_limit, direction); break;
        case Action::Duration: rules.duration_minutes = next_value(kDurations, rules.duration_minutes, direction); break;
        case Action::Lives: rules.lives = next_value(kMatchLimits, rules.lives, direction); break;
        case Action::BotEnabled: bot.enabled = !bot.enabled; break;
        case Action::BotTeam: bot.teammate = !bot.teammate; break;
        case Action::FriendlyFire: rules.friendly_fire = !rules.friendly_fire; break;
        case Action::Professional: rules.professional = !rules.professional; break;
        case Action::FixedGuns: rules.fixed_gun_emplacements = !rules.fixed_gun_emplacements; break;
        case Action::ExplosiveScenery: rules.explosive_scenery = !rules.explosive_scenery; break;
        case Action::MiniVehicles: {
            const int count = solo_arena::kMiniVehicleModeCount;
            rules.mini_vehicles = solo_arena::MiniVehicles((int(rules.mini_vehicles) + direction + count) % count);
            break;
        }
        case Action::Grapple: rules.grapple = !rules.grapple; break;
        case Action::LocationDamage: rules.location_damage = !rules.location_damage; break;
        case Action::WeaponSet: {
            const int count = int(weapon_sets_.size());
            rules.weapon_set = (rules.weapon_set + direction + count) % count;
            break;
        }
        case Action::Respawn: {
            const int count = solo_arena::kSpawnModeCount;
            rules.spawn_mode = solo_arena::SpawnMode((int(rules.spawn_mode) + direction + count) % count);
            break;
        }
        default: break;
    }
}

Rect ArenaSetup::row_rect(const Tokens& tokens, int index) const {
    const float y = kRowsTop + float(index - first_) * kRowHeight;
    return {tokens.space.mid_x0, y, tokens.space.desc_x1, y + kRowHeight - 3.0f};
}

Rect ArenaSetup::back_rect(const Tokens& tokens) const {
    return {tokens.space.left_x, 945.0f, tokens.space.left_x + 230.0f, 1001.0f};
}

Rect ArenaSetup::image_rect(const Tokens& tokens) const {
    const float x = tokens.space.left_x;
    return {x, 385.0f, x + 310.0f, 595.0f};
}

solo_arena::Launch ArenaSetup::frame(float dt, const UiInput& in, const Canvas& canvas, const Tokens& tokens) {
    if (!open_) return {};
    nav_.read(in, canvas, dt, tokens, true);
    const bool click = nav_.pressed && nav_.inside;
    if (nav_.fire(Nav::Back) || nav_.back || (click && back_rect(tokens).contains(nav_.mx, nav_.my))) {
        back();
        return {};
    }
    if (page_ == Page::WeaponSets) {
        const int count = int(weapon_sets_.size());
        if (nav_.fire(Nav::Left) || (click && weapon_set_arrow(tokens, -1).contains(nav_.mx, nav_.my))) {
            preview_weapon_set_ = (preview_weapon_set_ + count - 1) % count;
        }
        if (nav_.fire(Nav::Right) || (click && weapon_set_arrow(tokens, 1).contains(nav_.mx, nav_.my))) {
            preview_weapon_set_ = (preview_weapon_set_ + 1) % count;
        }
        if (nav_.fire(Nav::Select) || (click && confirm_weapon_set(tokens).contains(nav_.mx, nav_.my))) {
            setup_.rules.weapon_set = preview_weapon_set_;
            back();
        }
        return {};
    }
    const auto list = rows();
    if (list.empty()) return {};
    if (nav_.fire(Nav::Up) || nav_.wheel > 0.0f) focus_ = std::max(0, focus_ - 1);
    if (nav_.fire(Nav::Down) || nav_.wheel < 0.0f) focus_ = std::min(int(list.size()) - 1, focus_ + 1);
    align_scroll();
    if (nav_.inside && (nav_.moved || click)) {
        for (int i = first_; i < std::min(int(list.size()), first_ + kVisibleRows); ++i) {
            if (!row_rect(tokens, i).contains(nav_.mx, nav_.my)) continue;
            focus_ = i;
            if (click) {
                const float value_left = row_rect(tokens, i).x1 - kValueWidth - kArrowWidth;
                if (adjustable(list[i].action) && nav_.mx >= value_left - kArrowWidth) {
                    adjust(list[i].action, nav_.mx < value_left ? -1 : 1);
                    return {};
                }
                return choose(list[i]);
            }
            break;
        }
    }
    if (nav_.fire(Nav::Left)) adjust(list[focus_].action, -1);
    if (nav_.fire(Nav::Right)) adjust(list[focus_].action, 1);
    return nav_.fire(Nav::Select) ? choose(list[focus_]) : solo_arena::Launch{};
}

const ArenaSetup::Entry& ArenaSetup::bot_character(const solo_arena::BotSettings& settings) const {
    const auto entry = std::find_if(characters_.begin(), characters_.end(),
                                    [&](const Entry& character) { return character.skin == settings.skin; });
    return entry != characters_.end() ? *entry : characters_.front();
}

const ArenaSetup::Entry* ArenaSetup::selected_map() const {
    const auto entry = std::find_if(maps_.begin(), maps_.end(), [&](const Entry& e) { return e.id == setup_.level; });
    return entry != maps_.end() ? &*entry : nullptr;
}

void ArenaSetup::images(ImageList& images, const Frame& frame) const {
    if (page_ == Page::WeaponSets) {
        const auto& weapons = weapon_details_[preview_weapon_set_];
        const float x = frame.tk.space.left_x + 272.0f;
        for (int slot = 0; slot < kPickupSlotsPerSet; ++slot) {
            if (weapons[slot].image == 0) continue;
            const float y = kWeaponRowsTop + float(slot) * kWeaponRowHeight + kWeaponRowHeight * 0.5f;
            ImageCmd image{};
            image.hash = weapons[slot].image;
            image.port = true;
            image.r = {x, y - 46.0f, x + 92.0f, y + 46.0f};
            image.uv = {0.1f, 0.1f, 0.9f, 0.9f};
            images.push_back(image);
        }
        return;
    }
    const auto list = rows();
    if (focus_ >= int(list.size()) || list[focus_].image == 0) return;
    ImageCmd image{};
    image.hash = list[focus_].image;
    image.r = image_rect(frame.tk);
    image.whole = true;
    image.alpha = 0.97f;
    images.push_back(image);
}

void ArenaSetup::draw_weapon_sets(DrawList& dl, const Frame& f) const {
    const auto& tk = f.tk;
    const float left = tk.space.left_x;
    const float right = tk.space.desc_x1;
    const float name_x = left + 390.0f;
    const float count_x = right - 260.0f;
    const auto& preset = weapon_sets_[preview_weapon_set_];
    const auto& weapons = weapon_details_[preview_weapon_set_];
    const Entry* map = selected_map();
    const auto hovered = [&](const Rect& button) { return nav_.inside && button.contains(nav_.mx, nav_.my); };
    dl.text({left, 83.0f, right, 128.0f}, text(PcText::ArenaWeaponSet), tk.type.header, tk.color.accent);
    if (map != nullptr) {
        dl.text({left, 83.0f, right, 128.0f}, map->title, tk.type.header, tk.color.text_2, Align::Right);
    }
    const Rect previous = weapon_set_arrow(tk, -1);
    const Rect next = weapon_set_arrow(tk, 1);
    const Rect set_title{previous.x1 + 10.0f, previous.y0, next.x0 - 10.0f, next.y1};
    dl.text(set_title, preset.title, fit_style(f, preset.title, tk.type.page_title, set_title.w(), 28.0f),
            tk.color.text, Align::Centre);
    for (int direction : {-1, 1}) {
        const Rect button = weapon_set_arrow(tk, direction);
        dl.stroke(button, hovered(button) ? tk.color.accent : tk.color.hairline_2, 1.0f, 4.0f);
        dl.text(button, direction < 0 ? L"‹" : L"›", tk.type.title,
                hovered(button) ? tk.color.accent_hi : tk.color.accent, Align::Centre);
    }
    if (preset.id == kRandomPickupSet) {
        dl.text({left, 251.0f, right, 294.0f}, text(PcText::ArenaRandomSetHelp), tk.type.body, tk.color.text_2, Align::Centre);
    }
    const auto column = [&](float x0, float x1, PcText label, Align align) {
        dl.text({x0, 300.0f, x1, kWeaponRowsTop}, text(label), tk.type.section, tk.color.text_2, align);
    };
    column(left + 20.0f, name_x, PcText::ArenaSlotColumn, Align::Left);
    column(name_x, count_x, PcText::ArenaWeaponColumn, Align::Left);
    column(count_x, right - 20.0f, PcText::ArenaPickupColumn, Align::Right);
    draw_hairline(dl, f, left, right, kWeaponRowsTop, 1.0f);

    TextStyle row_text = tk.type.label;
    row_text.size = 31.0f;
    for (int slot = 0; slot < kPickupSlotsPerSet; ++slot) {
        const float y = kWeaponRowsTop + float(slot) * kWeaponRowHeight;
        const float bottom = y + kWeaponRowHeight;
        if (slot == 0) dl.fill({left, y + 2.0f, left + 3.0f, bottom - 2.0f}, tk.color.accent);
        dl.text({left + 20.0f, y, name_x - 140.0f, bottom}, text(kWeaponSlotLabels[slot]),
                row_text, slot == 0 ? tk.color.accent_hi : tk.color.text_2);
        const std::wstring name = weapons[slot].name.empty() ? L"—" : weapons[slot].name;
        dl.text({name_x, y, count_x - 24.0f, bottom}, name,
                fit_style(f, name, row_text, count_x - name_x - 24.0f, 20.0f), tk.color.text);
        const auto count = map != nullptr && map->pickup_counts
                           ? std::to_wstring((*map->pickup_counts)[slot]) : L"—";
        dl.text({count_x, y, right - 20.0f, bottom}, count, row_text, tk.color.text, Align::Right);
        draw_hairline(dl, f, left, right, bottom, 0.8f);
    }

    const Rect back = back_rect(tk);
    dl.text(back, (nav_.device == 1 ? L"B   " : L"Esc   ") + text(PcText::ArenaBack), tk.type.prompt,
            hovered(back) ? tk.color.accent_hi : tk.color.text_2);
    const Rect confirm = confirm_weapon_set(tk);
    dl.fill(confirm, tk.color.accent.with_alpha(hovered(confirm) ? 0.28f : 0.15f), 4.0f);
    dl.stroke(confirm, tk.color.accent, 1.0f, 4.0f);
    dl.text(confirm, (nav_.device == 1 ? L"A   " : L"Enter   ") + text(PcText::ArenaUseWeaponSet),
            tk.type.label, tk.color.accent_hi, Align::Centre);
}

void ArenaSetup::draw(DrawList& dl, const Frame& f) const {
    if (page_ == Page::WeaponSets) {
        draw_weapon_sets(dl, f);
        return;
    }
    const auto& tk = f.tk;
    const auto& sp = tk.space;
    const float x = sp.left_x;
    dl.text({x, 106.0f, sp.mid_x0 - 38.0f, 156.0f}, text(PcText::ArenaMultiplayer), tk.type.header, tk.color.accent);
    const Rect heading{x, 178.0f, sp.mid_x0 - 40.0f, 310.0f};
    const std::wstring label = text(title(page_));
    dl.text(heading, label, fit_style(f, label, tk.type.page_title, heading.w(), 34.0f), tk.color.text);
    draw_hairline(dl, f, x, sp.mid_x0 - 58.0f, 330.0f, 1.0f);
    dl.fill({x, 329.0f, x + 64.0f, 332.0f}, tk.color.accent);

    const auto list = rows();
    const Row* current = focus_ < int(list.size()) ? &list[focus_] : nullptr;
    const Entry* map = selected_map();
    if (map != nullptr && page_ != Page::Map) {
        dl.text({sp.mid_x0, 120.0f, sp.desc_x1, 165.0f}, map->title, tk.type.header, tk.color.text_2, Align::Right);
    }

    if (current != nullptr && current->image != 0) {
        const Rect art = image_rect(tk);
        dl.stroke({art.x0 - 6.0f, art.y0 - 6.0f, art.x1 + 6.0f, art.y1 + 6.0f}, tk.color.hairline_2, 1.0f);
    }
    for (int i = first_; i < std::min(int(list.size()), first_ + kVisibleRows); ++i) {
        const Row& item = list[i];
        const Rect row = row_rect(tk, i);
        const bool focused = i == focus_;
        const RowState state{focused, item.action == Action::Locked, 1.0f, focused ? 1.0f : 0.0f};
        if (focused) {
            dl.fill(row, tk.color.accent.with_alpha(0.11f), 3.0f);
            dl.fill({row.x0, row.y0 + 8.0f, row.x0 + 3.0f, row.y1 - 8.0f}, tk.color.accent);
        }
        draw_row_label(dl, f, row, item.label, state, 18.0f);
        if (adjustable(item.action)) {
            const auto color = focused ? tk.color.accent_hi : tk.color.text_2;
            const Rect value{row.x1 - kArrowWidth - kValueWidth, row.y0, row.x1 - kArrowWidth, row.y1};
            dl.text({value.x0 - kArrowWidth, row.y0, value.x0, row.y1}, L"‹", tk.type.label, color, Align::Centre);
            dl.text(value, item.value, fit_style(f, item.value, tk.type.label, value.w(), 16.0f), color, Align::Centre);
            dl.text({value.x1, row.y0, row.x1, row.y1}, L"›", tk.type.label, color, Align::Centre);
        } else if (!item.value.empty()) {
            draw_info_value(dl, f, row, item.value, state);
        }
        draw_hairline(dl, f, row.x0, row.x1, row.y1, 0.6f);
    }
    if (list.size() > kVisibleRows) {
        draw_scroll(dl, f, sp.desc_x1 + 12.0f, kRowsTop, kRowsTop + kVisibleRows * kRowHeight,
                    float(kVisibleRows) / float(list.size()), float(first_) / float(list.size() - kVisibleRows), 1.0f);
    }
    if (current != nullptr && !current->description.empty()) {
        float y = current->image != 0 ? 640.0f : 390.0f;
        for (const auto& line : wrap_lines(f, current->description, tk.type.body, sp.mid_x0 - x - 75.0f)) {
            if (y >= 900.0f) break;
            dl.text({x, y, sp.mid_x0 - 60.0f, y + 36.0f}, line, tk.type.body, tk.color.text_2);
            y += 34.0f;
        }
    }
    dl.line(x, 926.0f, sp.desc_x1, 926.0f, tk.color.hairline_2, 1.0f);
    const Rect back = back_rect(tk);
    const bool hover = nav_.inside && back.contains(nav_.mx, nav_.my);
    dl.text(back, (nav_.device == 1 ? L"B   " : L"Esc   ") + text(PcText::ArenaBack),
            tk.type.prompt, hover ? tk.color.accent_hi : tk.color.text_2);
    const std::wstring hint = current != nullptr && adjustable(current->action)
                                ? L"← →   " + text(PcText::ArenaAdjust)
                                : (nav_.device == 1 ? L"A   " : L"Enter   ") + text(PcText::ArenaSelect);
    dl.text({sp.mid_x0, 945.0f, sp.desc_x1, 1001.0f}, hint, tk.type.prompt, tk.color.text_2, Align::Right);
}

std::string ArenaSetup::describe() const {
    static const char* const pages[] = {"players", "map", "scenario", "team", "character", "handicap", "options", "bots",
                                      "bot_character", "bot_settings", "rules", "player_mods", "environment", "weapon_sets"};
    const std::string preview = page_ == Page::WeaponSets ? " preview " + std::to_string(preview_weapon_set_) : "";
    return std::string("arena_setup ") + pages[int(page_)] + " focus " + std::to_string(focus_) +
           " score_limit " + std::to_string(setup_.rules.score_limit) + " bots " + std::to_string(setup_.rules.bot_count()) +
           " player_health " + std::to_string(setup_.rules.player_health) + " bot_health " +
           std::to_string(setup_.rules.bots[bot_slot_].health) + " weapon_set " + std::to_string(setup_.rules.weapon_set) +
           " spawn_mode " + std::to_string(int(setup_.rules.spawn_mode)) + preview;
}

}  // namespace nf::ui
