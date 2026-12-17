#include <SDL.h>
#include <jni.h>
#include <cstdint>
#include <cstdio>
#include <csignal>
#include <string>
#include <unistd.h>
#include <fcntl.h>
#include <sys/ucontext.h>
#include <sys/types.h>
#include <limits.h>

extern "C" {
#include "host.h"
#include "win32hle.h"
}

extern "C" {
volatile uint32_t g_recomp_414320_entry_esp = 0;
volatile uint32_t g_recomp_414320_arg_dst = 0;
volatile uint32_t g_recomp_414320_arg_src = 0;
volatile uint32_t g_recomp_414320_arg_len = 0;
}

extern "C" {
volatile uint32_t g_recomp_402110_mode = 0;
volatile uint32_t g_recomp_402110_entry_esp = 0;
volatile uint32_t g_recomp_402110_arg0 = 0;
volatile uint32_t g_recomp_402110_arg1 = 0;
volatile uint32_t g_recomp_402110_arg2 = 0;
volatile uint32_t g_recomp_402110_loaded_ebx = 0;
volatile uint32_t g_recomp_402110_loaded_ebp = 0;
volatile uint32_t g_recomp_402110_search_esi = 0;
volatile uint32_t g_recomp_402110_record_edi = 0;
volatile uint32_t g_recomp_402110_first_copy_args[3] = {};
volatile uint32_t g_recomp_402110_second_copy_args[3] = {};
}

