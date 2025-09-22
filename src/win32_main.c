#include <stdio.h>
#include <windows.h>

#include "win32/MiniFB.h"

#include "controller.h"
#include "intv.h"
#include "ivoice.h"
#include "osd.h"
#include "psg.h"

#define likely(x)       __builtin_expect(!!(x), 1)
#define unlikely(x)     __builtin_expect(!!(x), 0)

#define WIDTH 352
#define HEIGHT 224

extern unsigned int frame[352 * 224];


// at 44.1khz, read 735 samples (44100/60)
// at 48khz, read 800 samples (48000/60)
// Integer resampling: 3733.5 samples/frame -> 37335/10
constexpr int audioSamples = AUDIO_FREQUENCY / 60;
constexpr int kNumX10 = 37335;           // numerator (source samples per frame * 10)
constexpr int kDen    = audioSamples * 10; // denominator for integer step computation

int16_t audio_buffer[audioSamples * 2];

void HandleInput(const WPARAM wParam, const BOOL isKeyDown) {
    // Libretro-like approach:
    // - Maintain a per-player joypad[] array (20 entries) with button states.
    // - Derive controller state via getControllerState(joypad, player).
    // - Handle keypad keys (0-9, Clear, Enter) via keypadStates[] directly.
    static int player = 0; // active keyboard-controlled controller: 0 or 1
    static int joypad[2][20] = {{0}}; // [player][entry]
    static int previous_joypad[2][20] = {{0}}; // previous state (reserved if needed for edge-triggered features)

    // Toggle which controller the keyboard drives
    if (wParam == VK_TAB && isKeyDown) {
        player ^= 1;
        return;
    }

    // Map directional and action buttons into joypad[] indices
    int idx = -1;
    switch (wParam) {
        case VK_UP:
            idx = 0;
            break; // Disc Up
        case VK_DOWN:
            idx = 1;
            break; // Disc Down
        case VK_LEFT:
            idx = 2;
            break; // Disc Left
        case VK_RIGHT:
            idx = 3;
            break; // Disc Right

        case 'A':
            idx = 4;
            break; // Left Action Button
        case 'S':
            idx = 5;
            break; // Right Action Button
        case 'D':
            idx = 7;
            break; // Top Action Button

        default:
            break;
    }

    if (idx != -1) {
        // Update joypad state and push aggregated controller state
        previous_joypad[player][idx] = joypad[player][idx];
        joypad[player][idx] = isKeyDown ? 1 : 0;
        setControllerInput(player, getControllerState(joypad[player], player));
        return;
    }

    // Handle keypad keys via keypadStates[] (transient press behavior)
    int keypadState = -1;
    switch (wParam) {
        // Keypad digits 1..9
        case '1':
        case VK_NUMPAD1:
            keypadState = keypadStates[0];
            break;
        case '2':
        case VK_NUMPAD2:
            keypadState = keypadStates[1];
            break;
        case '3':
        case VK_NUMPAD3:
            keypadState = keypadStates[2];
            break;
        case '4':
        case VK_NUMPAD4:
            keypadState = keypadStates[3];
            break;
        case '5':
        case VK_NUMPAD5:
        case VK_RETURN:
            keypadState = keypadStates[4];
            break;
        case '6':
        case VK_NUMPAD6:
            keypadState = keypadStates[5];
            break;
        case '7':
        case VK_NUMPAD7:
            keypadState = keypadStates[6];
            break;
        case '8':
        case VK_NUMPAD8:
            keypadState = keypadStates[7];
            break;
        case '9':
        case VK_NUMPAD9:
            keypadState = keypadStates[8];
            break;

        // Keypad 0
        case '0':
        case VK_NUMPAD0:
        case VK_SPACE:
            keypadState = keypadStates[10];
            break;

        // Clear / Enter
        case 'Q':
            keypadState = keypadStates[9];
            break; // Clear
        case 'W':
            keypadState = keypadStates[11];
            break; // Enter

        default:
            return; // unhandled key
    }

    if (keypadState != -1) {
        if (isKeyDown) {
            // Push keypad state on press
            setControllerInput(player, keypadState);
        } else {
            // On release, restore current joypad-derived state
            setControllerInput(player, getControllerState(joypad[player], player));
        }
    }
}


