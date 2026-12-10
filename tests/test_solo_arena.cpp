#include "test_framework.h"

#include "engine/solo_arena.h"

using namespace nf::solo_arena;

TEST(solo_arena_scores_once_per_credited_elimination_and_ends_at_three) {
    Round match;
    for (int score = 1; score <= kScoreLimit; ++score) {
        CHECK(match.eliminate(kOpponent, true));
        CHECK(!match.eliminate(kOpponent, true));
        CHECK(match.score[kHuman] == score && match.score[kOpponent] == 0);
        CHECK(match.deaths[kOpponent] == score && match.deaths[kHuman] == 0);
        if (score < kScoreLimit) {
            CHECK(!match.finished());
            CHECK(match.advance(0.0f) == 0);
            CHECK(match.advance(kRespawnTicks - 1.0f) == 0);
            CHECK(match.advance(1.0f) == (1u << kOpponent));
            CHECK(match.advance(1.0f) == 0);
        }
    }
    CHECK(match.finished());
    CHECK(match.advance(kRespawnTicks) == 0);
}

TEST(solo_arena_does_not_score_for_uncredited_deaths) {
    Round match;
    CHECK(match.eliminate(kOpponent, false));
    CHECK(match.eliminate(kHuman, false));
    CHECK(match.score[kHuman] == 0 && match.score[kOpponent] == 0);
    CHECK(match.deaths[kHuman] == 1 && match.deaths[kOpponent] == 1);
    CHECK(match.advance(kRespawnTicks) == 3u);
    CHECK(!match.finished());
}

TEST(solo_arena_bot_can_score_and_win) {
    Round match;
    for (int score = 1; score <= kScoreLimit; ++score) {
        CHECK(match.eliminate(kHuman, true));
        CHECK(match.score[kOpponent] == score && match.score[kHuman] == 0);
        if (score < kScoreLimit) CHECK(match.advance(kRespawnTicks) == (1u << kHuman));
    }
    CHECK(match.finished());
    CHECK(match.advance(kRespawnTicks) == 0);
}
