#include "test_framework.h"

#include "engine/solo_arena.h"

using namespace nf::solo_arena;

TEST(solo_arena_scores_once_per_credited_elimination_and_ends_at_three) {
    Round match;
    match.begin({});
    for (int score = 1; score <= kScoreLimit; ++score) {
        CHECK(match.eliminate(kFirstBot, kDefaultHuman));
        CHECK(!match.eliminate(kFirstBot, kDefaultHuman));
        CHECK(match.score[kDefaultHuman] == score && match.score[kFirstBot] == 0);
        CHECK(match.deaths[kFirstBot] == score && match.deaths[kDefaultHuman] == 0);
        if (score < kScoreLimit) {
            CHECK(!match.finished());
            CHECK(match.advance(0.0f) == 0);
            CHECK(match.advance(kRespawnTicks - 1.0f) == 0);
            CHECK(match.advance(1.0f) == (1u << kFirstBot));
            CHECK(match.advance(1.0f) == 0);
        }
    }
    CHECK(match.finished());
    CHECK(match.advance(kRespawnTicks) == 0);
}

TEST(solo_arena_does_not_score_for_uncredited_deaths) {
    Round match;
    match.begin({});
    CHECK(match.eliminate(kFirstBot, kNoAgent));
    CHECK(match.eliminate(kDefaultHuman, kDefaultHuman));
    CHECK(match.score[kDefaultHuman] == 0 && match.score[kFirstBot] == 0);
    CHECK(match.deaths[kDefaultHuman] == 1 && match.deaths[kFirstBot] == 1);
    CHECK(match.advance(kRespawnTicks) == (slot_bit(kDefaultHuman) | slot_bit(kFirstBot)));
    CHECK(!match.finished());
}

TEST(solo_arena_bot_can_score_and_win) {
    Round match;
    match.begin({});
    for (int score = 1; score <= kScoreLimit; ++score) {
        CHECK(match.eliminate(kDefaultHuman, kFirstBot));
        CHECK(match.score[kFirstBot] == score && match.score[kDefaultHuman] == 0);
        if (score < kScoreLimit) CHECK(match.advance(kRespawnTicks) == (1u << kDefaultHuman));
    }
    CHECK(match.finished());
    CHECK(match.advance(kRespawnTicks) == 0);
}

TEST(solo_arena_bots_score_independently_against_other_bots) {
    const int winner = kFirstBot + 2;
    const int victim = kFirstBot + 3;
    Rules rules;
    rules.score_limit = 2;
    rules.roster[winner].enabled = true;
    rules.roster[victim].enabled = true;
    Round match;
    match.begin(rules);
    CHECK(match.eliminate(victim, winner));
    CHECK(match.score[winner] == 1 && match.score[victim] == 0 && match.score[kDefaultHuman] == 0);
    CHECK(match.advance(kRespawnTicks) == (1u << victim));
    CHECK(match.eliminate(victim, winner));
    CHECK(match.deaths[victim] == 2 && match.winner() == winner);
}

TEST(team_arena_scores_team_points_and_penalizes_team_kills) {
    Rules rules;
    rules.scenario = kTeamArenaScenario;
    constexpr int ally = kFirstBot + 1;
    constexpr int enemy = kFirstBot + 2;
    rules.score_limit = 2;
    rules.roster[ally].enabled = true;
    rules.roster[enemy].enabled = true;
    Round match;
    match.begin(rules);
    CHECK(!match.opponents(kDefaultHuman, ally) && match.opponents(ally, enemy));
    CHECK(match.eliminate(ally, kDefaultHuman));
    CHECK(match.score[kDefaultHuman] == 0 && match.team_scores[int(Team::MI6)] == -1 && match.deaths[ally] == 1);
    CHECK(match.advance(kRespawnTicks) == (1u << ally));
    CHECK(match.eliminate(ally, ally));
    CHECK(match.team_scores[int(Team::MI6)] == -2);
    CHECK(match.eliminate(kDefaultHuman, kNoAgent));
    CHECK(match.team_scores[int(Team::MI6)] == -2);
    CHECK(match.advance(kRespawnTicks) == ((1u << ally) | (1u << kDefaultHuman)));
    for (int i = 0; i < 4; ++i) {
        CHECK(match.eliminate(enemy, i % 2 == 0 ? kDefaultHuman : ally));
        if (i < 3) CHECK(match.advance(kRespawnTicks) == (1u << enemy));
    }
    CHECK(match.finished() && match.winning_team() == Team::MI6);
    CHECK(match.score[kDefaultHuman] == 2 && match.score[ally] == 2 && match.team_scores[int(Team::MI6)] == 2);
    CHECK(match.advance(kRespawnTicks) == 0);
}

