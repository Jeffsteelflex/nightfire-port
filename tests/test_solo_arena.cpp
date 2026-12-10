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
