#include <Windows.h>
#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <thread>
#include <cstdlib>

using namespace std;

// send a single unicode character (UTF-16 code unit) using SendInput
void SendUnicodeChar(wchar_t ch) {
    INPUT inputs[2] = {};

    // key down
    inputs[0].type = INPUT_KEYBOARD;
    inputs[0].ki.wVk = 0;
    inputs[0].ki.wScan = ch; // unicode character
    inputs[0].ki.dwFlags = KEYEVENTF_UNICODE;
    inputs[0].ki.time = 0;
    inputs[0].ki.dwExtraInfo = 0;

    // key up
    inputs[1] = inputs[0];
    inputs[1].ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP;

    SendInput(2, inputs, sizeof(INPUT));
}

// optional: send using virtual-key if VkKeyScan can handle it; returns true if used
bool TrySendWithVkKeyScan(wchar_t ch) {
    // VkKeyScan takes an ANSI char (BYTE). We'll only try this path for characters < 256.
    if (ch > 0xFF) return false;

    SHORT vk = VkKeyScanA(static_cast<char>(ch)); // ANSI VkKeyScan
    if (vk == -1) return false; // not mappable by current layout

    BYTE vkCode = LOBYTE(vk);
    BYTE shiftState = HIBYTE(vk);

    // Press modifier keys if needed
    vector<INPUT> inputs;
    inputs.reserve(4);

    if (shiftState & 1) { // shift
        INPUT in = {};
        in.type = INPUT_KEYBOARD;
        in.ki.wVk = VK_SHIFT;
        inputs.push_back(in);
    }
    if (shiftState & 2) { // ctrl
        INPUT in = {};
        in.type = INPUT_KEYBOARD;
        in.ki.wVk = VK_CONTROL;
        inputs.push_back(in);
    }
    if (shiftState & 4) { // alt
        INPUT in = {};
        in.type = INPUT_KEYBOARD;
        in.ki.wVk = VK_MENU;
        inputs.push_back(in);
    }

    // key down
    {
        INPUT in = {};
        in.type = INPUT_KEYBOARD;
        in.ki.wVk = vkCode;
        inputs.push_back(in);
    }
    // key up for key
    {
        INPUT in = {};
        in.type = INPUT_KEYBOARD;
        in.ki.wVk = vkCode;
        in.ki.dwFlags = KEYEVENTF_KEYUP;
        inputs.push_back(in);
    }
    // release modifiers in reverse order
    if (shiftState & 4) { INPUT in = {}; in.type = INPUT_KEYBOARD; in.ki.wVk = VK_MENU; in.ki.dwFlags = KEYEVENTF_KEYUP; inputs.push_back(in); }
    if (shiftState & 2) { INPUT in = {}; in.type = INPUT_KEYBOARD; in.ki.wVk = VK_CONTROL; in.ki.dwFlags = KEYEVENTF_KEYUP; inputs.push_back(in); }
    if (shiftState & 1) { INPUT in = {}; in.type = INPUT_KEYBOARD; in.ki.wVk = VK_SHIFT; in.ki.dwFlags = KEYEVENTF_KEYUP; inputs.push_back(in); }

    SendInput(static_cast<UINT>(inputs.size()), inputs.data(), sizeof(INPUT));
    return true;
}

int main() {
    // make console use UTF-8 so copy/paste of UTF-8 text works in the console
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);

    cout << "Vlož sem, co máš napsat (UTF-8 OK):" << endl;

    string input;
    std::getline(cin, input);
    this_thread::sleep_for(chrono::seconds(10));
    // Convert UTF-8 std::string -> UTF-16 std::wstring
    int wideLen = MultiByteToWideChar(CP_UTF8, 0, input.c_str(), -1, nullptr, 0);
    if (wideLen == 0) {
        cerr << "Chyba převodu UTF-8." << endl;
        return 1;
    }
    vector<wchar_t> buf(wideLen);
    MultiByteToWideChar(CP_UTF8, 0, input.c_str(), -1, buf.data(), wideLen);
    wstring winput(buf.data());

    // small delay before typing

    srand((unsigned)time(nullptr));

    for (size_t i = 0; i < winput.size(); ++i) {
        // random delay (50..800ms)
  

        wchar_t ch = winput[i];
        // If character is basic ASCII or mappable by VkKeyScan, you could use VkKeyScan to keep normal behavior.
        // But for any Unicode character (ú U+00FA, ů U+016F, etc.) prefer KEYEVENTF_UNICODE.
        // We'll attempt VkKeyScan for single-byte chars; otherwise fall back to Unicode send.
        if (!TrySendWithVkKeyScan(ch)) {
            SendUnicodeChar(ch);
        }
    }

    return 0;
}