TEST(capture_the_flag_uses_captures_to_win_and_keeps_personal_kills) {
    Rules rules;
    rules.scenario = kCaptureTheFlagScenario;
    rules.score_limit = 2;
    Round match;
    match.begin(rules);
    CHECK(!match.capture(kNoAgent));
    CHECK(match.eliminate(kFirstBot, kDefaultHuman));
    CHECK(match.score[kDefaultHuman] == 1 && match.deaths[kFirstBot] == 1);
    CHECK(match.team_scores[int(Team::MI6)] == 0);
    CHECK(match.capture(kDefaultHuman));
    CHECK(match.capture(kFirstBot));
    CHECK(!match.finished());
    CHECK(match.capture(kDefaultHuman));
    CHECK(match.winning_team() == Team::MI6);
    CHECK(match.team_scores[int(Team::Phoenix)] == 1 && match.score[kDefaultHuman] == 1);
    CHECK(!match.capture(kFirstBot) && match.advance(kRespawnTicks) == 0);
}

TEST(king_of_the_hill_preserves_partial_time_and_counts_simultaneous_occupants) {
    Rules rules;
    rules.scenario = kKingOfTheHillScenario;
    Round match;
    match.begin(rules);
    match.score_limit = 2;
    constexpr unsigned human = 1u << kDefaultHuman;
    constexpr unsigned bot = 1u << kFirstBot;
    match.add_hill_time(human | bot, kHillPointTicks - 1.0f);
    CHECK(match.hill_points[kDefaultHuman] == 0 && match.hill_points[kFirstBot] == 0);
    match.add_hill_time(0, kHillPointTicks);
    match.add_hill_time(human | bot, 1.0f);
    CHECK(match.hill_points[kDefaultHuman] == 1 && match.hill_points[kFirstBot] == 1);
    CHECK(match.score[kDefaultHuman] == 0 && match.score[kFirstBot] == 0);
    CHECK(match.eliminate(kDefaultHuman, kFirstBot));
    CHECK(match.winner() == kFirstBot && match.score[kFirstBot] == 1);
    CHECK(match.advance(kRespawnTicks) == 0);
}

TEST(team_king_of_the_hill_combines_teammate_points_and_plays_through_a_tie) {
    Rules rules;
    rules.scenario = kTeamKingOfTheHillScenario;
    rules.roster[nf::solo_arena::bot_participant(2)].enabled = true;
    rules.score_limit = 2;
    rules.roster[bot_participant(1)].enabled = true;
    Round match;
    match.begin(rules);
    constexpr int ally = kFirstBot + 1;
    constexpr int enemy = kFirstBot;
    constexpr unsigned all_sides = (1u << kDefaultHuman) | (1u << ally) | (1u << enemy) | (1u << (kFirstBot + 2));
    match.add_hill_time(all_sides, kHillPointTicks);
    CHECK(match.team_scores[int(Team::MI6)] == 2 && match.team_scores[int(Team::Phoenix)] == 2);
    CHECK(!match.finished());
    CHECK(match.eliminate(ally, kDefaultHuman));
    CHECK(match.hill_points[kDefaultHuman] == 0 && match.score[kDefaultHuman] == 0 && match.deaths[ally] == 1);
    CHECK(match.winning_team() == Team::Phoenix);
}

TEST(timed_arena_ends_in_a_draw_without_a_sole_leader) {
    Rules rules;
    rules.duration_minutes = 1;
    Round match;
    match.begin(rules);
    CHECK(match.seconds_left() == 60);
    CHECK(match.advance(3599.0f) == 0 && match.seconds_left() == 1 && !match.finished());
    CHECK(match.eliminate(kDefaultHuman, kNoAgent));
    CHECK(match.advance(1.0f) == 0);
    CHECK(match.finished() && match.result().reason == FinishReason::TimeLimit && match.result().draw());
    CHECK(match.seconds_left() == 0 && match.respawn[kDefaultHuman] == 0.0f);
    CHECK(!match.eliminate(kFirstBot, kDefaultHuman));
    match.begin(rules);
    CHECK(!match.finished() && match.deaths[kDefaultHuman] == 0 && match.seconds_left() == 60);
}

