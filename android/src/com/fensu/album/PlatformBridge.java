package com.fensu.album;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.net.Uri;
import android.os.Build;
import android.security.keystore.KeyGenParameterSpec;
import android.security.keystore.KeyProperties;
import android.webkit.MimeTypeMap;

import androidx.core.content.FileProvider;
import androidx.work.ExistingPeriodicWorkPolicy;
import androidx.work.PeriodicWorkRequest;
import androidx.work.WorkManager;

import java.io.File;
import java.security.KeyStore;
import java.util.Base64;
import java.util.concurrent.TimeUnit;

import javax.crypto.Cipher;
import javax.crypto.KeyGenerator;
import javax.crypto.SecretKey;
import javax.crypto.spec.GCMParameterSpec;

/**
 * C++（Qt）与 Android 平台能力之间的 JNI 桥接。
 * - 凭据通过 Android Keystore 加密存储（AES/GCM）
 * - 分享、通知、后台备份任务
 * 注意：Qt androiddeployqt 的 Gradle 模板只编译 Java，因此本层用 Java 实现。
 */
public class PlatformBridge {

    private static final String KEY_ALIAS = "fensu_webdav_key";
    private static final String PREFS = "fensu_secrets";

    private final Context appContext;

    public PlatformBridge(Context context) {
        this.appContext = context.getApplicationContext();
    }

    // ==================== Keystore 安全存储 ====================

    private SecretKey getOrCreateKey() throws Exception {
        KeyStore keyStore = KeyStore.getInstance("AndroidKeyStore");
        keyStore.load(null);
        SecretKey key = (SecretKey) keyStore.getKey(KEY_ALIAS, null);
        if (key != null)
            return key;
        KeyGenerator generator = KeyGenerator.getInstance(
                KeyProperties.KEY_ALGORITHM_AES, "AndroidKeyStore");
        generator.init(new KeyGenParameterSpec.Builder(
                KEY_ALIAS,
                KeyProperties.PURPOSE_ENCRYPT | KeyProperties.PURPOSE_DECRYPT)
                .setBlockModes(KeyProperties.BLOCK_MODE_GCM)
                .setEncryptionPaddings(KeyProperties.ENCRYPTION_PADDING_NONE)
                .setKeySize(256)
                .build());
        return generator.generateKey();
    }

    public void saveSecret(String key, String value) {
        try {
            Cipher cipher = Cipher.getInstance("AES/GCM/NoPadding");
            cipher.init(Cipher.ENCRYPT_MODE, getOrCreateKey());
            byte[] encrypted = cipher.doFinal(value.getBytes("UTF-8"));
            byte[] iv = cipher.getIV();
            byte[] combined = new byte[iv.length + encrypted.length];
            System.arraycopy(iv, 0, combined, 0, iv.length);
            System.arraycopy(encrypted, 0, combined, iv.length, encrypted.length);
            String encoded = Base64.getEncoder().encodeToString(combined);
            appContext.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
                    .edit().putString(key, encoded).apply();
        } catch (Exception e) {
            android.util.Log.e("FenSu", "saveSecret failed", e);
        }
    }

    public byte[] loadSecret(String key) {
        try {
            SharedPreferences prefs =
                    appContext.getSharedPreferences(PREFS, Context.MODE_PRIVATE);
            String encoded = prefs.getString(key, null);
            if (encoded == null)
                return null;
            byte[] combined = Base64.getDecoder().decode(encoded);
            if (combined.length <= 12)
                return null;
            byte[] iv = new byte[12];
            byte[] ciphertext = new byte[combined.length - 12];
            System.arraycopy(combined, 0, iv, 0, 12);
            System.arraycopy(combined, 12, ciphertext, 0, ciphertext.length);
            Cipher cipher = Cipher.getInstance("AES/GCM/NoPadding");
            cipher.init(Cipher.DECRYPT_MODE, getOrCreateKey(),
                    new GCMParameterSpec(128, iv));
            return cipher.doFinal(ciphertext);
        } catch (Exception e) {
            android.util.Log.e("FenSu", "loadSecret failed", e);
            return null;
        }
    }

    public void deleteSecret(String key) {
        appContext.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
                .edit().remove(key).apply();
    }

    // ==================== 分享 / 打开 ====================

    public void shareFile(String path) {
        File file = new File(path);
        if (!file.exists())
            return;
        Uri uri = FileProvider.getUriForFile(appContext,
                appContext.getPackageName() + ".fileprovider", file);
        String ext = path.contains(".")
                ? path.substring(path.lastIndexOf('.') + 1).toLowerCase() : "";
        String mime = MimeTypeMap.getSingleton().getMimeTypeFromExtension(ext);
        if (mime == null)
            mime = "application/octet-stream";
        Intent intent = new Intent(Intent.ACTION_SEND);
        intent.setType(mime);
        intent.putExtra(Intent.EXTRA_STREAM, uri);
        intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        appContext.startActivity(Intent.createChooser(intent, "分享"));
    }

    public void openInGallery(String path) {
        File file = new File(path);
        if (!file.exists())
            return;
        Uri uri = FileProvider.getUriForFile(appContext,
                appContext.getPackageName() + ".fileprovider", file);
        String ext = path.contains(".")
                ? path.substring(path.lastIndexOf('.') + 1).toLowerCase() : "";
        String mime = MimeTypeMap.getSingleton().getMimeTypeFromExtension(ext);
        if (mime == null)
            mime = "image/*";
        Intent intent = new Intent(Intent.ACTION_VIEW);
        intent.setDataAndType(uri, mime);
        intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);
        intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        appContext.startActivity(intent);
    }

    // ==================== 通知 ====================

    public void notify(String title, String message) {
        NotificationManager manager =
                (NotificationManager) appContext.getSystemService(Context.NOTIFICATION_SERVICE);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            NotificationChannel channel = new NotificationChannel(
                    "fensu_sync", "同步通知",
                    NotificationManager.IMPORTANCE_DEFAULT);
            manager.createNotificationChannel(channel);
        }
        Notification.Builder builder;
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            builder = new Notification.Builder(appContext, "fensu_sync");
        } else {
            builder = new Notification.Builder(appContext);
        }
        builder.setContentTitle(title)
                .setContentText(message)
                .setSmallIcon(android.R.drawable.stat_notify_sync);
        manager.notify(1001, builder.build());
    }

    // ==================== 后台备份 ====================

    public void scheduleBackupJob() {
        PeriodicWorkRequest request = new PeriodicWorkRequest.Builder(
                BackupWorker.class, 6, TimeUnit.HOURS).build();
        WorkManager.getInstance(appContext).enqueueUniquePeriodicWork(
                "fensu_camera_backup",
                ExistingPeriodicWorkPolicy.KEEP,
                request);
    }
}
