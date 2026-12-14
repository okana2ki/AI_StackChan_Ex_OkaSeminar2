#pragma once

#include <ArduinoJson.h>
#include <string.h>

namespace GeminiVoice {
// 未対応の名前を送って接続自体が失敗するのを防ぐ。
// https://docs.cloud.google.com/gemini/platform/models/live-api/configure-language-voice
inline const char* lookup(const char* name) {
    static const char* const voices[] = {
        "Achernar", "Achird", "Algenib", "Algieba", "Alnilam", "Aoede",
        "Autonoe", "Callirrhoe", "Charon", "Despina", "Enceladus", "Erinome",
        "Fenrir", "Gacrux", "Iapetus", "Kore", "Laomedeia", "Leda",
        "Orus", "Puck", "Pulcherrima", "Rasalgethi", "Sadachbia", "Sadaltager",
        "Schedar", "Sulafat", "Umbriel", "Vindemiatrix", "Zephyr", "Zubenelgenubi"
    };
    if (!name || !*name) return nullptr;
    for (const char* voice : voices) {
        if (strcmp(name, voice) == 0) return voice;
    }
    return nullptr;
}

inline void apply(ArduinoJson::JsonDocument& session, const char* voice) {
    // 未指定なら generationConfig 自体を作らず、従来の接続内容を保つ。
    if (voice) {
        session["setup"]["generationConfig"]["speechConfig"]["voiceConfig"]
               ["prebuiltVoiceConfig"]["voiceName"] = voice;
    }
}
}  // namespace GeminiVoice