TEST(timed_ctf_uses_captures_instead_of_kills_to_choose_the_winning_team) {
    Rules rules;
    rules.scenario = kCaptureTheFlagScenario;
    rules.duration_minutes = 1;
    Round match;
    match.begin(rules);
    CHECK(match.capture(kDefaultHuman));
    CHECK(match.eliminate(kDefaultHuman, kFirstBot));
    CHECK(match.score[kFirstBot] == 1 && match.captures[kDefaultHuman] == 1);
    CHECK(match.advance(3600.0f) == 0);
    CHECK(match.result().reason == FinishReason::TimeLimit && match.winning_team() == Team::MI6);
}

TEST(top_agent_prevents_respawn_on_the_last_life_and_keeps_playing_until_one_survives) {
    Rules rules;
    rules.scenario = kTopAgentScenario;
    rules.lives = 2;
    rules.score_limit = 1;
    rules.roster[nf::solo_arena::bot_participant(2)].enabled = true;
    constexpr int last_bot = kFirstBot + 2;
    Round match;
    match.begin(rules);
    CHECK(match.eliminate(kFirstBot, kDefaultHuman));
    CHECK(match.lives_left(kFirstBot) == 1 && !match.finished());
    CHECK(match.advance(kRespawnTicks) == (1u << kFirstBot));
    CHECK(match.eliminate(kFirstBot, kNoAgent));
    CHECK(match.eliminated(kFirstBot) && !match.finished());
    CHECK(!match.eliminate(kFirstBot, last_bot));
    CHECK(match.advance(kRespawnTicks) == 0);
    CHECK(match.eliminate(kDefaultHuman, last_bot));
    CHECK(match.advance(kRespawnTicks) == (1u << kDefaultHuman));
    CHECK(match.eliminate(kDefaultHuman, last_bot));
    CHECK(match.result().reason == FinishReason::LastStanding && match.winner() == last_bot);
    CHECK(match.eliminated(kDefaultHuman) && match.advance(kRespawnTicks) == 0);
}

TEST(timed_top_agent_uses_lives_remaining) {
    Rules rules;
    rules.scenario = kTopAgentScenario;
    rules.duration_minutes = 1;
    Round match;
    match.begin(rules);
    CHECK(match.eliminate(kFirstBot, kNoAgent));
    CHECK(match.advance(3600.0f) == 0);
    CHECK(match.result().reason == FinishReason::TimeLimit && match.winner() == kDefaultHuman);
}

TEST(top_agent_resolves_the_round_if_the_sole_human_is_eliminated) {
    Rules rules;
    rules.scenario = kTopAgentScenario;
    rules.lives = 2;
    rules.roster[nf::solo_arena::bot_participant(1)].enabled = true;
    Round match;
    match.begin(rules);
    CHECK(match.eliminate(kFirstBot, kNoAgent));
    CHECK(match.eliminate(kDefaultHuman, kFirstBot));
    CHECK(match.advance(kRespawnTicks) == ((1u << kDefaultHuman) | (1u << kFirstBot)));
    CHECK(match.eliminate(kDefaultHuman, kFirstBot));
    CHECK(match.result().reason == FinishReason::OutOfLives && match.winner() == kFirstBot + 1);
}

TEST(uplink_scores_for_controlled_dishes_and_gives_no_objective_points_for_kills) {
    Rules rules;
    rules.scenario = kUplinkScenario;
    rules.score_limit = 5;
    Round match;
    match.begin(rules);

    match.add_uplink_time({kNoAgent, kNoAgent, kNoAgent}, kUplinkPointTicks);
    CHECK(match.team_scores[int(Team::MI6)] == 0 && match.team_scores[int(Team::Phoenix)] == 0);
    CHECK(match.eliminate(kDefaultHuman, kFirstBot));
    CHECK(match.score[kFirstBot] == 1 && match.team_scores[int(Team::Phoenix)] == 0);

    match.add_uplink_time({kDefaultHuman, kDefaultHuman, kFirstBot}, kUplinkPointTicks);
    CHECK(match.team_scores[int(Team::MI6)] == 2 && match.team_scores[int(Team::Phoenix)] == 1);
    CHECK(match.standing_score(kDefaultHuman) == 2 && match.standing_score(kFirstBot) == 1);
    match.add_uplink_time({kDefaultHuman, kDefaultHuman, kDefaultHuman}, kUplinkPointTicks);
    CHECK(match.result().reason == FinishReason::ScoreLimit && match.winning_team() == Team::MI6);
    match.add_uplink_time({kFirstBot, kFirstBot, kFirstBot}, kUplinkPointTicks * 4.0f);
    CHECK(match.team_scores[int(Team::Phoenix)] == 1);
}

