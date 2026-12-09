package git.artdeell.mojo;

import android.app.Application;
import android.content.Context;
import android.content.SharedPreferences;
import android.os.Handler;
import android.os.Looper;
import android.util.Log;

import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.TimeUnit;

public class DiscordRpcManager {
    private static final String TAG = "DiscordRpcManager";
    private static final long RUN_CALLBACKS_INTERVAL_MS = 1000;

    private static final String PREFS_NAME = "discord_rpc_prefs";
    private static final String KEY_ENABLED = "discord_rpc_enabled";
    private static final String KEY_APPLICATION_ID = "discord_rpc_application_id";

    private static DiscordRpcManager sInstance;
    private final Context mContext;
    private final SharedPreferences mPrefs;
    private final ExecutorService mExecutor;
    private final Handler mMainHandler;
    private final Runnable mRunCallbacksRunnable;

    private long mApplicationId = 0;
    private boolean mEnabled = false;
    private boolean mInitialized = false;
    private long mGameStartTimestamp = 0;

    private DiscordRpcManager(Context context) {
        mContext = context.getApplicationContext();
        mPrefs = mContext.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE);
        mExecutor = Executors.newSingleThreadExecutor();
        mMainHandler = new Handler(Looper.getMainLooper());
        mRunCallbacksRunnable = this::runCallbacksLoop;

        loadSettings();
        
        // Auto-initialize if enabled and app ID is set
        if (mEnabled && mApplicationId != 0) {
            initialize();
        }
    }

    public static synchronized DiscordRpcManager getInstance(Context context) {
        if (sInstance == null) {
            sInstance = new DiscordRpcManager(context);
        }
        return sInstance;
    }

    private void loadSettings() {
        mEnabled = mPrefs.getBoolean(KEY_ENABLED, false);
        mApplicationId = mPrefs.getLong(KEY_APPLICATION_ID, 0);
    }

    public synchronized void setEnabled(boolean enabled) {
        if (mEnabled == enabled) return;
        mEnabled = enabled;
        mPrefs.edit().putBoolean(KEY_ENABLED, enabled).apply();
        if (enabled) {
            initialize();
        } else {
            shutdown();
        }
    }

    public synchronized void setApplicationId(long applicationId) {
        if (mApplicationId == applicationId) return;
        mApplicationId = applicationId;
        mPrefs.edit().putLong(KEY_APPLICATION_ID, applicationId).apply();
        if (mEnabled && mInitialized) {
            shutdown();
            initialize();
        }
    }

    public synchronized boolean isEnabled() {
        return mEnabled;
    }

    public synchronized long getApplicationId() {
        return mApplicationId;
    }

    private synchronized void initialize() {
        if (mInitialized || !mEnabled || mApplicationId == 0) {
            return;
        }

        boolean success = nativeInit(mApplicationId);
        if (success) {
            mInitialized = true;
            startCallbacksLoop();
            updatePresenceLauncher();
            Log.d(TAG, "Discord RPC initialized with Application ID: " + mApplicationId);
        } else {
            Log.e(TAG, "Failed to initialize Discord RPC");
        }
    }

    private synchronized void shutdown() {
        if (!mInitialized) {
            return;
        }

        stopCallbacksLoop();
        nativeShutdown();
        mInitialized = false;
        Log.d(TAG, "Discord RPC shut down");
    }

    private void startCallbacksLoop() {
        mMainHandler.postDelayed(mRunCallbacksRunnable, RUN_CALLBACKS_INTERVAL_MS);
    }

    private void stopCallbacksLoop() {
        mMainHandler.removeCallbacks(mRunCallbacksRunnable);
    }

    private void runCallbacksLoop() {
        if (!mInitialized || !mEnabled) {
            return;
        }

        nativeRunCallbacks();
        mMainHandler.postDelayed(mRunCallbacksRunnable, RUN_CALLBACKS_INTERVAL_MS);
    }

    public void updatePresenceLauncher() {
        if (!mInitialized || !mEnabled) return;

        long startTimestamp = System.currentTimeMillis();
        nativeUpdatePresence(
                "In Launcher",
                "Browsing instances",
                startTimestamp,
                0,
                "logo",
                "MojoLauncher RPC",
                null,
                null,
                null,
                0,
                0
        );
    }

    public void updatePresenceGameLaunch(String versionId, String instanceName) {
        if (!mInitialized || !mEnabled) return;

        mGameStartTimestamp = System.currentTimeMillis();
        String details = "Playing " + (versionId != null ? versionId : "Minecraft");
        String state = instanceName != null ? instanceName : "Singleplayer";

        nativeUpdatePresence(
                details,
                state,
                mGameStartTimestamp,
                0,
                "logo",
                "MojoLauncher RPC",
                "minecraft",
                "Minecraft",
                "minecraft",
                1,
                1
        );
    }

    public void updatePresenceGameExit() {
        if (!mInitialized || !mEnabled) return;

        nativeClearPresence();
        mGameStartTimestamp = 0;
    }

    public void onGameLaunchStarted(String versionId, String instanceName) {
        mExecutor.execute(() -> updatePresenceGameLaunch(versionId, instanceName));
    }

    public void onGameExited() {
        mExecutor.execute(this::updatePresenceGameExit);
    }

    public void onLauncherResumed() {
        if (mGameStartTimestamp == 0) {
            mExecutor.execute(this::updatePresenceLauncher);
        }
    }

    private native boolean nativeInit(long applicationId);
    private native void nativeShutdown();
    private native void nativeRunCallbacks();
    private native void nativeUpdatePresence(
            String details, String state,
            long startTimestamp, long endTimestamp,
            String largeImage, String largeText,
            String smallImage, String smallText,
            String partyId, int partyCurrent, int partyMax
    );
    private native void nativeClearPresence();
    private native boolean nativeIsInitialized();

    static {
        System.loadLibrary("discord_rpc");
    }
}
