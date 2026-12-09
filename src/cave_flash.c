#include "../include/constants/maps.h"
#include "../include/constants/save_arrays.h"
#include "../include/local_field_data.h"
#include "../include/script.h"

extern void LONG_CALL FieldWarp_Entrance(FieldSystem *, int, int, int, int, int);
extern void LONG_CALL FieldWarp_Transition(FieldSystem *, int, int, int, int, int, int);
extern void *LONG_CALL FieldWarp_Panel(FieldSystem *, int, int);
extern int LONG_CALL CutAnimation_GetFacing(FIELD_PLAYER_AVATAR *);

// The outdoor warps keep their original destination anchors. The anchors also
// serve the reverse trip, so the entrance script runs before the native warp.
static BOOL StartCaveFlashScript(FieldSystem *field, int map, int warp, int direction)
{
    int source = field->location->mapId;
    if (!((source == MAP_R31 && map == MAP_D42R0102 && warp == 0)
        || (source == MAP_R45 && map == MAP_D42R0101 && warp == 1)
        || (source == MAP_R46 && map == MAP_D42R0102 && warp == 2)
        || (source == MAP_R10 && map == MAP_D05R0101 && warp == 1)
        || (source == MAP_R10R0101 && map == MAP_D05R0101 && warp == 0)))
        return FALSE;

    EventSet_Script(field, 10019, NULL); // Shared field-move bank, slot 19.
    *GetVarPointer(field, 0x8000) = map;
    *GetVarPointer(field, 0x8001) = warp;
    *GetVarPointer(field, 0x8002) = direction;
    return TRUE;
}

void CaveFlash_Entrance(FieldSystem *field, int map, int warp, int x, int z, int direction)
{
    if (!StartCaveFlashScript(field, map, warp, direction))
        FieldWarp_Entrance(field, map, warp, x, z, direction);
}

void CaveFlash_Transition(FieldSystem *field, int map, int warp, int x, int z, int direction, int type)
{
    if (!StartCaveFlashScript(field, map, warp, direction))
        FieldWarp_Transition(field, map, warp, x, z, direction, type);
}

void *CaveFlash_Panel(FieldSystem *field, int map, int warp)
{
    if (StartCaveFlashScript(field, map, warp, CutAnimation_GetFacing(field->playerAvatar)))
        return field->taskman;
    return FieldWarp_Panel(field, map, warp);
}

static BOOL InSameDarkCave(int from, int to)
{
    return ((from == MAP_D42R0101 || from == MAP_D42R0102)
         && (to == MAP_D42R0101 || to == MAP_D42R0102))
        || ((from == MAP_D05R0101 || from == MAP_D05R0102)
         && (to == MAP_D05R0101 || to == MAP_D05R0102));
}

u32 CaveFlash_MapWeather(FieldSystem *field, u32 map)
{
    enum { WEATHER_DARK_CAVE = 11, WEATHER_FLASH = 12 };
    u32 weather = Fsys_GetWeather_HandleDiamondDust(field, map);
    if (weather == WEATHER_DARK_CAVE) {
        LocalFieldData *local = SaveArray_Get(field->savedata, SAVE_LOCAL_FIELD_DATA);
        if (local->weather == WEATHER_FLASH
            && InSameDarkCave(local->previousPosition.mapId, map))
            return WEATHER_FLASH;
    }
    return weather;
}
