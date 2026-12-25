# Spin & Win — Question Quiz data and initialization

> This note covers the Game05 callback at `0x00406180`. It reconstructs the full question table, random question selection, and randomized answer display order. It does not claim to reconstruct the separate input/answer-result transition yet.

## Question table layout

Game05 uses 62 question records beginning at virtual address `0x0041F7F4`. Each record occupies 0x100 bytes:

| Record offset | Contents |
|---:|---|
| +0x00 | Question text, NUL-terminated |
| +0x40 | Answer slot 0, NUL-terminated |
| +0x80 | Answer slot 1, NUL-terminated |
| +0xC0 | Answer slot 2, NUL-terminated |

For zero-based question index `i`, its record begins at:

`0x0041F7F4 + i * 0x100`

The final record is index 61 at `0x004234F4`. The selected question address is calculated from the object's saved index at object offset `+0xBC`.

The question callback computes the address of the question string directly, searches for its NUL terminator, and passes the copied string to the text-measure/draw helpers. Answer strings are addressed from the first answer slot at `0x0041F834`, using 64-byte slot spacing and four slots per record (the first slot in each record is the question string). The selected source answer is then read from the randomized order array at object offsets `+0xC0`, `+0xC4`, and `+0xC8`.

The complete 62 question/answer records are extracted into [spinwin_quiz_data.c](manual_c/spinwin_quiz_data.c). Each record also retains its exact original question-string VA in the C metadata.

## Selecting a question

During event-0 initialization, the callback obtains a random floating-point value, multiplies it by the double constant `61.99` at `0x0041D378`, and passes the result to `sub_004142EC`.

That helper sets the x87 rounding-control bits to truncate toward zero for the `FISTP` operation, then restores the previous control word. Since the random value is nonnegative, the resulting question index is the truncated product:

`question_index = trunc(random_unit * 61.99)`

The resulting range is 0 through 61, matching the 62 available records. The callback stores this value at the game's object offset `+0xBC`.

## Randomizing the answer order

The callback initializes three DWORD slots at object offsets `+0xC0`, `+0xC4`, and `+0xC8` to:

`[0, 1, 2]`

It then performs 32 iterations. In each iteration it obtains two independent random values, multiplies each by the double constant `2.99` at `0x0041D370`, truncates them through the same helper, and swaps the corresponding answer-slot values.

The pseudocode is:

```c
uint32_t order[3] = {0, 1, 2};

for (unsigned i = 0; i < 32; ++i) {
    unsigned a = (unsigned)trunc(random_unit() * 2.99);
    unsigned b = (unsigned)trunc(random_unit() * 2.99);
    swap(order[a], order[b]);
}
```

The order array is therefore a permutation of the three source answer slots. It is not a sort and does not change the source question record. The drawing path uses each stored slot value to select which answer string is drawn at each of the three on-screen answer positions.

The C extraction accepts the 32 generated swap pairs as input so that the original sequence of swaps can be reproduced and tested independently of the host random-number generator.

## Answer selection and correctness

The event-2 callback also handles the answer click when the global interaction gate `0x008EACE0` is zero. It iterates the three display positions, computes each answer hit rectangle, draws the answer string selected by the shuffled source-index array, and checks the shared mouse/object hit-test helpers.

When an answer is clicked:

1. The clicked display position `edi` is stored at object offset `+0xB8`.
2. The callback reads the source-answer index from `order[edi]` at object offset `+0xC0 + 4*edi`.
3. It compares that source index with zero. The first source answer in each PE record is the correct answer.
4. On a correct answer, it sets the quiz result phase at object offset `+0x7C` to `1.0f`, adds `0x7D0` (2,000) to the bonus-credit accumulator at `0x008EAD08`, and plays the correct-answer sound.
5. On a wrong answer, it sets the result phase to `2.0f`, awards no credits, and plays the incorrect-answer sound.
6. Both click outcomes call the shared object completion/phase routine at `0x00404370`.

The display position and source-answer index are different pieces of state. Since the three choices are shuffled, the clicked visual position must be translated through the order array before checking correctness. The C helper preserves both values in its result structure.

The event-0 path selects the question, resets the selected-answer marker at object offset `+0xB8` to `-1`, resets the shared game-selection global `0x008EAC3C` to `-1`, displays the instruction message, and shuffles the three answer slots. Event 2 draws the question/answers and performs the gated click handling described above.

## Readable C module

- [spinwin_quiz_data.h](manual_c/spinwin_quiz_data.h)
- [spinwin_quiz_data.c](manual_c/spinwin_quiz_data.c)
- [test_spinwin_quiz_data.c](manual_c/test_spinwin_quiz_data.c)

The module provides all 62 source records, lookup by index, the 61.99 question-index conversion, the original 32-pair answer-order shuffle, and answer-click resolution through the randomized source-slot order. The resolver returns the selected visual position, underlying source answer, correctness, result phase (1.0 correct / 2.0 wrong), and credit award (2,000 / 0).

The strict C11 test checks every original address and string bound, the intentionally empty third answer in record 38, question-index limits, a deterministic 32-swap permutation, all six answer permutations at every clicked position, and invalid-order handling. The result covers the quiz data/display/correctness core; text drawing, hit testing, sound and object scheduling are still owned by the original callback.

This is a standalone analysis component. It does not change the instruction-level Android runtime.
