#if defined(REALTIME_API)

#ifndef _GEMINI_LIVE_H
#define _GEMINI_LIVE_H

#include <Arduino.h>
#include <M5Unified.h>
#include "StackchanExConfig.h"
#include "SpiRamJsonDocument.h"
#include "../ChatHistory.h"
#include "../RealtimeLLMBase.h"
#include "../ChatGPT/FunctionCall.h"
#include <WebSocketsClient.h>


class GeminiLive: public RealtimeLLMBase{
public:   //本当はprivateにしたいところだがコールバック関数にthisポインタを渡して使うためにpublicとした
    MCPClient* mcpClient[LLM_N_MCP_SERVERS_MAX];
    FunctionCall* fnCall;
    
    String role;
    String userInfo;
    String systemRole;
    const char* voiceName = nullptr;  // 対応表内の文字列。再接続時にも使う

public:
    GeminiLive(llm_param_t param);
    void setVoice(const String& name);

    virtual void chat(String text, const char *base64_buf = NULL) {};   //dummy
    virtual String& buildInputAudioJson(String& jsonBuf, String& base64);
    virtual void load_role();
};


#endif  //_GEMINI_LIVE_H

#endif  //REALTIME_API
