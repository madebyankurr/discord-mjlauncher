#include <jni.h>
#include <string>
#include <memory>
#include <cstdint>
#include <utility>
#include <discordpp.h>

static std::unique_ptr<discordpp::Client> g_client;
static uint64_t g_application_id = 0;
static bool g_initialized = false;

extern "C" {

JNIEXPORT jboolean JNICALL
Java_git_artdeell_mojo_DiscordRpcManager_nativeInit(JNIEnv* env, jclass clazz, jlong applicationId) {
    if (g_initialized) {
        return JNI_TRUE;
    }

    g_application_id = static_cast<uint64_t>(applicationId);

    g_client = std::make_unique<discordpp::Client>();
    if (g_application_id != 0) {
        g_client->SetApplicationId(g_application_id);
    }

    g_initialized = true;
    return JNI_TRUE;
}

JNIEXPORT void JNICALL
Java_git_artdeell_mojo_DiscordRpcManager_nativeShutdown(JNIEnv* env, jclass clazz) {
    if (!g_initialized || !g_client) {
        return;
    }

    g_client.reset();
    g_initialized = false;
}

JNIEXPORT void JNICALL
Java_git_artdeell_mojo_DiscordRpcManager_nativeRunCallbacks(JNIEnv* env, jclass clazz) {
    if (!g_initialized || !g_client) {
        return;
    }

    discordpp::RunCallbacks();
}

JNIEXPORT void JNICALL
Java_git_artdeell_mojo_DiscordRpcManager_nativeUpdatePresence(
        JNIEnv* env, jclass clazz,
        jstring details, jstring state,
        jlong startTimestamp, jlong endTimestamp,
        jstring largeImage, jstring largeText,
        jstring smallImage, jstring smallText,
        jstring partyId, jint partyCurrent, jint partyMax) {

    if (!g_initialized || !g_client) {
        return;
    }

    discordpp::Activity activity{};
    activity.SetType(discordpp::ActivityTypes::Playing);

    if (details) {
        const char* detailsStr = env->GetStringUTFChars(details, nullptr);
        activity.SetDetails(detailsStr);
        env->ReleaseStringUTFChars(details, detailsStr);
    }

    if (state) {
        const char* stateStr = env->GetStringUTFChars(state, nullptr);
        activity.SetState(stateStr);
        env->ReleaseStringUTFChars(state, stateStr);
    }

    if (largeImage || largeText || smallImage || smallText) {
        discordpp::ActivityAssets assets{};
        if (largeImage) {
            const char* largeImageStr = env->GetStringUTFChars(largeImage, nullptr);
            assets.SetLargeImage(largeImageStr);
            env->ReleaseStringUTFChars(largeImage, largeImageStr);
        }
        if (largeText) {
            const char* largeTextStr = env->GetStringUTFChars(largeText, nullptr);
            assets.SetLargeText(largeTextStr);
            env->ReleaseStringUTFChars(largeText, largeTextStr);
        }
        if (smallImage) {
            const char* smallImageStr = env->GetStringUTFChars(smallImage, nullptr);
            assets.SetSmallImage(smallImageStr);
            env->ReleaseStringUTFChars(smallImage, smallImageStr);
        }
        if (smallText) {
            const char* smallTextStr = env->GetStringUTFChars(smallText, nullptr);
            assets.SetSmallText(smallTextStr);
            env->ReleaseStringUTFChars(smallText, smallTextStr);
        }
        activity.SetAssets(assets);
    }

    if (startTimestamp > 0 || endTimestamp > 0) {
        discordpp::ActivityTimestamps timestamps{};
        if (startTimestamp > 0) {
            timestamps.SetStart(static_cast<uint64_t>(startTimestamp));
        }
        if (endTimestamp > 0) {
            timestamps.SetEnd(static_cast<uint64_t>(endTimestamp));
        }
        activity.SetTimestamps(timestamps);
    }

    if (partyId) {
        discordpp::ActivityParty party{};
        const char* partyIdStr = env->GetStringUTFChars(partyId, nullptr);
        party.SetId(partyIdStr);
        env->ReleaseStringUTFChars(partyId, partyIdStr);
        party.SetCurrentSize(partyCurrent);
        party.SetMaxSize(partyMax);
        activity.SetParty(party);
    }

    activity.SetSupportedPlatforms(discordpp::ActivityGamePlatforms::Android);

    g_client->UpdateRichPresence(std::move(activity), [](discordpp::ClientResult result) {
    });
}

JNIEXPORT void JNICALL
Java_git_artdeell_mojo_DiscordRpcManager_nativeClearPresence(JNIEnv* env, jclass clazz) {
    if (!g_initialized || !g_client) {
        return;
    }

    discordpp::Activity activity{};
    activity.SetType(discordpp::ActivityTypes::Playing);
    g_client->UpdateRichPresence(std::move(activity), [](discordpp::ClientResult result) {
    });
}

JNIEXPORT jboolean JNICALL
Java_git_artdeell_mojo_DiscordRpcManager_nativeIsInitialized(JNIEnv* env, jclass clazz) {
    return g_initialized ? JNI_TRUE : JNI_FALSE;
}

}
