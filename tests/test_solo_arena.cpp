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
