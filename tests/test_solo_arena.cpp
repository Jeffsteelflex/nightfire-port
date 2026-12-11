#include "test_framework.h"

#include "engine/solo_arena.h"

using namespace nf::solo_arena;

TEST(solo_arena_scores_once_per_credited_elimination_and_ends_at_three) {
    Round match;
    for (int score = 1; score <= kScoreLimit; ++score) {
        CHECK(match.eliminate(kFirstBot, kHuman));
        CHECK(!match.eliminate(kFirstBot, kHuman));
        CHECK(match.score[kHuman] == score && match.score[kFirstBot] == 0);
        CHECK(match.deaths[kFirstBot] == score && match.deaths[kHuman] == 0);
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
    CHECK(match.eliminate(kFirstBot, kNoAgent));
    CHECK(match.eliminate(kHuman, kHuman));
    CHECK(match.score[kHuman] == 0 && match.score[kFirstBot] == 0);
    CHECK(match.deaths[kHuman] == 1 && match.deaths[kFirstBot] == 1);
    CHECK(match.advance(kRespawnTicks) == 3u);
    CHECK(!match.finished());
}

TEST(solo_arena_bot_can_score_and_win) {
    Round match;
    for (int score = 1; score <= kScoreLimit; ++score) {
        CHECK(match.eliminate(kHuman, kFirstBot));
        CHECK(match.score[kFirstBot] == score && match.score[kHuman] == 0);
        if (score < kScoreLimit) CHECK(match.advance(kRespawnTicks) == (1u << kHuman));
    }
    CHECK(match.finished());
    CHECK(match.advance(kRespawnTicks) == 0);
}

TEST(solo_arena_bots_score_independently_against_other_bots) {
    const int winner = kFirstBot + 2;
    const int victim = kFirstBot + 3;
    Round match;
    match.score_limit = 2;
    CHECK(match.eliminate(victim, winner));
    CHECK(match.score[winner] == 1 && match.score[victim] == 0 && match.score[kHuman] == 0);
    CHECK(match.advance(kRespawnTicks) == (1u << victim));
    CHECK(match.eliminate(victim, winner));
    CHECK(match.deaths[victim] == 2 && match.winner() == winner);
}

TEST(team_arena_scores_team_points_and_penalizes_team_kills) {
    Rules rules;
    rules.scenario = kTeamArenaScenario;
    constexpr int ally = kFirstBot + 1;
    constexpr int enemy = kFirstBot + 2;
    Round match;
    match.score_limit = 2;
    for (int i = 0; i < kAgentCount; ++i) match.teams[i] = rules.team_of(i);
    CHECK(!match.opponents(kHuman, ally) && match.opponents(ally, enemy));
    CHECK(match.eliminate(ally, kHuman));
    CHECK(match.score[kHuman] == 0 && match.team_scores[int(Team::MI6)] == -1 && match.deaths[ally] == 1);
    CHECK(match.advance(kRespawnTicks) == (1u << ally));
    CHECK(match.eliminate(ally, ally));
    CHECK(match.team_scores[int(Team::MI6)] == -2);
    CHECK(match.eliminate(kHuman, kNoAgent));
    CHECK(match.team_scores[int(Team::MI6)] == -2);
    CHECK(match.advance(kRespawnTicks) == ((1u << ally) | (1u << kHuman)));
    for (int i = 0; i < 4; ++i) {
        CHECK(match.eliminate(enemy, i % 2 == 0 ? kHuman : ally));
        if (i < 3) CHECK(match.advance(kRespawnTicks) == (1u << enemy));
    }
    CHECK(match.finished() && match.winning_team() == Team::MI6);
    CHECK(match.score[kHuman] == 2 && match.score[ally] == 2 && match.team_scores[int(Team::MI6)] == 2);
    CHECK(match.advance(kRespawnTicks) == 0);
}

TEST(capture_the_flag_uses_captures_to_win_and_keeps_personal_kills) {
    Rules rules;
    rules.scenario = kCaptureTheFlagScenario;
    Round match;
    match.scenario = rules.scenario;
    match.score_limit = 2;
    for (int i = 0; i < kAgentCount; ++i) match.teams[i] = rules.team_of(i);
    CHECK(!match.capture(kNoAgent));
    CHECK(match.eliminate(kFirstBot, kHuman));
    CHECK(match.score[kHuman] == 1 && match.deaths[kFirstBot] == 1);
    CHECK(match.team_scores[int(Team::MI6)] == 0);
    CHECK(match.capture(kHuman));
    CHECK(match.capture(kFirstBot));
    CHECK(!match.finished());
    CHECK(match.capture(kHuman));
    CHECK(match.winning_team() == Team::MI6);
    CHECK(match.team_scores[int(Team::Phoenix)] == 1 && match.score[kHuman] == 1);
    CHECK(!match.capture(kFirstBot) && match.advance(kRespawnTicks) == 0);
}

TEST(king_of_the_hill_preserves_partial_time_and_counts_simultaneous_occupants) {
    Round match;
    match.scenario = kKingOfTheHillScenario;
    match.score_limit = 2;
    constexpr unsigned human = 1u << kHuman;
    constexpr unsigned bot = 1u << kFirstBot;
    match.add_hill_time(human | bot, kHillPointTicks - 1.0f);
    CHECK(match.hill_points[kHuman] == 0 && match.hill_points[kFirstBot] == 0);
    match.add_hill_time(0, kHillPointTicks);
    match.add_hill_time(human | bot, 1.0f);
    CHECK(match.hill_points[kHuman] == 1 && match.hill_points[kFirstBot] == 1);
    CHECK(match.score[kHuman] == 0 && match.score[kFirstBot] == 0);
    CHECK(match.eliminate(kHuman, kFirstBot));
    CHECK(match.winner() == kFirstBot && match.score[kFirstBot] == 1);
    CHECK(match.advance(kRespawnTicks) == 0);
}

TEST(team_king_of_the_hill_combines_teammate_points_and_plays_through_a_tie) {
    Rules rules;
    rules.scenario = kTeamKingOfTheHillScenario;
    rules.bots[2].enabled = true;
    Round match;
    match.scenario = rules.scenario;
    match.score_limit = 2;
    for (int slot = 0; slot < kAgentCount; ++slot) match.teams[slot] = rules.team_of(slot);
    constexpr int ally = kFirstBot + 1;
    constexpr int enemy = kFirstBot;
    constexpr unsigned all_sides = (1u << kHuman) | (1u << ally) | (1u << enemy) | (1u << (kFirstBot + 2));
    match.add_hill_time(all_sides, kHillPointTicks);
    CHECK(match.team_scores[int(Team::MI6)] == 2 && match.team_scores[int(Team::Phoenix)] == 2);
    CHECK(!match.finished());
    CHECK(match.eliminate(ally, kHuman));
    CHECK(match.hill_points[kHuman] == 0 && match.score[kHuman] == 0 && match.deaths[ally] == 1);
    CHECK(match.winning_team() == Team::Phoenix);
}

TEST(timed_arena_ends_in_a_draw_without_a_sole_leader) {
    Rules rules;
    rules.duration_minutes = 1;
    Round match;
    match.begin(rules);
    CHECK(match.seconds_left() == 60);
    CHECK(match.advance(3599.0f) == 0 && match.seconds_left() == 1 && !match.finished());
    CHECK(match.eliminate(kHuman, kNoAgent));
    CHECK(match.advance(1.0f) == 0);
    CHECK(match.finished() && match.result().reason == FinishReason::TimeLimit && match.result().draw());
    CHECK(match.seconds_left() == 0 && match.respawn[kHuman] == 0.0f);
    CHECK(!match.eliminate(kFirstBot, kHuman));
    match.begin(rules);
    CHECK(!match.finished() && match.deaths[kHuman] == 0 && match.seconds_left() == 60);
}

TEST(timed_ctf_uses_captures_instead_of_kills_to_choose_the_winning_team) {
    Rules rules;
    rules.scenario = kCaptureTheFlagScenario;
    rules.duration_minutes = 1;
    Round match;
    match.begin(rules);
    CHECK(match.capture(kHuman));
    CHECK(match.eliminate(kHuman, kFirstBot));
    CHECK(match.score[kFirstBot] == 1 && match.captures[kHuman] == 1);
    CHECK(match.advance(3600.0f) == 0);
    CHECK(match.result().reason == FinishReason::TimeLimit && match.winning_team() == Team::MI6);
}

TEST(top_agent_prevents_respawn_on_the_last_life_and_keeps_playing_until_one_survives) {
    Rules rules;
    rules.scenario = kTopAgentScenario;
    rules.lives = 2;
    rules.score_limit = 1;
    rules.bots[2].enabled = true;
    constexpr int last_bot = kFirstBot + 2;
    Round match;
    match.begin(rules);
    CHECK(match.eliminate(kFirstBot, kHuman));
    CHECK(match.lives_left(kFirstBot) == 1 && !match.finished());
    CHECK(match.advance(kRespawnTicks) == (1u << kFirstBot));
    CHECK(match.eliminate(kFirstBot, kNoAgent));
    CHECK(match.eliminated(kFirstBot) && !match.finished());
    CHECK(!match.eliminate(kFirstBot, last_bot));
    CHECK(match.advance(kRespawnTicks) == 0);
    CHECK(match.eliminate(kHuman, last_bot));
    CHECK(match.advance(kRespawnTicks) == (1u << kHuman));
    CHECK(match.eliminate(kHuman, last_bot));
    CHECK(match.result().reason == FinishReason::LastStanding && match.winner() == last_bot);
    CHECK(match.eliminated(kHuman) && match.advance(kRespawnTicks) == 0);
}

TEST(timed_top_agent_uses_lives_remaining) {
    Rules rules;
    rules.scenario = kTopAgentScenario;
    rules.duration_minutes = 1;
    Round match;
    match.begin(rules);
    CHECK(match.eliminate(kFirstBot, kNoAgent));
    CHECK(match.advance(3600.0f) == 0);
    CHECK(match.result().reason == FinishReason::TimeLimit && match.winner() == kHuman);
}

TEST(top_agent_resolves_the_round_if_the_only_local_player_is_eliminated) {
    Rules rules;
    rules.scenario = kTopAgentScenario;
    rules.lives = 2;
    rules.bots[1].enabled = true;
    Round match;
    match.begin(rules);
    CHECK(match.eliminate(kFirstBot, kNoAgent));
    CHECK(match.eliminate(kHuman, kFirstBot));
    CHECK(match.advance(kRespawnTicks) == ((1u << kHuman) | (1u << kFirstBot)));
    CHECK(match.eliminate(kHuman, kFirstBot));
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
    CHECK(match.eliminate(kHuman, kFirstBot));
    CHECK(match.score[kFirstBot] == 1 && match.team_scores[int(Team::Phoenix)] == 0);

    match.add_uplink_time({kHuman, kHuman, kFirstBot}, kUplinkPointTicks);
    CHECK(match.team_scores[int(Team::MI6)] == 2 && match.team_scores[int(Team::Phoenix)] == 1);
    CHECK(match.standing_score(kHuman) == 2 && match.standing_score(kFirstBot) == 1);
    match.add_uplink_time({kHuman, kHuman, kHuman}, kUplinkPointTicks);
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

    CHECK(match.eliminate(kHuman, kFirstBot));
    CHECK(match.score[kFirstBot] == 1 && match.team_scores[int(Team::Phoenix)] == 0);
    CHECK(match.capture(kFirstBot));
    CHECK(match.captures[kFirstBot] == 1 && match.standing_score(kFirstBot) == 1);
    CHECK(match.advance(kRespawnTicks) == (1u << kHuman));
    CHECK(match.capture(kHuman));
    CHECK(match.team_scores[int(Team::MI6)] == 1 && !match.finished());
    CHECK(match.capture(kHuman));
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

        CHECK(match.eliminate(kHuman, kFirstBot));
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
    rules.bots[1].enabled = true;
    Round match;
    match.begin(rules);
    CHECK(match.eliminate(kFirstBot, kHuman));
    CHECK(match.team_scores[int(Team::MI6)] == 0);
    match.score_strike(Team::MI6, {kHuman, kFirstBot + 1});
    CHECK(match.team_scores[int(Team::MI6)] == 1);
    CHECK(match.standing_score(kHuman) == 1 && match.standing_score(kFirstBot + 1) == 1);
    match.score_strike(Team::MI6, {kHuman, kHuman});
    CHECK(match.standing_score(kHuman) == 2 && match.winning_team() == Team::MI6);
}

TEST(assassination_scores_role_kills_and_passes_the_assassin_role) {
    Rules rules;
    rules.scenario = kAssassinationScenario;
    rules.bots[1].enabled = true;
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