DWORD WINAPI SoundThread(LPVOID lpParam) {
    WAVEHDR waveHeaders[4];

    WAVEFORMATEX format = {0};
    format.wFormatTag = WAVE_FORMAT_PCM;
    format.nChannels = 2;
    format.nSamplesPerSec = AUDIO_FREQUENCY;
    format.wBitsPerSample = 16;
    format.nBlockAlign = format.nChannels * format.wBitsPerSample / 8;
    format.nAvgBytesPerSec = format.nSamplesPerSec * format.nBlockAlign;

    HANDLE waveEvent = CreateEvent(NULL, 1, 0, NULL);

    HWAVEOUT hWaveOut;
    waveOutOpen(&hWaveOut, WAVE_MAPPER, &format, (DWORD_PTR) waveEvent, 0, CALLBACK_EVENT);

    // Persistent buffers for queued audio (interleaved stereo: AUDIO_BUFFER_LENGTH * 2 samples of int16_t)
    static int16_t audio_buffers[4][audioSamples * 2];

    for (size_t i = 0; i < 4; i++) {
        waveHeaders[i] = (WAVEHDR) {
                .lpData = (char *) audio_buffers[i],
                .dwBufferLength = sizeof(audio_buffers[i]),
        };
        waveOutPrepareHeader(hWaveOut, &waveHeaders[i], sizeof(WAVEHDR));
        waveHeaders[i].dwFlags |= WHDR_DONE;
    }
    WAVEHDR *currentHeader = waveHeaders;

    while (1) {
        if (WaitForSingleObject(waveEvent, INFINITE)) {
            //            fprintf(stderr, "Failed to wait for event.\n");
            return 1;
        }

        if (!ResetEvent(waveEvent)) {
            //            fprintf(stderr, "Failed to reset event.\n");
            return 1;
        }
        int ivoicePos = 0;   // integer index for Intellivoice buffer
        // Wait until audio finishes playing
        while (currentHeader->dwFlags & WHDR_DONE) {
            int position = 0;                      // accumulator: source index scaled by den
            constexpr int denominator = kDen;             // = audioSamples * 10
            constexpr int increment = kNumX10;          // = 37335 (source samples per frame * 10)
            // sample audio from buffer using integer linear interpolation
            for (int i = 0; i < audioSamples; i++) {
                const int step = position / denominator;      // integer source index
                int average;

                if (unlikely(step >= PSGBufferSize - 1) ) {
                    // At/after the last sample of this frame's PSG buffer
                    average = PSGBuffer[PSGBufferSize - 1];
                } else {
                    const int frac = position - step * denominator; // remainder in [0, den)
                    const int a = PSGBuffer[step];
                    const int b = PSGBuffer[step + 1];
                    average = (a * (denominator - frac) + b * frac) / denominator;
                }

                // Mix with Intellivoice audio
                int sample = (average + ivoiceBuffer[ivoicePos]) / 2;

                // Clamp to 16-bit range and write stereo sample
                if (sample > 32767)
                    sample = 32767;
                else if (sample < -32768)
                    sample = -32768;

                audio_buffer[i * 2] = audio_buffer[i * 2 + 1] = (int16_t) sample;

                // Update Intellivoice buffer position
                ivoicePos += 1;
                if (ivoicePos >= (int)ivoiceBufferSize) {
                    ivoicePos = 0;
                }

                // Advance source position
                position += increment;
            }

            // Reset and generate next frame
            PSGFrame();
            ivoicePos = 0;
            ivoice_frame();

            memcpy(currentHeader->lpData, audio_buffer, sizeof(audio_buffer));
            waveOutWrite(hWaveOut, currentHeader, sizeof(WAVEHDR));
            currentHeader++;
            if (currentHeader == waveHeaders + 4) {
                currentHeader = waveHeaders;
            }
        }
    }
    return 0;
}

int main(const int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Usage: %s <cart.bin>\n", argv[0]);
        return EXIT_FAILURE;
    }

    if (!mfb_open("Intellivision", WIDTH, HEIGHT, 3, MFB_FORMAT_RGB888))
        return EXIT_FAILURE;

    Init();
    Reset();

    loadExec("exec.bin");
    loadGrom("grom.bin");

    LoadGame(argv[1]);

    OSD_setDisplay(frame, WIDTH, HEIGHT);

    CreateThread(nullptr, 0, SoundThread, NULL, 0, nullptr);




    while (mfb_update(frame, 60)) {

        Run();


    }


    mfb_close();

    return EXIT_SUCCESS;
}
