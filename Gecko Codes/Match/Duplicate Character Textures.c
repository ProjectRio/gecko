/*###########################################################
# Duplicate Character Textures
###########################################################*/
// Author: VicklessFalcon
// Texture file names for every character and copy: https://vicklessfalcon.github.io/msb_duplicate_textures/
#include "Include/HugeAnimStruct.h"
#include "Include/game/UnknownHomes_Game.h"
#include "Include/Unknown/File_0x80034e20.h"
#include "Include/static/UnknownHomes_Static.h"

// Dolphin picks a custom texture by hashing the texture's bytes, so every copy of a
// character gets the same one. Each character on the field has its own copy of its model
// file in RAM. This adds a small marker to one byte of each texture in it, a different
// marker for each duplicate, so every copy has its own hashes and its own file names.
// The published file names depend on the marker values and on MARKED_BYTE. Don't change them.
// Two records in one file can share a pixel buffer (Dry Bones (Red), Toadette). The
// marker is added once per buffer, the first time that pointer is seen.
#define MARKED_BYTE 7

// setupCharacterModel, the only caller whose textures are marked
#define SETUP_CHARACTER_MODEL_START 0x80017814
#define SETUP_CHARACTER_MODEL_END   0x80017D28

#define BATTER_OBJECT_INDEX 9

// The fields of an on-field character (hugeAnimStruct.pool) this code reads
typedef struct FieldCharacter
{
    /* 0x000 */ u8 _000[0x8];
    /* 0x008 */ u32* modelData; // [0] = the model's texture file
    /* 0x00C */ u8 _00C[0x252 - 0xC];
    /* 0x252 */ u8 charId;
    /* 0x253 */ u8 _253;
    /* 0x254 */ u8 objIndex;
    /* 0x255 */ u8 actorSlot;
    /* 0x256 */ u8 team;
    /* 0x257 */ u8 player;
    /* 0x258 */ u8 mode;
    /* 0x259 */ u8 variant; // 1 = the close-up model
    /* 0x25A */ u8 _25A[HUGE_ANIM_OBJECT_SIZE - 0x25A];
} FieldCharacter;
_Static_assert(sizeof(FieldCharacter) == HUGE_ANIM_OBJECT_SIZE, "FieldCharacter is the wrong size");

// Copies of charId in the first `count` batting order spots of a team
static inline int CountCopies(int team, int count, int charId)
{
    int copies = 0;
    for (int i = 0; i < count; i++)
    {
        if (inMemRoster[team][i].stats.CharID == charId)
            copies++;
    }
    return copies;
}

// The MVP screen loads its model as team 0's 1st batter, whoever the MVP is.
// mvpRosterLoc is -1 for both teams until the game is over.
static inline int IsMvpModel(FieldCharacter* character)
{
    return character->team == 0 && character->player == 0 && character->variant == 1 &&
           character->objIndex == BATTER_OBJECT_INDEX;
}

// True when an earlier record already points at this pixel buffer, so it was marked.
static inline int PixelsAlreadyMarked(TextureRecord* records, int index)
{
    void* pixels = records[index].pixels;
    for (int i = 0; i < index; i++)
    {
        if (records[i].pixels == pixels)
            return 1;
    }
    return 0;
}

// Team 0, copy n: n - 1. Team 1, copy n: 9 + n - 1.
// 0 = unchanged: team 0's 1st copy, or team 1's when team 0 doesn't have the character.
static inline int GetMarker(FieldCharacter* character)
{
    int team = character->team;
    int player = character->player;
    int charId = character->charId;

    for (int i = 0; IsMvpModel(character) && i < TEAMS_PER_GAME; i++)
    {
        if (StatsScreenScores.mvpRosterLoc[i] >= 0)
        {
            team = i;
            player = StatsScreenScores.mvpRosterLoc[i];
            break;
        }
    }

    if (team >= TEAMS_PER_GAME || player >= PLAYERS_PER_TEAM)
        return 0;
    if (inMemRoster[team][player].stats.CharID != charId) // a model that isn't this roster spot's
        return 0;

    int copiesBefore = CountCopies(team, player, charId);
    if (team == 0)
        return copiesBefore;
    if (copiesBefore == 0 && CountCopies(0, PLAYERS_PER_TEAM, charId) == 0)
        return 0;
    return PLAYERS_PER_TEAM + copiesBefore;
}

// The first instruction of convertTextureHeader (0x800C0770), which turns a texture file's
// offsets into pointers. This does the stock function's work, then the blr returns to its caller.
CGECKO(DuplicateCharacterTextures, .address = 0x800C0770,
       .instruction = "blr",
       .notes = "Gives each copy of a duplicate character its own custom textures.\n"
                "Copies are numbered by batting order, separately for each team.\n"
                "Setup and file names:\n"
                "https://vicklessfalcon.github.io/msb_duplicate_textures/");
void DuplicateCharacterTextures(void)
{
    READ_GAME_REG(u32, file, 3);
    TextureRecord* records = (TextureRecord*)file;
    u32 caller = ((u32*)*(u32*)_sp)[1]; // the game's LR, saved in the game's own stack frame
    int count = *(u16*)file; // the count sits where the first record's index would be

    for (int i = 0; i < count; i++)
    {
        if (records[i].pixels != NULL)
            records[i].pixels = (u8*)file + (u32)records[i].pixels;
        if (records[i].tlut != NULL)
            records[i].tlut = (u8*)file + (u32)records[i].tlut;
        records[i + 1].index = i;
    }

    if (caller < SETUP_CHARACTER_MODEL_START || caller >= SETUP_CHARACTER_MODEL_END)
        return;

    FieldCharacter* characters = (FieldCharacter*)hugeAnimStruct.pool;
    for (int i = 0; i < HUGE_ANIM_OBJECT_COUNT; i++)
    {
        u32* modelData = characters[i].modelData;
        if ((s32)modelData >= 0 || modelData[0] != file) // not a RAM pointer, or another model
            continue;

        int marker = GetMarker(&characters[i]);
        for (int j = 0; marker != 0 && j < count; j++)
        {
            if (records[j].pixels != NULL && !PixelsAlreadyMarked(records, j))
                ((u8*)records[j].pixels)[MARKED_BYTE] += marker;
        }
        return;
    }
}