namespace {
char g_game_report_path[PATH_MAX] = {};
char g_private_report_path[PATH_MAX] = {};
volatile sig_atomic_t g_runtime_stage = 0;

const char* signal_name(int signal_number) {
    switch (signal_number) {
        case SIGSEGV: return "SIGSEGV";
        case SIGABRT: return "SIGABRT";
        case SIGBUS: return "SIGBUS";
        case SIGILL: return "SIGILL";
        case SIGFPE: return "SIGFPE";
        case SIGTRAP: return "SIGTRAP";
#ifdef SIGSYS
        case SIGSYS: return "SIGSYS";
#endif
        default: return "unknown fatal signal";
    }
}

const char* stage_name(sig_atomic_t stage) {
    switch (stage) {
        case 1: return "validate game arguments";
        case 2: return "change to game directory";
        case 3: return "initialize SDL";
        case 4: return "initialize Win32 HLE";
        case 5: return "open game display";
        case 6: return "load reconstructed executable";
        case 7: return "run reconstructed game";
        default: return "before runtime initialization";
    }
}

void write_text(int fd, const char* text) {
    if (!text) return;
    const char* end = text;
    while (*end) ++end;
    const char* current = text;
    size_t remaining = static_cast<size_t>(end - text);
    while (remaining > 0) {
        const ssize_t count = write(fd, current, remaining);
        if (count <= 0) return;
        current += count;
        remaining -= static_cast<size_t>(count);
    }
}

void write_number(int fd, int value) {
    char buffer[11];
    int position = static_cast<int>(sizeof(buffer));
    unsigned int magnitude = value < 0
        ? 0u - static_cast<unsigned int>(value)
        : static_cast<unsigned int>(value);
    do {
        buffer[--position] = static_cast<char>('0' + (magnitude % 10u));
        magnitude /= 10u;
    } while (magnitude != 0u);
    if (value < 0) buffer[--position] = '-';
    write(fd, buffer + position, sizeof(buffer) - static_cast<size_t>(position));
}

void write_hex(int fd, uint64_t value) {
    static const char digits[] = "0123456789abcdef";
    char buffer[16];
    for (int i = 15; i >= 0; --i) {
        buffer[i] = digits[value & 0xfu];
        value >>= 4;
    }
    write(fd, "0x", 2);
    write(fd, buffer, sizeof(buffer));
}

int open_report_file() {
    int fd = -1;
    if (g_game_report_path[0]) {
        fd = open(g_game_report_path, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644);
    }
    if (fd < 0 && g_private_report_path[0]) {
        fd = open(g_private_report_path, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0600);
    }
    return fd;
}

void append_startup_failure(const char* stage, const char* message) {
    const int fd = open_report_file();
    if (fd < 0) return;
    write_text(fd, "\n=== NATIVE STARTUP FAILURE ===\nStage: ");
    write_text(fd, stage);
    write_text(fd, "\nDetails: ");
    write_text(fd, message);
    write_text(fd, "\n");
    close(fd);
}

void fatal_signal_handler(int signal_number, siginfo_t* info, void* context) {
    const int fd = open_report_file();
    if (fd >= 0) {
        write_text(fd, "\n=== NATIVE CRASH ===\nSignal: ");
        write_text(fd, signal_name(signal_number));
        write_text(fd, " (");
        write_number(fd, signal_number);
        write_text(fd, ")\nLast runtime stage: ");
        write_text(fd, stage_name(g_runtime_stage));
        if (info) {
            write_text(fd, "\nSignal code: ");
            write_number(fd, info->si_code);
            write_text(fd, "\nFault address: ");
            write_hex(fd, reinterpret_cast<uintptr_t>(info->si_addr));
        }
        write_text(fd, "\nGuest memory base: ");
        write_hex(fd, static_cast<uint64_t>(g_mem_base));
        write_text(fd, "\nGuest function entry: ");
        write_hex(fd, g_cur_func);
        write_text(fd, "\nGuest caller function: ");
        write_hex(fd, g_cur_caller_func);
        write_text(fd, "\nLast guest copy call site: ");
        write_hex(fd, g_recomp_last_call_site);
        write_text(fd, "\nLast guest copy destination: ");
        write_hex(fd, g_recomp_last_call_args[0]);
        write_text(fd, "\nLast guest copy source: ");
        write_hex(fd, g_recomp_last_call_args[1]);
        write_text(fd, "\nLast guest copy length: ");
        write_hex(fd, g_recomp_last_call_args[2]);
        write_text(fd, "\nsub_00402110 mode: ");
        write_hex(fd, g_recomp_402110_mode);
        write_text(fd, "\nsub_00402110 entry ESP: ");
        write_hex(fd, g_recomp_402110_entry_esp);
        write_text(fd, "\nsub_00402110 incoming arg0: ");
        write_hex(fd, g_recomp_402110_arg0);
        write_text(fd, "\nsub_00402110 incoming arg1: ");
        write_hex(fd, g_recomp_402110_arg1);
        write_text(fd, "\nsub_00402110 incoming arg2: ");
        write_hex(fd, g_recomp_402110_arg2);
        write_text(fd, "\nsub_00402110 loaded EBX: ");
        write_hex(fd, g_recomp_402110_loaded_ebx);
        write_text(fd, "\nsub_00402110 loaded EBP: ");
        write_hex(fd, g_recomp_402110_loaded_ebp);
        write_text(fd, "\nsub_00402110 search ESI: ");
        write_hex(fd, g_recomp_402110_search_esi);
        write_text(fd, "\nsub_00402110 record EDI: ");
        write_hex(fd, g_recomp_402110_record_edi);
        write_text(fd, "\nsub_00402110 first copy args [dst,src,len]: ");
        write_hex(fd, g_recomp_402110_first_copy_args[0]);
        write_text(fd, ", ");
        write_hex(fd, g_recomp_402110_first_copy_args[1]);
        write_text(fd, ", ");
        write_hex(fd, g_recomp_402110_first_copy_args[2]);
        write_text(fd, "\nsub_00402110 second copy args [dst,src,len]: ");
        write_hex(fd, g_recomp_402110_second_copy_args[0]);
        write_text(fd, ", ");
        write_hex(fd, g_recomp_402110_second_copy_args[1]);
        write_text(fd, ", ");
        write_hex(fd, g_recomp_402110_second_copy_args[2]);
        write_text(fd, "\nsub_00414320 entry ESP: ");
        write_hex(fd, g_recomp_414320_entry_esp);
        write_text(fd, "\nsub_00414320 destination: ");
        write_hex(fd, g_recomp_414320_arg_dst);
        write_text(fd, "\nsub_00414320 source: ");
        write_hex(fd, g_recomp_414320_arg_src);
        write_text(fd, "\nsub_00414320 length: ");
        write_hex(fd, g_recomp_414320_arg_len);
        write_text(fd, "\nGuest EAX: ");
        write_hex(fd, g_eax);
        write_text(fd, "\nGuest ECX: ");
        write_hex(fd, g_ecx);
        write_text(fd, "\nGuest EDX: ");
        write_hex(fd, g_edx);
        write_text(fd, "\nGuest EBX: ");
        write_hex(fd, g_ebx);
        write_text(fd, "\nGuest ESP: ");
        write_hex(fd, g_esp);
        write_text(fd, "\nGuest EBP: ");
        write_hex(fd, g_ebp);
        write_text(fd, "\nGuest ESI: ");
        write_hex(fd, g_esi);
        write_text(fd, "\nGuest EDI: ");
        write_hex(fd, g_edi);
        if (info && g_mem_base) {
            const uintptr_t fault = reinterpret_cast<uintptr_t>(info->si_addr);
            const uintptr_t base = static_cast<uintptr_t>(g_mem_base);
            if (fault >= base && fault - base < 0x100000000ull) {
                write_text(fd, "\nGuest fault VA: ");
                write_hex(fd, static_cast<uint32_t>(fault - base));
            }
        }
        write_text(fd, "\nLast Win32 import: ");
        write_text(fd, g_cur_import ? g_cur_import : "(none)");
        write_text(fd, "\nLast DirectDraw operation: ");
        write_text(fd, hle_ddraw_last_operation());
        write_text(fd, "\nIndirect call history (caller -> target, oldest first):");
        const uint32_t calls = g_icall_count < 16u ? g_icall_count : 16u;
        const uint32_t end = g_icall_trace_idx;
        for (uint32_t i = 0; i < calls; ++i) {
            const uint32_t slot = (end - calls + i) & (ICALL_TRACE_SIZE - 1u);
            write_text(fd, "\n  ");
            write_hex(fd, g_icall_from[slot]);
            write_text(fd, " -> ");
            write_hex(fd, g_icall_trace[slot]);
        }
#if defined(__aarch64__)
        if (context) {
            const ucontext_t* machine = static_cast<const ucontext_t*>(context);
            write_text(fd, "\nProgram counter (PC): ");
            write_hex(fd, machine->uc_mcontext.pc);
            write_text(fd, "\nLink register (LR): ");
            write_hex(fd, machine->uc_mcontext.regs[30]);
            write_text(fd, "\nStack pointer (SP): ");
            write_hex(fd, machine->uc_mcontext.sp);
        }
#endif
        write_text(fd, "\n");
        fsync(fd);
        close(fd);
    }
    kill(getpid(), signal_number);
    _exit(128 + signal_number);
}

void install_crash_handlers() {
    struct sigaction action = {};
    sigemptyset(&action.sa_mask);
    action.sa_sigaction = fatal_signal_handler;
    action.sa_flags = SA_SIGINFO | SA_RESETHAND;
    const int signals[] = { SIGSEGV, SIGABRT, SIGBUS, SIGILL, SIGFPE, SIGTRAP
#ifdef SIGSYS
        , SIGSYS
#endif
    };
    for (int signal_number : signals) {
        sigaction(signal_number, &action, nullptr);
    }
}
} // namespace

