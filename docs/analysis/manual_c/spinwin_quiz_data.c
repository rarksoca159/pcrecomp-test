#include "spinwin_quiz_data.h"

#include <math.h>
#include <stddef.h>

static const SpinWinQuizQuestion k_questions[SPINWIN_QUIZ_QUESTION_COUNT] = {
    {UINT32_C(0x0041F7F4), "Which planet in our solar system is the hottest?", {"Venus", "Pluto", "Saturn"}},
    {UINT32_C(0x0041F8F4), "Which planet in our solar system is the largest?", {"Jupiter", "Saturn", "Mercury"}},
    {UINT32_C(0x0041F9F4), "Which planet is closest to our sun?", {"Mercury", "Mars", "Venus"}},
    {UINT32_C(0x0041FAF4), "How many bones does an adult human body contain?", {"206", "209", "216"}},
    {UINT32_C(0x0041FBF4), "Which is the largest muscle in the human body?", {"Gluteus Maximus", "Pectoralis Major", "Vastus Lateralis"}},
    {UINT32_C(0x0041FCF4), "How many calories does 1 gram of fat consist?", {"9", "7", "4"}},
    {UINT32_C(0x0041FDF4), "What is the maximum lifespan of a parrot?", {"80 years or more", "40 years or more", "20 years or more"}},
    {UINT32_C(0x0041FEF4), "What is the average lifespan of a Siberian hamster?", {"2-3 years", "0.5 - 1 year", "1-2 years"}},
    {UINT32_C(0x0041FFF4), "Where do chinchillas have their origin?", {"South America", "Australia", "South Africa"}},
    {UINT32_C(0x004200F4), "What is the average weight of a Siberian male tiger?", {"245 kg / 540 lbs", "190 kg / 420 lbs", "360 kg / 790 lbs"}},
    {UINT32_C(0x004201F4), "What is the capital city of Brazil?", {"Brasilia", "Sao Paulo", "Salvador"}},
    {UINT32_C(0x004202F4), "What is the capital city of Sweden?", {"Stockholm", "Malmoe", "Oslo"}},
    {UINT32_C(0x004203F4), "What is the capital city of Australia?", {"Canberra", "Sydney", "Melbourne"}},
    {UINT32_C(0x004204F4), "What is the capital city of the Czech Republic?", {"Prague", "Lefkosia", "Malabo"}},
    {UINT32_C(0x004205F4), "What is the capital city of Malta?", {"Valletta", "Majuro", "Bamako"}},
    {UINT32_C(0x004206F4), "What is the capital city of Morocco?", {"Rabat", "Windhoek", "Riga"}},
    {UINT32_C(0x004207F4), "What is the capital city of New Zealand?", {"Wellington", "Lima", "Luxembourg"}},
    {UINT32_C(0x004208F4), "What is the capital city of Ukraine?", {"Kiev", "Moscow", "Vilnius"}},
    {UINT32_C(0x004209F4), "What is the capital city of Mexico?", {"Mexico City", "New Mexico", "Mexicana"}},
    {UINT32_C(0x00420AF4), "What is the capital city of Uruguay?", {"Montevideo", "Montenegro", "Monte Carlo"}},
    {UINT32_C(0x00420BF4), "What is the capital city of Taiwan?", {"Taipei", "Bangkok", "Hanoi"}},
    {UINT32_C(0x00420CF4), "What is the capital city of Malaysia?", {"Kuala Lumpur", "Ulaan Baatar", "Abuja"}},
    {UINT32_C(0x00420DF4), "What is the capital city of Argentina?", {"Buenos Aires", "Bahia Blanca", "Cordoba"}},
    {UINT32_C(0x00420EF4), "What is the capital city of Bahamas?", {"Nassau", "Baku", "Quito"}},
    {UINT32_C(0x00420FF4), "What is the capital city of Israel?", {"Jerusalem", "Nazareth", "Eilat"}},
    {UINT32_C(0x004210F4), "What is the capital city of Portugal?", {"Lisbon", "Madrid", "Rio Tinto"}},
    {UINT32_C(0x004211F4), "What is the 'G' in GMT stands for...", {"Greenwich", "Greentown", "Great"}},
    {UINT32_C(0x004212F4), "What year did IBM show their first PC?", {"1981", "1973", "1977"}},
    {UINT32_C(0x004213F4), "The world's heaviest man weighed around...", {"630 kg / 1386 lbs", "445 kg / 979 lbs", "392 kg / 862 lbs"}},
    {UINT32_C(0x004214F4), "The first Color TV transmission was presented in...", {"1928", "1923", "1936"}},
    {UINT32_C(0x004215F4), "What is the name of the world's hottest spice?", {"Savina Habanero", "Cayenne", "Jalapeno"}},
    {UINT32_C(0x004216F4), "The best selling orchestral soundtrack album of the 90's was...", {"Titanic", "Braveheart", "The Rock"}},
    {UINT32_C(0x004217F4), "Who directed the 1989 version of Batman the movie?", {"Tim Burton", "Steven Spielberg", "George Lucas"}},
    {UINT32_C(0x004218F4), "Which was Arnold Schwarzeneggers first movie?", {"Hercules in N.Y", "Commando", "Terminator"}},
    {UINT32_C(0x004219F4), "Which snake is the longest?", {"Python", "Cobra", "Boa"}},
    {UINT32_C(0x00421AF4), "Our sun is best described as a...", {"Star", "Moon", "Planet"}},
    {UINT32_C(0x00421BF4), "An atheist doesn't...", {"Believe in God", "Eat vegetables", "Stand loud noise"}},
    {UINT32_C(0x00421CF4), "A person who claims to read minds is...", {"Telepathic", "Nostalgic", "Sympathetic"}},
    {UINT32_C(0x00421DF4), "Where were hieroglyphs used?", {"Egypt", "Greece", ""}},
    {UINT32_C(0x00421EF4), "How did Bond want his Martini?", {"Shaken, not stirred", "With an olive", "Ice cold"}},
    {UINT32_C(0x00421FF4), "Who played James Bond in the first movie 'Dr No'?", {"Sean Connery", "Timothy Dalton", "Roger Moore"}},
    {UINT32_C(0x004220F4), "Who invented the dynamite?", {"Nobel", "Einstein", "Edison"}},
    {UINT32_C(0x004221F4), "A person with hypochondria believes he is...", {"Sick", "Drunk", "Intelligent"}},
    {UINT32_C(0x004222F4), "Pluto is...", {"Smaller than Saturn", "Larger than Saturn", "Donald's dog"}},
    {UINT32_C(0x004223F4), "What is the key ingredient in aioli?", {"Garlic", "Rye", "Pepper"}},
    {UINT32_C(0x004224F4), "An insect has...", {"6 legs", "8 legs", "4 legs"}},
    {UINT32_C(0x004225F4), "World War One begun...", {"1914", "1911", "1917"}},
    {UINT32_C(0x004226F4), "What is the top speed of a running giraffe?", {"30 miles/h (50 kph)", "15 miles/h (25 kph)", "45 miles/h (75 kph)"}},
    {UINT32_C(0x004227F4), "What was the name of Luke Skywalker's sister?", {"Leia", "Linda", "Lisa"}},
    {UINT32_C(0x004228F4), "What colour is a ruby?", {"Red", "Green", "Blue"}},
    {UINT32_C(0x004229F4), "The pig from Winnie the Pooh is called...", {"Piglet", "Miss Piggy", "Little Pig"}},
    {UINT32_C(0x00422AF4), "The boomerang has its origin in...", {"Australia", "Asia", "Europe"}},
    {UINT32_C(0x00422BF4), "What is the name of our galaxy?", {"Milky Way", "Tellus", "Cassiopeia"}},
    {UINT32_C(0x00422CF4), "The sum of a standard dices opposite sides is always...", {"7", "6", "8"}},
    {UINT32_C(0x00422DF4), "How many pins are used on the lane in bowling?", {"10", "6", "8"}},
    {UINT32_C(0x00422EF4), "The Barbie doll was introduced...", {"1959", "1949", "1939"}},
    {UINT32_C(0x00422FF4), "The novel Robinson Crusoe was written by...", {"Daniel Defoe", "Mark Defoe", "Henry Defoe"}},
    {UINT32_C(0x004230F4), "A poodle is a kind of...", {"Dog", "Cat", "Bird"}},
    {UINT32_C(0x004231F4), "Acupuncture has its origin in...", {"China", "Japan", "Korea"}},
    {UINT32_C(0x004232F4), "Carpe...", {"Diem", "Dior", "Dear"}},
    {UINT32_C(0x004233F4), "How many teeth does an average human adult have?", {"32", "30", "28"}},
    {UINT32_C(0x004234F4), "Bile is secreted by the...", {"Liver", "Kidneys", "Spleen"}}
};

