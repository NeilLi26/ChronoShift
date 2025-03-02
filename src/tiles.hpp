#include <map>
#include "tinyECS/components.hpp"

// A2: new file that holds tile details for pathing (tile_dir)

// NOTE: this must be _manually_ aligned to components
// top (0), right (1), bottom (2), left(3)
enum class TILE_LEVEL {
    BackGround = 0,
    MidGround = BackGround + 1,
    ForeGround = MidGround + 1,
    NUM_TILE_LEVELS = ForeGround + 1
};
const int tile_level_counts = (int)TILE_LEVEL::NUM_TILE_LEVELS;

static inline std::map<TILE_ID, bool>
TILE_COLLIDEABLE = {
    // non-collideable tiles
    {TILE_ID::BG1, false},
    {TILE_ID::BG2, false},
    {TILE_ID::BG3, false},
    {TILE_ID::BG4, false},
    {TILE_ID::BG5, false},
    {TILE_ID::BG6, false},
    {TILE_ID::BG7, false},
    {TILE_ID::BG8, false},
    {TILE_ID::BG9, false},
    {TILE_ID::BG10, false},
    {TILE_ID::BG11, false},
    {TILE_ID::BG12, false},
    {TILE_ID::BG13, false},
    {TILE_ID::BG14, false},
    {TILE_ID::RAILSEND1, false},
    {TILE_ID::RAILSEND2, false},
    {TILE_ID::RAILSEND3, false},
    // collideable tiles
    {TILE_ID::FG1, true},
    {TILE_ID::FG2, true},
    {TILE_ID::FG3, true},
    {TILE_ID::FG4, true},
    {TILE_ID::FG5, true},
    {TILE_ID::FG6, true},
    {TILE_ID::FG7, true},
    {TILE_ID::FG8, true},
    {TILE_ID::FG9, true},
    {TILE_ID::FG10, true},
    {TILE_ID::FG11, true},
    {TILE_ID::FG12, true},
    {TILE_ID::FG13, true},
    {TILE_ID::FG14, true},
    {TILE_ID::FG15, true},
    {TILE_ID::FG16, true},
    {TILE_ID::FG17, true},
    {TILE_ID::FG18, true},
    {TILE_ID::PLATFORM, true}
};

static inline std::map<TILE_ID, TILE_LEVEL>
TILE_LAYER = {
    // non-collideable tiles
    {TILE_ID::BG1, TILE_LEVEL::BackGround},
    {TILE_ID::BG2, TILE_LEVEL::BackGround},
    {TILE_ID::BG3, TILE_LEVEL::BackGround},
    {TILE_ID::BG4, TILE_LEVEL::BackGround},
    {TILE_ID::BG5, TILE_LEVEL::BackGround},
    {TILE_ID::BG6, TILE_LEVEL::BackGround},
    {TILE_ID::BG7, TILE_LEVEL::BackGround},
    {TILE_ID::BG8, TILE_LEVEL::BackGround},
    {TILE_ID::BG9, TILE_LEVEL::BackGround},
    {TILE_ID::BG10, TILE_LEVEL::BackGround},
    {TILE_ID::BG11, TILE_LEVEL::BackGround},
    {TILE_ID::BG12, TILE_LEVEL::BackGround},
    {TILE_ID::BG13, TILE_LEVEL::BackGround},
    {TILE_ID::BG14, TILE_LEVEL::BackGround},
    {TILE_ID::RAILSEND1, TILE_LEVEL::MidGround},
    {TILE_ID::RAILSEND2, TILE_LEVEL::MidGround},
    {TILE_ID::RAILSEND3, TILE_LEVEL::MidGround},
    // collideable tiles
    {TILE_ID::FG1, TILE_LEVEL::ForeGround},
    {TILE_ID::FG2, TILE_LEVEL::ForeGround},
    {TILE_ID::FG3, TILE_LEVEL::ForeGround},
    {TILE_ID::FG4, TILE_LEVEL::ForeGround},
    {TILE_ID::FG5, TILE_LEVEL::ForeGround},
    {TILE_ID::FG6, TILE_LEVEL::ForeGround},
    {TILE_ID::FG7, TILE_LEVEL::ForeGround},
    {TILE_ID::FG8, TILE_LEVEL::ForeGround},
    {TILE_ID::FG9, TILE_LEVEL::ForeGround},
    {TILE_ID::FG10, TILE_LEVEL::ForeGround},
    {TILE_ID::FG11, TILE_LEVEL::ForeGround},
    {TILE_ID::FG12, TILE_LEVEL::ForeGround},
    {TILE_ID::FG13, TILE_LEVEL::ForeGround},
    {TILE_ID::FG14, TILE_LEVEL::ForeGround},
    {TILE_ID::FG15, TILE_LEVEL::ForeGround},
    {TILE_ID::FG16, TILE_LEVEL::ForeGround},
    {TILE_ID::FG17, TILE_LEVEL::ForeGround},
    {TILE_ID::FG18, TILE_LEVEL::ForeGround},
    {TILE_ID::PLATFORM, TILE_LEVEL::MidGround}
};