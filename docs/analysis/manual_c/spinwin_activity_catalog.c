#include "spinwin_activity_catalog.h"

#include <stddef.h>

static const SpinWinActivityInfo k_activities[] = {
    {
        "Game01", UINT32_C(0x00404C90), SPINWIN_ACTIVITY_MINIGAME,
        "Bonus Ladder",
        "CLIMB THE BONUS LADDER! CLICK YOUR LEFT MOUSE BUTTON WHEN A GREEN LAMP IS LIT TO WIN THE AMOUNT AND PROCEED UP THE LADDER. TOP PRIZE: 3100 CREDITS.",
        NULL, UINT32_C(0x00423A54), 0U, 1U
    },
    {
        "Game02", UINT32_C(0x00404F80), SPINWIN_ACTIVITY_MINIGAME,
        "Golden Star",
        "DO YOU FEEL LUCKY? PICK A NUMBER BETWEEN 1 - 16 AND SEE IF YOU CAN FIND THE GOLDEN STAR. THE PRIZE IS 100 CREDITS PER DOOR LEFT ON THE BOARD.",
        NULL, UINT32_C(0x00423AF0), 0U, 1U
    },
    {
        "Game03", UINT32_C(0x00405290), SPINWIN_ACTIVITY_MINIGAME,
        "Scratch Cards",
        "CLICK ON A BOX TO SCRATCH IT. FIND TWO NUMBERS OF THE SAME KIND TO WIN. PRIZES ARE: 10, 250, 1250, 2500 AND 5000 CREDITS.",
        NULL, UINT32_C(0x00423B84), 0U, 1U
    },
    {
        "Game04", UINT32_C(0x00405930), SPINWIN_ACTIVITY_MINIGAME,
        "Horse Race",
        "THE RACE IS ON ... CLICK ON A HORSE TO PLACE YOUR BET. A WINNING BET IS WORTH 4000 CREDITS, SECOND PLACE 750 CREDITS AND THIRD PLACE 250 CREDITS.",
        NULL, UINT32_C(0x00423C20), 0U, 1U
    },
    {
        "Game05", UINT32_C(0x00406180), SPINWIN_ACTIVITY_MINIGAME,
        "Question Quiz",
        "ANSWER THE QUESTION CORRECTLY AND WIN 2000 CREDITS.",
        NULL, UINT32_C(0x00423CA8), 0U, 1U
    },
    {
        "Game06", UINT32_C(0x004064A0), SPINWIN_ACTIVITY_MINIGAME,
        "Cherry Triple",
        "TRY YOUR LUCK IN CHERRY TRIPLE. YOU HAVE 5 PLAYS. CLICK ON THE SCORE TABLE TO START.",
        NULL, UINT32_C(0x00423D2C), 0U, 1U
    },
    {
        "Game07", UINT32_C(0x00406BA0), SPINWIN_ACTIVITY_MINIGAME,
        "Dice Game",
        "CLICK ON A QUESTION MARK TO ROLL A DICE. TOP PRIZE: 3600 CREDITS.",
        NULL, UINT32_C(0x00423D88), 0U, 1U
    },
    {
        "Game08", UINT32_C(0x00406F20), SPINWIN_ACTIVITY_MINIGAME,
        "Four Spades",
        "FIND THE 4 SPADES! THE SPADES ARE ALWAYS PLACED IN A HORIZONTAL OR VERTICAL ROW. THE PRIZE IS 150 CREDITS PER UNLIT BUTTON LEFT ON THE BOARD.",
        NULL, UINT32_C(0x00423DD0), 0U, 1U
    },
    {
        "Game09", UINT32_C(0x00407270), SPINWIN_ACTIVITY_SPIN_REWARD,
        "Spin Reward", NULL, NULL, 0U, 0U, 1U
    },
    {
        "Game10", UINT32_C(0x00407370), SPINWIN_ACTIVITY_BONUS_PRIZE_PICK,
        "Bonus Prize Pick",
        "CONGRATULATIONS! PICK A BONUS PRIZE!",
        NULL, UINT32_C(0x00423FD0), 0U, 0U
    },
    {
        "Game11", UINT32_C(0x00407480), SPINWIN_ACTIVITY_DOUBLE_PRIZE,
        "2x Prize Multiplier",
        "THE 2x ICON DOUBLES YOUR PRIZE THE NEXT GAME.",
        "YOU ALREADY OWN A 2x MULTIPLIER! THIS ROUND DIDN'T COST YOU A SPIN!",
        UINT32_C(0x00423F90), UINT32_C(0x00423F40), 1U
    },
    {
        "Game12", UINT32_C(0x004075A0), SPINWIN_ACTIVITY_MATCHING_DOORS,
        "Matching Doors",
        "FLIP TWO DOORS AND SEE IF THEY MATCH.",
        "FLIP TWO DOORS AND SEE IF THEY MATCH. WIN CREDITS, OR FIND THE +2 ICONS TO WIN EXTRA SPINS.",
        UINT32_C(0x00424084), UINT32_C(0x004240B4), 1U
    }
};

const SpinWinActivityInfo *spinwin_activity_catalog(size_t *count)
{
    if (count != NULL) {
        *count = sizeof(k_activities) / sizeof(k_activities[0]);
    }
    return k_activities;
}

const SpinWinActivityInfo *spinwin_activity_find(uint32_t game_number)
{
    if (game_number == 0U ||
        game_number > (uint32_t)(sizeof(k_activities) /
                                 sizeof(k_activities[0]))) {
        return NULL;
    }

    return &k_activities[game_number - 1U];
}