const SpinWinQuizQuestion *spinwin_quiz_questions(size_t *count)
{
    if (count != NULL) {
        *count = SPINWIN_QUIZ_QUESTION_COUNT;
    }
    return k_questions;
}

const SpinWinQuizQuestion *spinwin_quiz_question(uint32_t index)
{
    if (index >= SPINWIN_QUIZ_QUESTION_COUNT) {
        return NULL;
    }
    return &k_questions[index];
}

SpinWinQuizResult spinwin_quiz_select_index(
    double random_unit,
    uint32_t *question_index)
{
    double selected;

    if (question_index == NULL) {
        return SPINWIN_QUIZ_INVALID_ARGUMENT;
    }
    if (!isfinite(random_unit) || random_unit < 0.0 || random_unit >= 1.0) {
        return SPINWIN_QUIZ_OUT_OF_RANGE;
    }

    selected = random_unit * 61.99;
    *question_index = (uint32_t)selected;
    if (*question_index >= SPINWIN_QUIZ_QUESTION_COUNT) {
        return SPINWIN_QUIZ_OUT_OF_RANGE;
    }
    return SPINWIN_QUIZ_OK;
}

SpinWinQuizResult spinwin_quiz_build_answer_order(
    const uint8_t swap_left[SPINWIN_QUIZ_SWAP_COUNT],
    const uint8_t swap_right[SPINWIN_QUIZ_SWAP_COUNT],
    uint8_t display_order[SPINWIN_QUIZ_ANSWER_COUNT])
{
    uint32_t i;

    if (swap_left == NULL || swap_right == NULL || display_order == NULL) {
        return SPINWIN_QUIZ_INVALID_ARGUMENT;
    }

    display_order[0] = 0U;
    display_order[1] = 1U;
    display_order[2] = 2U;

    for (i = 0U; i < SPINWIN_QUIZ_SWAP_COUNT; ++i) {
        uint8_t left = swap_left[i];
        uint8_t right = swap_right[i];
        uint8_t temporary;

        if (left >= SPINWIN_QUIZ_ANSWER_COUNT ||
            right >= SPINWIN_QUIZ_ANSWER_COUNT) {
            return SPINWIN_QUIZ_INVALID_SWAP;
        }

        temporary = display_order[left];
        display_order[left] = display_order[right];
        display_order[right] = temporary;
    }

    return SPINWIN_QUIZ_OK;
}

