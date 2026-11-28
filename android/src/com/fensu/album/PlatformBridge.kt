package com.fensu.album

import android.app.NotificationChannel
import android.app.NotificationManager
import android.content.Context
import android.content.Intent
import android.net.Uri
import android.os.Build
import android.security.keystore.KeyGenParameterSpec
import android.security.keystore.KeyProperties
import android.webkit.MimeTypeMap
import androidx.core.content.FileProvider
import java.io.File
import java.util.Base64
import javax.crypto.Cipher
import javax.crypto.KeyGenerator
import javax.crypto.SecretKey
import javax.crypto.spec.GCMParameterSpec
import android.security.keystore.KeyStore as AndroidKeyStore

/**
 * C++（Qt）与 Android 平台能力之间的 JNI 桥接。
 * - 凭据通过 Android Keystore 加密存储（AES/GCM）
 * - 分享、通知、后台备份任务
 */
class PlatformBridge(private val context: Context) {

    private val appContext: Context = context.applicationContext

    // ==================== Keystore 安全存储 ====================

    private val keyStore = AndroidKeyStore.getInstance("AndroidKeyStore").apply { load(null) }

    private fun getOrCreateKey(): SecretKey {
        val alias = "fensu_webdav_key"
        val existing = keyStore.getKey(alias, null)
        if (existing != null) return existing as SecretKey
        val keyGenerator = KeyGenerator.getInstance(
            KeyProperties.KEY_ALGORITHM_AES, "AndroidKeyStore")
        keyGenerator.init(
            KeyGenParameterSpec.Builder(
                alias,
                KeyProperties.PURPOSE_ENCRYPT or KeyProperties.PURPOSE_DECRYPT
            )
                .setBlockModes(KeyProperties.BLOCK_MODE_GCM)
                .setEncryptionPaddings(KeyProperties.ENCRYPTION_PADDING_NONE)
                .setKeySize(256)
                .build()
        )
        return keyGenerator.generateKey()
    }

    fun saveSecret(key: String, value: String) {
        val prefs = appContext.getSharedPreferences("fensu_secrets", Context.MODE_PRIVATE)
        val cipher = Cipher.getInstance("AES/GCM/NoPadding")
        cipher.init(Cipher.ENCRYPT_MODE, getOrCreateKey())
        val encrypted = cipher.encryptDoFinal(value.toByteArray(Charsets.UTF_8))
        val combined = cipher.iv + encrypted
        prefs.edit().putString(
            key,
            Base64.getEncoder().encodeToString(combined)
        ).apply()
    }

    fun loadSecret(key: String): ByteArray? {
        val prefs = appContext.getSharedPreferences("fensu_secrets", Context.MODE_PRIVATE)
        val encoded = prefs.getString(key, null) ?: return null
        val combined = Base64.getDecoder().decode(encoded)
        if (combined.size <= 12) return null
        val iv = combined.copyOfRange(0, 12)
        val ciphertext = combined.copyOfRange(12, combined.size)
        val cipher = Cipher.getInstance("AES/GCM/NoPadding")
        cipher.init(Cipher.DECRYPT_MODE, getOrCreateKey(), GCMParameterSpec(128, iv))
        return cipher.doFinal(ciphertext)
    }

    fun deleteSecret(key: String) {
        val prefs = appContext.getSharedPreferences("fensu_secrets", Context.MODE_PRIVATE)
        prefs.edit().remove(key).apply()
    }

    // ==================== 分享 / 打开 ====================

    fun shareFile(path: String) {
        val file = File(path)
        if (!file.exists()) return
        val uri: Uri = FileProvider.getUriForFile(
            appContext,
            "${appContext.packageName}.fileprovider",
            file
        )
        val mime = MimeTypeMap.getSingleton()
            .getMimeTypeFromExtension(file.extension.lowercase()) ?: "application/octet-stream"
        val intent = Intent(Intent.ACTION_SEND).apply {
            type = mime
            putExtra(Intent.EXTRA_STREAM, uri)
            addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }
        appContext.startActivity(Intent.createChooser(intent, "分享"))
    }

    fun openInGallery(path: String) {
        val file = File(path)
        if (!file.exists()) return
        val uri: Uri = FileProvider.getUriForFile(
            appContext,
            "${appContext.packageName}.fileprovider",
            file
        )
        val mime = MimeTypeMap.getSingleton()
            .getMimeTypeFromExtension(file.extension.lowercase()) ?: "image/*"
        val intent = Intent(Intent.ACTION_VIEW).apply {
            setDataAndType(uri, mime)
            addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION)
            addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        }
        appContext.startActivity(intent)
    }

    // ==================== 通知 ====================

    fun notify(title: String, message: String) {
        val manager = appContext.getSystemService(Context.NOTIFICATION_SERVICE) as NotificationManager
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            val channel = NotificationChannel(
                "fensu_sync", "同步通知",
                NotificationManager.IMPORTANCE_DEFAULT
            )
            manager.createNotificationChannel(channel)
        }
        val notification = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            android.app.Notification.Builder(appContext, "fensu_sync")
                .setContentTitle(title)
                .setContentText(message)
                .setSmallIcon(android.R.drawable.stat_notify_sync)
                .build()
        } else {
            @Suppress("DEPRECATION")
            android.app.Notification.Builder(appContext)
                .setContentTitle(title)
                .setContentText(message)
                .setSmallIcon(android.R.drawable.stat_notify_sync)
                .build()
        }
        manager.notify(1001, notification)
    }

    // ==================== 后台备份 ====================

    fun scheduleBackupJob() {
        // WorkManager 周期任务：每 6 小时扫描相机目录
        val request = androidx.work.PeriodicWorkRequestBuilder<BackupWorker>(
            6, java.util.concurrent.TimeUnit.HOURS
        ).build()
        androidx.work.WorkManager.getInstance(appContext)
            .enqueueUniquePeriodicWork(
                "fensu_camera_backup",
                androidx.work.ExistingPeriodicWorkPolicy.KEEP,
                request
            )
    }
}
