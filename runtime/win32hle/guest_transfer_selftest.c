/*
 * guest_transfer_selftest.c - a non-local guest transfer through nested
 * hle_call_guest() wrappers, using the same RECOMP_EH landing-pad macros
 * emitted by the lifter for C++ catch continuations.
 */
#define RECOMP_GENERATED_CODE
#define _GNU_SOURCE
#include <stdint.h>
#include <stdio.h>
#include "win32hle.h"

extern int hle_debug_machine_depth(void);

#define OUTER_VA        0x00400800u
#define TARGET_VA       0x00401000u
#define BRIDGE_VA       0x00402000u
#define LEAF_VA         0x00403000u
#define RESUME_VA       0x00401020u
#define TARGET_RETURN   0x13572468u
#define OUTER_RETURN    0x11223344u
#define TRANSFER_EAX    0x24681357u
#define TRANSFER_EBP    0xBEEF1234u

static int fails;
static int outer_calls;
static int bridge_calls;
static int leaf_calls;
static int resumed;
static uint32_t target_entry_esp;
static uint32_t target_resume_esp;
static recomp_ehframe_t bridge_frame;

static void check(const char *name, int condition) {
    if (condition) printf("ok    %s\n", name);
    else { printf("FAIL  %s\n", name); fails++; }
}

static void leaf_guest(void) {
    uint32_t _cf = 0, _flag_a = 0, _flag_b = 0, _flag_k = FK_NONE;
    RECOMP_ENTER(LEAF_VA);
    leaf_calls++;

    /* Emulate the guest registers prepared by the unwind dispatcher. */
    g_esp = target_resume_esp;
    g_ebp = TRANSFER_EBP;
    g_eax = TRANSFER_EAX;

    recomp_ehframe_t *owner = recomp_eh_owner(target_resume_esp);
    if (!owner || owner->func != TARGET_VA) {
        check("guest ESP selects the target landing pad", 0);
        g_esp += 4;
        return;
    }
    recomp_eh_resume(owner, RESUME_VA);
    /* Not reached: recomp_eh_resume performs a host-stack longjmp. */
    g_esp += 4;
}

static void bridge_guest(void) {
    uint32_t _cf = 0, _flag_a = 0, _flag_b = 0, _flag_k = FK_NONE;
    RECOMP_ENTER(BRIDGE_VA);
    bridge_calls++;

    /* This guest frame is itself entered through a second nested
     * hle_call_guest(). Its host depth is three: outer, target, bridge. */
    bridge_frame.entry_esp = g_esp;
    bridge_frame.func = BRIDGE_VA;
    recomp_eh_push(&bridge_frame);

    (void)hle_call_guest(LEAF_VA, 0, NULL);
    recomp_eh_pop(&bridge_frame);
    check("leaf guest call returned only by transfer", 0);
    g_esp += 4;
    RECOMP_REGS_OUT();
    return;
}

static void target_guest(void) {
    uint32_t _cf = 0, _flag_a = 0, _flag_b = 0, _flag_k = FK_NONE;
    uint32_t _itail_tgt = 0;
    RECOMP_ENTER(TARGET_VA);
    RECOMP_EH_ENTER();

    target_entry_esp = g_esp;
    target_resume_esp = target_entry_esp - 2u;

    (void)hle_call_guest(BRIDGE_VA, 0, NULL);
    check("nested bridge guest call returned only by transfer", 0);
    goto done;

L_TARGET_RESUME:
    resumed = 1;
    check("transfer reached the requested guest continuation", 1);
    check("target EAX was retained", g_eax == TRANSFER_EAX);
    check("target EBP was retained", g_ebp == TRANSFER_EBP);
    check("target ESP was retained", g_esp == target_resume_esp);
    check("current guest function was restored", g_cur_func == TARGET_VA);
    check("machine depth restored to the target's nested depth",
          hle_debug_machine_depth() == 2);

    /* At a lower guest ESP the bridge frame would win if it had not been
     * discarded by recomp_eh_resume(). */
    recomp_ehframe_t *owner = recomp_eh_owner(target_entry_esp - 12u);
    check("intervening nested guest EH frame was discarded",
          owner && owner->func == TARGET_VA);
    goto done;

done:
    RECOMP_EH_LEAVE();
    g_esp = target_entry_esp + 4u;
    g_eax = TARGET_RETURN;
    RECOMP_REGS_OUT();
    return;

_ljump:
    switch (_itail_tgt) {
        case RESUME_VA: goto L_TARGET_RESUME;
        default:
            check("longjmp selected a known guest continuation", 0);
            goto done;
    }
}

static void outer_guest(void) {
    uint32_t _cf = 0, _flag_a = 0, _flag_b = 0, _flag_k = FK_NONE;
    RECOMP_ENTER(OUTER_VA);
    outer_calls++;
    uint32_t target_result = hle_call_guest(TARGET_VA, 0, NULL);
    g_eax = target_result == TARGET_RETURN ? OUTER_RETURN : 0;
    RECOMP_REGS_OUT();
    return;
}

const recomp_dispatch_entry_t recomp_dispatch_table[] = {
    { OUTER_VA, outer_guest },
    { TARGET_VA, target_guest },
    { BRIDGE_VA, bridge_guest },
    { LEAF_VA, leaf_guest }
};
const uint32_t recomp_dispatch_count = 4;

int main(void) {
    hle_mem_init();
    uint32_t result = hle_call_guest(OUTER_VA, 0, NULL);

    check("outer guest was entered exactly once", outer_calls == 1);
    check("bridge guest was entered exactly once", bridge_calls == 1);
    check("leaf guest was entered exactly once", leaf_calls == 1);
    check("target landing pad ran", resumed == 1);
    check("outer guest returned its own result", result == OUTER_RETURN);
    check("machine depth returned to zero", hle_debug_machine_depth() == 0);
    check("no guest EH frames remained registered",
          recomp_eh_owner(target_entry_esp - 12u) == NULL);

    if (!fails) printf("guest_transfer_selftest: all checks passed\n");
    else printf("guest_transfer_selftest: %d failure(s)\n", fails);
    return fails != 0;
}
