package git.artdeell.mojo.prefs.screens;

import android.Manifest;
import android.app.Activity;
import android.content.SharedPreferences;
import android.net.Uri;
import android.os.Bundle;
import android.widget.Toast;

import androidx.activity.result.ActivityResultLauncher;
import androidx.activity.result.contract.ActivityResultContracts;
import androidx.appcompat.app.AlertDialog;
import androidx.preference.EditTextPreference;
import androidx.preference.Preference;
import androidx.preference.SwitchPreferenceCompat;

import com.kdt.mcgui.ProgressLayout;

import git.artdeell.mojo.DiscordRpcManager;
import git.artdeell.mojo.R;

import git.artdeell.mojo.LauncherActivity;
import git.artdeell.mojo.MojoApplication;
import git.artdeell.mojo.Tools;
import git.artdeell.mojo.prefs.LauncherPreferences;
import git.artdeell.mojo.tasks.DataMigrator;

import org.apache.commons.io.FileUtils;

import java.io.File;
import java.io.IOException;

public class LauncherPreferenceMiscellaneousFragment extends LauncherPreferenceFragment {

    private final ActivityResultLauncher<Uri> mMigrateLauncher = registerForActivityResult(
            new ActivityResultContracts.OpenDocumentTree(), (uri) -> {
                if(uri != null) {
                    new AlertDialog.Builder(getLauncherActivity())
                            .setTitle(R.string.migration_progress_warning_title)
                            .setMessage(R.string.migration_progress_warning_summary)
                            .setPositiveButton(android.R.string.ok, (d, w) -> new DataMigrator(getLauncherActivity(), uri).migrateData())
                            .setNegativeButton(android.R.string.cancel, null)
                            .show();
                }
            }
    );

    @Override
    public void onCreatePreferences(Bundle b, String str) {
        mVisibilityUpdater = this::updateVisibility;
        addPreferencesFromResource(R.xml.pref_misc);
        Preference importPreference = requirePreference("runDataMigration");
        importPreference.setOnPreferenceClickListener(preference -> {
            if(!ProgressLayout.ensureNoOngoingTasks(getContext())) return true;
            mMigrateLauncher.launch(null);
            return true;
        });
        setupDiscordRpcPreferences();
        setupCacheClearPreference();
        setupMicrophoneRequestPreference();
        updateVisibility();
    }

    private void setupDiscordRpcPreferences() {
        SwitchPreferenceCompat discordRpcSwitch = (SwitchPreferenceCompat) requirePreference("discord_rpc_enabled");
        EditTextPreference discordRpcAppId = (EditTextPreference) requirePreference("discord_rpc_app_id");

        discordRpcSwitch.setOnPreferenceChangeListener((preference, newValue) -> {
            boolean enabled = (Boolean) newValue;
            LauncherPreferences.PREF_DISCORD_RPC_ENABLED = enabled;
            LauncherPreferences.DEFAULT_PREF.edit().putBoolean("discord_rpc_enabled", enabled).apply();
            DiscordRpcManager.getInstance(requireContext()).setEnabled(enabled);
            return true;
        });

        discordRpcAppId.setOnPreferenceChangeListener((preference, newValue) -> {
            String appIdStr = (String) newValue;
            long appId = 0;
            try {
                if (!appIdStr.isEmpty()) {
                    appId = Long.parseLong(appIdStr);
                }
            } catch (NumberFormatException e) {
                Toast.makeText(getContext(), "Invalid Application ID", Toast.LENGTH_SHORT).show();
                return false;
            }
            LauncherPreferences.PREF_DISCORD_RPC_APP_ID = appId;
            LauncherPreferences.DEFAULT_PREF.edit().putLong("discord_rpc_app_id", appId).apply();
            DiscordRpcManager.getInstance(requireContext()).setApplicationId(appId);
            return true;
        });

        discordRpcAppId.setOnBindEditTextListener(editText -> {
            editText.setInputType(android.text.InputType.TYPE_CLASS_NUMBER);
        });
    }

    private void updateVisibility(){
        requirePreference("microphoneAccessRequest").setVisible(!getLauncherActivity().checkForPermissionRationale(33, Manifest.permission.RECORD_AUDIO));
        requirePreference("clearMetadataCache").setVisible(new File(Tools.DIR_CACHE, "string_cache").exists());
    }

    @Override
    public void onResume() {
        super.onResume();
    }

    private void setupMicrophoneRequestPreference() {
        Preference mRequestMicrophonePermissionPreference = requirePreference("microphoneAccessRequest");
        Activity activity = getActivity();
        if(activity instanceof LauncherActivity) {
            mRequestMicrophonePermissionPreference.setOnPreferenceClickListener(preference -> {
                ((LauncherActivity) activity).askForPermission(23, Manifest.permission.RECORD_AUDIO);
                return true;
            });
        } else {
            mRequestMicrophonePermissionPreference.setVisible(false);
        }
    }
    private void setupCacheClearPreference() {
        Preference clearPreference = requirePreference("clearMetadataCache");
        clearPreference.setOnPreferenceClickListener(preference -> {
            if(!ProgressLayout.ensureNoOngoingTasks(getContext())) return true;
            MojoApplication.sExecutorService.submit(() -> {
                try {
                    FileUtils.deleteDirectory(new File(Tools.DIR_CACHE, "string_cache"));
                } catch (IOException e) {
                    Tools.showErrorRemote(getLauncherActivity(), R.string.preference_metadata_clear_fail, e);
                    return;
                }
                Tools.runOnUiThread(() -> {
                    Toast.makeText(getLauncherActivity(), R.string.preference_metadata_clear_complete, Toast.LENGTH_LONG).show();
                    updateVisibility();
                });
            });
            return true;
        });
    }
}