TEST(industrial_espionage_scores_deliveries_independently_of_kills) {
    Rules rules;
    rules.scenario = kIndustrialEspionageScenario;
    rules.score_limit = 2;
    Round match;
    match.begin(rules);

    CHECK(match.eliminate(kDefaultHuman, kFirstBot));
    CHECK(match.score[kFirstBot] == 1 && match.team_scores[int(Team::Phoenix)] == 0);
    CHECK(match.capture(kFirstBot));
    CHECK(match.captures[kFirstBot] == 1 && match.standing_score(kFirstBot) == 1);
    CHECK(match.advance(kRespawnTicks) == (1u << kDefaultHuman));
    CHECK(match.capture(kDefaultHuman));
    CHECK(match.team_scores[int(Team::MI6)] == 1 && !match.finished());
    CHECK(match.capture(kDefaultHuman));
    CHECK(match.result().reason == FinishReason::ScoreLimit && match.winning_team() == Team::MI6);
    CHECK(!match.capture(kFirstBot));
}

TEST(demolition_and_protection_score_rounds_and_restart_the_round_timer) {
    using enum Team;
    for (const auto scenario : {kDemolitionScenario, kProtectionScenario}) {
        Rules rules;
        rules.scenario = scenario;
        rules.duration_minutes = 1;
        rules.score_limit = 2;
        Round match;
        match.begin(rules);
        const Team defense = rules.defenders();
        const Team offense = opposing_team(defense);

        CHECK(match.eliminate(kDefaultHuman, kFirstBot));
        CHECK(match.team_scores[0] == 0 && match.team_scores[1] == 0);
        match.advance(60.0f * 60.0f);
        CHECK(match.between_assault_rounds() && match.team_scores[int(defense)] == 1);
        CHECK(match.advance(120.0f) == match.participants);
        CHECK(match.assault_round == 2 && match.seconds_left() == 60);
        match.resolve_assault(offense);
        CHECK(match.team_scores[int(offense)] == 1 && !match.finished());
        match.advance(120.0f);
        match.resolve_assault(offense);
        CHECK(match.finished() && match.winning_team() == offense);
    }
}

TEST(goldeneye_awards_one_team_point_per_strike_and_credits_both_carriers) {
    Rules rules;
    rules.scenario = kGoldenEyeScenario;
    rules.score_limit = 2;
    rules.roster[nf::solo_arena::bot_participant(1)].enabled = true;
    Round match;
    match.begin(rules);
    CHECK(match.eliminate(kFirstBot, kDefaultHuman));
    CHECK(match.team_scores[int(Team::MI6)] == 0);
    match.score_strike(Team::MI6, {kDefaultHuman, kFirstBot + 1});
    CHECK(match.team_scores[int(Team::MI6)] == 1);
    CHECK(match.standing_score(kDefaultHuman) == 1 && match.standing_score(kFirstBot + 1) == 1);
    match.score_strike(Team::MI6, {kDefaultHuman, kDefaultHuman});
    CHECK(match.standing_score(kDefaultHuman) == 2 && match.winning_team() == Team::MI6);
}

TEST(assassination_scores_role_kills_and_passes_the_assassin_role) {
    Rules rules;
    rules.scenario = kAssassinationScenario;
    rules.roster[nf::solo_arena::bot_participant(1)].enabled = true;
    rules.score_limit = 8;
    Round match;
    match.begin(rules);

    const int assassin = match.assassin;
    const int target = match.target;
    CHECK(match.participates(assassin) && match.opponents(assassin, target));
    CHECK(match.eliminate(target, assassin));
    CHECK(match.standing_score(assassin) == 5 && match.score[assassin] == 1);
    CHECK(match.assassin == assassin && match.target != target && match.target != assassin);
    const int next_target = match.target;
    CHECK(match.eliminate(assassin, next_target));
    CHECK(match.standing_score(next_target) == 3 && match.assassin == next_target && match.target != next_target);
}

