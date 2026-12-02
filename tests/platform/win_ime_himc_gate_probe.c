// bug577（DevDesk）Windows HIMC 共享门探针——linux_ime_cursor_probe.c 的 Win 对位。
// 防的事故：默认 HIMC 线程级共享（实测 A 窗 ImmSetCompositionWindow 后经 B 窗
// ImmGetCompositionWindow 读回 A 的锚），多窗并开时后台窗的锚点更新把共享
// COMPOSITIONFORM 覆写成自己的客户区坐标，IME 为聚焦窗定位候选窗 → 候选窗
// 画到窗外/不跟光标（DevDesk 主窗+记事本窗 need263 起 3 轮值修复未愈的根因）。
// 修复契约（ime_bridge.c）：①非聚焦窗 apply 一律不写共享 HIMC（GetFocus 门）；
// ②WM_IME_SETCONTEXT 激活时 reapply 本窗缓存锚。本探针端到端驱动真 Win32 IMM：
// 任一断言失败以非零退出码 raise（不 print-过）。删掉 GetFocus 门或 SETCONTEXT
// reapply，本探针必红。
// 构建运行（standalone，无 CMake 依赖）：
//   gcc tests/platform/win_ime_himc_gate_probe.c core/platform/ime_bridge.c \
//       -Icore -I3rd/glfw/include -limm32 -o /tmp/probe.exe（需提供 glfw 符号，
//       真实 GLFW 链接或测试 shim 皆可——探针只用 glfwInit/glfwWindowHint/
//       glfwCreateWindow/glfwGetWin32Window/glfwFocusWindow/glfwDestroyWindow/
//       glfwTerminate 公共 API）
// 注：ime_bridge 的 bug245 诊断 sink 会落 DEVDESK_DATA_ROOT（缺省 %USERPROFILE%
// \DevDesk\logs\ime-trace.log）；跑探针前建议把 DEVDESK_DATA_ROOT 指到临时目录，
// 免得往用户诊断日志里追加探针 session。
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

#include "core/platform/ime_bridge.h"

#include <windows.h>
#include <imm.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void pump_messages(void) {
    MSG msg;
    int guard = 0;
    while (guard++ < 64 && PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
}

/* 读共享 HIMC 的 COMPOSITIONFORM（经由任一窗句柄——本探针的存在意义就是
   证明它读到的是同一条共享状态，而非 per-window 状态）。 */
static int read_shared_form(HWND window, COMPOSITIONFORM* out) {
    HIMC himc = ImmGetContext(window);
    if (himc == 0) {
        fprintf(stderr, "FAIL: ImmGetContext 返回 NULL（无 IMM 环境）\n");
        return 0;
    }
    const BOOL ok = ImmGetCompositionWindow(himc, out);
    ImmReleaseContext(window, himc);
    if (!ok) {
        fprintf(stderr, "FAIL: ImmGetCompositionWindow 失败 %lu\n", GetLastError());
        return 0;
    }
    return 1;
}

static int form_at(const COMPOSITIONFORM* form, LONG expectedStyle, LONG x, LONG y, const char* what) {
    if (form->dwStyle != (DWORD)expectedStyle || form->ptCurrentPos.x != x || form->ptCurrentPos.y != y) {
        fprintf(stderr,
                "FAIL[%s]: 期望 CFS_POINT@(%ld,%ld) 实读 style=%lu pos=(%ld,%ld)\n",
                what, x, y, form->dwStyle,
                form->ptCurrentPos.x, form->ptCurrentPos.y);
        return 0;
    }
    return 1;
}

int main(void) {
    if (!glfwInit()) {
        fprintf(stderr, "FAIL: glfwInit\n");
        return 2;
    }
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    GLFWwindow* a = glfwCreateWindow(640, 480, "ime gate probe A", NULL, NULL);
    GLFWwindow* b = glfwCreateWindow(640, 480, "ime gate probe B", NULL, NULL);
    if (a == NULL || b == NULL) {
        fprintf(stderr, "FAIL: glfwCreateWindow\n");
        return 2;
    }
    HWND hwndA = glfwGetWin32Window(a);
    HWND hwndB = glfwGetWin32Window(b);
    eui_ime_install_message_filter(a);
    eui_ime_install_message_filter(b);

    COMPOSITIONFORM form;
    memset(&form, 0, sizeof(form));

    /* 前置：两个窗共用同一条默认 HIMC（这是本缺陷的物理基础，也顺带守卫它）。 */
    HIMC himcA = ImmGetContext(hwndA);
    HIMC himcB = ImmGetContext(hwndB);
    if (himcA == 0 || himcB == 0 || himcA != himcB) {
        fprintf(stderr, "FAIL: 前置不成立（HIMC 非共享或不可用 himcA=%p himcB=%p）\n",
                (void*)himcA, (void*)himcB);
        return 3;
    }
    ImmReleaseContext(hwndA, himcA);
    ImmReleaseContext(hwndB, himcB);

    /* 场景 1：聚焦 A，A 下发锚点 → 共享 FORM 必须是 A 的锚（CFS_POINT 锚线=y+height）。 */
    glfwFocusWindow(a);
    pump_messages();
    eui_ime_set_cursor_rect_with_font(a, 300.0, 200.0, 20.0, 24.0, 24.0);
    if (!read_shared_form(hwndA, &form) || !form_at(&form, CFS_POINT, 300, 224, "聚焦窗锚点已写")) {
        return 4;
    }

    /* 场景 2（bug577 本体）：B 未聚焦时下发锚点 → 共享 FORM 必须保持 A 的锚。
       修复缺失时这里读到 B 的 (800,624) = 后台窗覆写 = 候选窗串窗根因 → 红。 */
    eui_ime_set_cursor_rect_with_font(b, 800.0, 600.0, 20.0, 24.0, 24.0);
    if (!read_shared_form(hwndB, &form) || !form_at(&form, CFS_POINT, 300, 224, "后台窗不得覆写共享 FORM")) {
        return 5;
    }

    /* 场景 3：B 的 state 已存（未聚焦也存）→ 切焦点 + IME 上下文激活 → reapply
       把 B 的锚推上共享 FORM。这条守卫 WM_IME_SETCONTEXT reapply 不被删——删了
       则聚焦新窗后首组合仍用旧窗坐标。 */
    glfwFocusWindow(b);
    pump_messages();
    /* 系统未自然投递 WM_IME_SETCONTEXT（无头/无激活）时显式补投，走真实过滤链。 */
    SendMessageW(hwndB, WM_IME_SETCONTEXT, (WPARAM)TRUE,
                 (LPARAM)(ISC_SHOWUICOMPOSITIONWINDOW | ISC_SHOWUICANDIDATEWINDOW));
    if (!read_shared_form(hwndA, &form) || !form_at(&form, CFS_POINT, 800, 624, "聚焦切换 reapply 推新窗锚")) {
        return 6;
    }

    eui_ime_uninstall_message_filter(a);
    eui_ime_uninstall_message_filter(b);
    glfwDestroyWindow(a);
    glfwDestroyWindow(b);
    glfwTerminate();
    puts("PASS: 共享 HIMC 只允许聚焦窗写；聚焦切换经 WM_IME_SETCONTEXT reapply 补推");
    return 0;
}
