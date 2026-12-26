#include "spinwin_audio_sample_catalog.h"

static const SpinWinAudioSampleLoad sample_loads[SPINWIN_AUDIO_SAMPLE_CATALOG_COUNT] = {
    {0x0040111Du, 0x0041F540u, 0x008EA5ACu, "Audio/BackAmb1.ogg", -2, 0x00000132u, 0u, 0u},
    {0x00401137u, 0x0041F52Cu, 0x008EA598u, "Audio/BackAmb2.ogg", -2, 0x00000132u, 0u, 0u},
    {0x00401151u, 0x0041F514u, 0x00425A14u, "Audio/ButtonFlash.ogg", -2, 0x00000130u, 0u, 0u},
    {0x0040116Bu, 0x0041F504u, 0x008EA5E4u, "Audio/Click.ogg", -2, 0x00000130u, 0u, 0u},
    {0x00401185u, 0x0041F4F0u, 0x008EA5BCu, "Audio/CountDone.ogg", -2, 0x00000130u, 0u, 0u},
    {0x0040119Fu, 0x0041F4DCu, 0x008EA5C4u, "Audio/CountLoop.ogg", -2, 0x00000132u, 0u, 0u},
    {0x004011B9u, 0x0041F4C8u, 0x008EA5B0u, "Audio/CountTick.ogg", -2, 0x00000130u, 0u, 0u},
    {0x004011D3u, 0x0041F4B8u, 0x008EA568u, "Audio/Dice1.ogg", -2, 0x00000130u, 0u, 0u},
    {0x004011EDu, 0x0041F4A8u, 0x008EA56Cu, "Audio/Dice2.ogg", -2, 0x00000130u, 0u, 0u},
    {0x00401207u, 0x0041F498u, 0x008EA578u, "Audio/Dice3.ogg", -2, 0x00000130u, 0u, 0u},
    {0x00401221u, 0x0041F484u, 0x008EA5D8u, "Audio/Fanfare.ogg", -2, 0x00000130u, 0u, 0u},
    {0x0040123Bu, 0x0041F470u, 0x008EA5CCu, "Audio/FlipCard.ogg", -2, 0x00000130u, 0u, 0u},
    {0x00401255u, 0x0041F454u, 0x008EA5B4u, "Audio/FUllBoardJingle.ogg", -2, 0x00000130u, 0u, 0u},
    {0x0040126Fu, 0x0041F440u, 0x008EA5B8u, "Audio/GameOver.ogg", -2, 0x00000130u, 0u, 0u},
    {0x00401289u, 0x0041F430u, 0x008EA564u, "Audio/Gun.ogg", -2, 0x00000130u, 0u, 0u},
    {0x004012A3u, 0x0041F418u, 0x008EA59Cu, "Audio/HorseApplause.ogg", -2, 0x00000130u, 0u, 0u},
    {0x004012BDu, 0x0041F404u, 0x008EA584u, "Audio/HorseGoal.ogg", -2, 0x00000130u, 0u, 0u},
    {0x004012D7u, 0x0041F3ECu, 0x004259CCu, "Audio/HorseLoop1.ogg", -2, 0x00000132u, 0u, 0u},
    {0x004012F1u, 0x0041F3D4u, 0x004259C4u, "Audio/HorseLoop2.ogg", -2, 0x00000132u, 0u, 0u},
    {0x0040130Bu, 0x0041F3C4u, 0x008EA5C0u, "Audio/Intro.ogg", -2, 0x00000130u, 0u, 0u},
    {0x00401325u, 0x0041F3B0u, 0x004259E8u, "Audio/Jingle01.ogg", -2, 0x00000130u, 0u, 0u},
    {0x0040133Fu, 0x0041F39Cu, 0x004259F4u, "Audio/Jingle02.ogg", -2, 0x00000130u, 0u, 0u},
    {0x00401359u, 0x0041F388u, 0x004259F0u, "Audio/Jingle03.ogg", -2, 0x00000130u, 0u, 0u},
    {0x00401373u, 0x0041F374u, 0x00425A00u, "Audio/Jingle04.ogg", -2, 0x00000130u, 0u, 0u},
    {0x0040138Du, 0x0041F360u, 0x004259FCu, "Audio/Jingle05.ogg", -2, 0x00000130u, 0u, 0u},
    {0x004013A7u, 0x0041F34Cu, 0x00425A08u, "Audio/Jingle06.ogg", -2, 0x00000130u, 0u, 0u},
    {0x004013C1u, 0x0041F338u, 0x00425A04u, "Audio/Jingle07.ogg", -2, 0x00000130u, 0u, 0u},
    {0x004013DBu, 0x0041F324u, 0x00425A0Cu, "Audio/Jingle08.ogg", -2, 0x00000130u, 0u, 0u},
    {0x004013F5u, 0x0041F310u, 0x00425A10u, "Audio/Jingle09.ogg", -2, 0x00000130u, 0u, 0u},
    {0x0040140Fu, 0x0041F2FCu, 0x008EA5D0u, "Audio/Jingle10a.ogg", -2, 0x00000130u, 0u, 0u},
    {0x00401429u, 0x0041F2E8u, 0x008EA5F0u, "Audio/Jingle10b.ogg", -2, 0x00000130u, 0u, 0u},
    {0x00401443u, 0x0041F2D4u, 0x008EA5E0u, "Audio/Jingle10c.ogg", -2, 0x00000130u, 0u, 0u},
    {0x0040145Du, 0x0041F2C0u, 0x004259F8u, "Audio/Jingle11.ogg", -2, 0x00000130u, 0u, 0u},
    {0x00401477u, 0x0041F2ACu, 0x008EA594u, "Audio/Ladder1.ogg", -2, 0x00000130u, 0u, 0u},
    {0x00401491u, 0x0041F298u, 0x008EA588u, "Audio/Ladder2.ogg", -2, 0x00000130u, 0u, 0u},
    {0x004014ABu, 0x0041F284u, 0x008EA580u, "Audio/Ladder3.ogg", -2, 0x00000130u, 0u, 0u},
    {0x004014C5u, 0x0041F270u, 0x008EA5F8u, "Audio/Ladder4.ogg", -2, 0x00000130u, 0u, 0u},
    {0x004014DFu, 0x0041F25Cu, 0x008EA5F4u, "Audio/Ladder5.ogg", -2, 0x00000130u, 0u, 0u},
    {0x004014F9u, 0x0041F244u, 0x008EA574u, "Audio/MemTableCombo.ogg", -2, 0x00000130u, 0u, 0u},
    {0x00401513u, 0x0041F22Cu, 0x008EA570u, "Audio/MemTableFlip.ogg", -2, 0x00000130u, 0u, 0u},
    {0x0040152Du, 0x0041F214u, 0x008EA5A0u, "Audio/MemTableNo.ogg", -2, 0x00000130u, 0u, 0u},
    {0x00401547u, 0x0041F200u, 0x008EA5DCu, "Audio/MenuClose.ogg", -2, 0x00000130u, 0u, 0u},
    {0x00401561u, 0x0041F1ECu, 0x008EA5D4u, "Audio/MenuOpen.ogg", -2, 0x00000130u, 0u, 0u},
    {0x0040157Bu, 0x0041F1D8u, 0x008EA5A4u, "Audio/Scratch.ogg", -2, 0x00000130u, 0u, 0u},
    {0x00401595u, 0x0041F1C8u, 0x008EA5ECu, "Audio/Slot1.ogg", -2, 0x00000130u, 0u, 0u},
    {0x004015AFu, 0x0041F1B8u, 0x004259B8u, "Audio/Slot2.ogg", -2, 0x00000132u, 0u, 0u},
    {0x004015C9u, 0x0041F1A8u, 0x004259BCu, "Audio/Slot3.ogg", -2, 0x00000130u, 0u, 0u},
    {0x004015E3u, 0x0041F198u, 0x004259D0u, "Audio/Spin1.ogg", -2, 0x00000130u, 0u, 0u},
    {0x004015FDu, 0x0041F188u, 0x004259D4u, "Audio/Spin2.ogg", -2, 0x00000130u, 0u, 0u},
    {0x00401617u, 0x0041F178u, 0x004259E0u, "Audio/Spin3.ogg", -2, 0x00000150u, 0u, 0u},
    {0x00401631u, 0x0041F164u, 0x004259B4u, "Audio/Success1.ogg", -2, 0x00000130u, 0u, 0u},
    {0x0040164Bu, 0x0041F150u, 0x004259B0u, "Audio/Success2.ogg", -2, 0x00000130u, 0u, 0u},
    {0x00401665u, 0x0041F13Cu, 0x004259C0u, "Audio/Success3.ogg", -2, 0x00000130u, 0u, 0u},
    {0x0040167Fu, 0x0041F12Cu, 0x008EA57Cu, "Audio/Tick.ogg", -2, 0x00000130u, 0u, 0u},
    {0x00401699u, 0x0041F114u, 0x008EA58Cu, "Audio/TrophyLoop.ogg", -2, 0x00000132u, 0u, 0u},
    {0x004016B3u, 0x0041F0FCu, 0x008EA5A8u, "Audio/TrophyPick.ogg", -2, 0x00000130u, 0u, 0u},
    {0x004016CDu, 0x0041F0E8u, 0x008EA55Cu, "Audio/TrophyPut.ogg", -2, 0x00000130u, 0u, 0u},
    {0x004016E7u, 0x0041F0D0u, 0x008EA5C8u, "Audio/TrophyReceive.ogg", -2, 0x00000130u, 0u, 0u},
    {0x00401701u, 0x0041F0B8u, 0x004259E4u, "Audio/TrophyTrash.ogg", -2, 0x00000130u, 0u, 0u},
    {0x0040171Bu, 0x0041F0A4u, 0x008EA5E8u, "Audio/Wrong1.ogg", -2, 0x00000130u, 0u, 0u},
    {0x00401735u, 0x0041F090u, 0x008EA590u, "Audio/Wrong2.ogg", -2, 0x00000130u, 0u, 0u},
    {0x0040174Fu, 0x0041F07Cu, 0x008EA560u, "Audio/X2Bonus.ogg", -2, 0x00000130u, 0u, 0u},
};

const SpinWinAudioSampleLoad *spinwin_audio_sample_load_at(size_t index)
{
    if (index >= SPINWIN_AUDIO_SAMPLE_CATALOG_COUNT)
        return NULL;
    return &sample_loads[index];
}

size_t spinwin_audio_sample_load_count(void)
{
    return SPINWIN_AUDIO_SAMPLE_CATALOG_COUNT;
}