TEST(arena_roster_preserves_sparse_slots_and_validates_participants) {
    Rules rules;
    rules.roster[kFirstBot].enabled = false;
    Round match;
    match.begin(rules);
    CHECK(match.participants == slot_bit(kDefaultHuman));
    CHECK(!rules.has_opponents());

    for (int bot = 0; bot < kMaxBots; ++bot) rules.roster[bot_participant(bot)].enabled = true;
    match.begin(rules);
    CHECK(rules.bot_count() == 4 && rules.has_opponents());
    CHECK(match.participants == (slot_bit(kDefaultHuman) | (0xfu << kFirstBot)));

    rules.roster[2].enabled = true;
    rules.roster[bot_participant(1)].enabled = false;
    match.begin(rules);
    CHECK(match.participates(2) && !match.participates(1) && !match.participates(bot_participant(1)));
    CHECK(match.kind(2) == ParticipantKind::Human && match.kind(kFirstBot) == ParticipantKind::Bot);
    CHECK(match.kind(1) == ParticipantKind::Empty && match.kind(kNoAgent) == ParticipantKind::Empty);
    for (const int invalid : {-1, kAgentCount, 99}) {
        CHECK(!valid_slot(invalid) && !human_slot(invalid) && !bot_slot(invalid));
        CHECK(bot_index(invalid) == -1 && !match.participates(invalid));
        CHECK(!match.eliminate(invalid, 2) && match.standing_score(invalid) == 0);
    }
    CHECK(bot_participant(-1) == kNoAgent && bot_participant(kMaxBots) == kNoAgent);

    for (auto& agent : rules.roster) agent.enabled = true;
    match.begin(rules);
    CHECK(match.participants == 0xffu && rules.bot_count() == 4);
}

TEST(arena_two_humans_need_no_bots_and_have_independent_respawns) {
    Rules rules;
    rules.roster[kFirstBot].enabled = false;
    rules.roster[2].enabled = true;
    Round match;
    match.begin(rules);
    CHECK(rules.bot_count() == 0 && rules.has_opponents());
    CHECK(match.opponents(kDefaultHuman, 2) && !match.participates(kFirstBot));
    CHECK(match.eliminate(2, kDefaultHuman) && match.score[kDefaultHuman] == 1);
    CHECK(match.advance(60.0f) == 0);
    CHECK(match.eliminate(kDefaultHuman, kNoAgent) && match.score[2] == 0);
    CHECK(match.advance(kRespawnTicks - 60.0f) == slot_bit(2));
    CHECK(match.advance(60.0f) == slot_bit(kDefaultHuman));
    CHECK(match.eliminate(kDefaultHuman, 2) && match.score[2] == 1);
    match.begin(rules);
    CHECK(match.score[2] == 0 && match.deaths[kDefaultHuman] == 0 && !match.finished());
}

TEST(arena_team_scoring_and_objectives_are_independent_of_local_selection) {
    Rules rules;
    rules.scenario = kCaptureTheFlagScenario;
    rules.score_limit = 1;
    rules.roster[kDefaultHuman].enabled = false;
    rules.roster[kFirstBot].enabled = false;
    rules.roster[1] = {.enabled = true, .team = Team::MI6};
    rules.roster[3] = {.enabled = true, .team = Team::Phoenix};
    Round first, second;
    set_local_human(1);
    first.begin(rules);
    const bool first_capture = first.capture(3);
    set_local_human(3);
    second.begin(rules);
    const bool second_capture = second.capture(3);
    set_local_human(kDefaultHuman);
    CHECK(rules.has_opponents() && rules.team_of(kDefaultHuman) == Team::None);
    CHECK(first.team_game() && second.team_game() && first.opponents(1, 3) && second.opponents(1, 3));
    CHECK(first.teams == second.teams && first.team_scores == second.team_scores);
    CHECK(first_capture && second_capture && first.winning_team() == Team::Phoenix && second.winning_team() == Team::Phoenix);
}

TEST(top_agent_keeps_playing_after_one_of_multiple_humans_is_eliminated) {
    Rules rules;
    rules.scenario = kTopAgentScenario;
    rules.lives = 1;
    rules.roster[2].enabled = true;
    Round match;
    match.begin(rules);
    CHECK(match.eliminate(kDefaultHuman, 2));
    CHECK(match.eliminated(kDefaultHuman) && !match.finished());
    CHECK(match.eliminate(kFirstBot, 2));
    CHECK(match.result().reason == FinishReason::LastStanding && match.winner() == 2);
}