SpinWinQuizResult spinwin_quiz_resolve_answer(
    const uint8_t display_order[SPINWIN_QUIZ_ANSWER_COUNT],
    uint32_t selected_display_index,
    SpinWinQuizAnswerResolution *resolution)
{
    uint8_t seen = 0U;
    uint32_t i;
    SpinWinQuizAnswerResolution resolved;

    if (display_order == NULL || resolution == NULL) {
        return SPINWIN_QUIZ_INVALID_ARGUMENT;
    }
    if (selected_display_index >= SPINWIN_QUIZ_ANSWER_COUNT) {
        return SPINWIN_QUIZ_OUT_OF_RANGE;
    }

    for (i = 0U; i < SPINWIN_QUIZ_ANSWER_COUNT; ++i) {
        uint8_t source_index = display_order[i];

        if (source_index >= SPINWIN_QUIZ_ANSWER_COUNT ||
            (seen & (uint8_t)(1U << source_index)) != 0U) {
            return SPINWIN_QUIZ_INVALID_ANSWER_ORDER;
        }
        seen = (uint8_t)(seen | (uint8_t)(1U << source_index));
    }

    resolved.selected_display_index = (uint8_t)selected_display_index;
    resolved.selected_source_index = display_order[selected_display_index];
    resolved.is_correct = (uint8_t)(resolved.selected_source_index == 0U);
    resolved.result_phase = resolved.is_correct != 0U ? 1.0F : 2.0F;
    resolved.bonus_credit_award =
        resolved.is_correct != 0U ? UINT32_C(2000) : UINT32_C(0);

    *resolution = resolved;
    return SPINWIN_QUIZ_OK;
}
