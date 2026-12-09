#include <jni.h>
#include <string>
#include <cstdint>
#include <cstring>
#include <cdiscord.h>

static Discord_Client g_client{};
static uint64_t g_application_id = 0;
static bool g_initialized = false;

static Discord_String make_discord_string(std::string& s) {
    Discord_String ds{};
    ds.ptr = reinterpret_cast<uint8_t*>(s.data());
    ds.size = s.size();
    return ds;
}

static std::string jstring_to_std(JNIEnv* env, jstring js) {
    if (!js) return {};
    const char* chars = env->GetStringUTFChars(js, nullptr);
    if (!chars) return {};
    std::string out(chars);
    env->ReleaseStringUTFChars(js, chars);
    return out;
}

static void on_update_rich_presence_complete(Discord_ClientResult* result, void* userData) {
    (void)result;
    (void)userData;
}

extern "C" {

JNIEXPORT jboolean JNICALL
Java_git_artdeell_mojo_DiscordRpcManager_nativeInit(JNIEnv* env, jclass clazz, jlong applicationId) {
    (void)env;
    (void)clazz;
    if (g_initialized) {
        return JNI_TRUE;
    }

    g_application_id = static_cast<uint64_t>(applicationId);

    Discord_Client_Init(&g_client);
    if (g_application_id != 0) {
        Discord_Client_SetApplicationId(&g_client, g_application_id);
    }

    g_initialized = true;
    return JNI_TRUE;
}

JNIEXPORT void JNICALL
Java_git_artdeell_mojo_DiscordRpcManager_nativeShutdown(JNIEnv* env, jclass clazz) {
    (void)env;
    (void)clazz;
    if (!g_initialized) {
        return;
    }

    Discord_Client_Drop(&g_client);
    std::memset(&g_client, 0, sizeof(g_client));
    g_initialized = false;
}

JNIEXPORT void JNICALL
Java_git_artdeell_mojo_DiscordRpcManager_nativeRunCallbacks(JNIEnv* env, jclass clazz) {
    (void)env;
    (void)clazz;
    if (!g_initialized) {
        return;
    }

    Discord_RunCallbacks();
}

JNIEXPORT void JNICALL
Java_git_artdeell_mojo_DiscordRpcManager_nativeUpdatePresence(
        JNIEnv* env, jclass clazz,
        jstring details, jstring state,
        jlong startTimestamp, jlong endTimestamp,
        jstring largeImage, jstring largeText,
        jstring smallImage, jstring smallText,
        jstring partyId, jint partyCurrent, jint partyMax) {
    (void)clazz;
    if (!g_initialized) {
        return;
    }

    Discord_Activity activity{};
    Discord_Activity_Init(&activity);
    Discord_Activity_SetType(&activity, Discord_ActivityTypes_Playing);
    Discord_Activity_SetSupportedPlatforms(&activity, Discord_ActivityGamePlatforms_Android);

    std::string detailsStr = jstring_to_std(env, details);
    if (!detailsStr.empty()) {
        Discord_String ds = make_discord_string(detailsStr);
        Discord_Activity_SetDetails(&activity, &ds);
    }

    std::string stateStr = jstring_to_std(env, state);
    if (!stateStr.empty()) {
        Discord_String ds = make_discord_string(stateStr);
        Discord_Activity_SetState(&activity, &ds);
    }

    std::string largeImgStr = jstring_to_std(env, largeImage);
    std::string largeTxtStr = jstring_to_std(env, largeText);
    std::string smallImgStr = jstring_to_std(env, smallImage);
    std::string smallTxtStr = jstring_to_std(env, smallText);
    if (!largeImgStr.empty() || !largeTxtStr.empty() || !smallImgStr.empty() || !smallTxtStr.empty()) {
        Discord_ActivityAssets assets{};
        Discord_ActivityAssets_Init(&assets);
        if (!largeImgStr.empty()) {
            Discord_String ds = make_discord_string(largeImgStr);
            Discord_ActivityAssets_SetLargeImage(&assets, &ds);
        }
        if (!largeTxtStr.empty()) {
            Discord_String ds = make_discord_string(largeTxtStr);
            Discord_ActivityAssets_SetLargeText(&assets, &ds);
        }
        if (!smallImgStr.empty()) {
            Discord_String ds = make_discord_string(smallImgStr);
            Discord_ActivityAssets_SetSmallImage(&assets, &ds);
        }
        if (!smallTxtStr.empty()) {
            Discord_String ds = make_discord_string(smallTxtStr);
            Discord_ActivityAssets_SetSmallText(&assets, &ds);
        }
        Discord_Activity_SetAssets(&activity, &assets);
        Discord_ActivityAssets_Drop(&assets);
    }

    if (startTimestamp > 0 || endTimestamp > 0) {
        Discord_ActivityTimestamps timestamps{};
        Discord_ActivityTimestamps_Init(&timestamps);
        if (startTimestamp > 0) {
            Discord_ActivityTimestamps_SetStart(&timestamps, static_cast<uint64_t>(startTimestamp));
        }
        if (endTimestamp > 0) {
            Discord_ActivityTimestamps_SetEnd(&timestamps, static_cast<uint64_t>(endTimestamp));
        }
        Discord_Activity_SetTimestamps(&activity, &timestamps);
        Discord_ActivityTimestamps_Drop(&timestamps);
    }

    std::string partyIdStr = jstring_to_std(env, partyId);
    if (!partyIdStr.empty()) {
        Discord_ActivityParty party{};
        Discord_ActivityParty_Init(&party);
        Discord_ActivityParty_SetId(&party, make_discord_string(partyIdStr));
        Discord_ActivityParty_SetCurrentSize(&party, static_cast<int32_t>(partyCurrent));
        Discord_ActivityParty_SetMaxSize(&party, static_cast<int32_t>(partyMax));
        Discord_Activity_SetParty(&activity, &party);
        Discord_ActivityParty_Drop(&party);
    }

    Discord_Client_UpdateRichPresence(
            &g_client,
            &activity,
            on_update_rich_presence_complete,
            nullptr,
            nullptr);

    Discord_Activity_Drop(&activity);
}

JNIEXPORT void JNICALL
Java_git_artdeell_mojo_DiscordRpcManager_nativeClearPresence(JNIEnv* env, jclass clazz) {
    (void)env;
    (void)clazz;
    if (!g_initialized) {
        return;
    }

    Discord_Activity activity{};
    Discord_Activity_Init(&activity);
    Discord_Activity_SetType(&activity, Discord_ActivityTypes_Playing);
    Discord_Activity_SetSupportedPlatforms(&activity, Discord_ActivityGamePlatforms_Android);

    Discord_Client_UpdateRichPresence(
            &g_client,
            &activity,
            on_update_rich_presence_complete,
            nullptr,
            nullptr);

    Discord_Activity_Drop(&activity);
}

JNIEXPORT jboolean JNICALL
Java_git_artdeell_mojo_DiscordRpcManager_nativeIsInitialized(JNIEnv* env, jclass clazz) {
    (void)env;
    (void)clazz;
    return g_initialized ? JNI_TRUE : JNI_FALSE;
}

}