/* Android RTS overlay buttons inject real Win32 virtual-key transitions.
 * VK and scan codes match the physical number-row keys. */
extern "C" JNIEXPORT void JNICALL
Java_com_arcadelab_spinwin_SDLGameActivity_nativeSendVirtualKey(
        JNIEnv*, jobject, jint vk, jint scan, jboolean down) {
    mach_enter();
    hle_input_key(down == JNI_TRUE, static_cast<uint32_t>(vk),
                  static_cast<uint32_t>(scan));
    mach_leave();
}

/* SDLActivity supplies the game directory and a private fallback report path. */
extern "C" int SDL_main(int argc, char** argv) {
    if (argc < 2 || !argv || !argv[1] || !argv[1][0]) {
        return 10;
    }

    const std::string gameDir(argv[1]);
    snprintf(g_game_report_path, sizeof(g_game_report_path),
             "%s/crash_report.txt", gameDir.c_str());
    if (argc >= 3 && argv[2] && argv[2][0]) {
        snprintf(g_private_report_path, sizeof(g_private_report_path), "%s", argv[2]);
    }

    install_crash_handlers();
    g_runtime_stage = 1;

    g_runtime_stage = 2;
    if (chdir(gameDir.c_str()) != 0) {
        append_startup_failure(stage_name(g_runtime_stage), "Could not change to the game folder.");
        return 11;
    }

    const std::string exePath = gameDir + "/SpinWin.exe";
    hle_set_drive('C', gameDir.c_str());

    g_runtime_stage = 3;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_GAMECONTROLLER) != 0) {
        append_startup_failure(stage_name(g_runtime_stage), SDL_GetError());
        return 12;
    }
#ifdef __ANDROID__
    SDL_StartTextInput();
#endif

    g_runtime_stage = 4;
    recomp_host_init();

    g_runtime_stage = 5;
    if (hle_screen_open("Spin & Win", 1, 0) != 0) {
        append_startup_failure(stage_name(g_runtime_stage), "The game display could not be opened.");
        SDL_Quit();
        return 13;
    }

    g_runtime_stage = 6;
    if (recomp_host_boot_permissive(exePath.c_str()) != 0) {
        append_startup_failure(stage_name(g_runtime_stage), "The reconstructed executable could not be started.");
        SDL_Quit();
        return 14;
    }

    g_runtime_stage = 7;
    const uint32_t result = recomp_host_run();
    if (result != 0) {
        append_startup_failure(stage_name(g_runtime_stage), "The game runtime returned a non-zero exit code.");
    }
    SDL_Quit();
    return static_cast<int>(result);
}
