package com.fensu.album

import android.content.Context
import androidx.work.Worker
import androidx.work.WorkerParameters

/**
 * 相机目录备份 Worker。
 * D版：扫描 DCIM/Camera 与 Pictures 新增文件，
 * 通过 SharedPreferences 标记待上传清单，由 Qt 侧读取后入队。
 * （直接上传的完整实现依赖 Qt 侧的 WebDAV 会话，跨进程共享在后续版本接入）
 */
class BackupWorker(context: Context, params: WorkerParameters) : Worker(context, params) {

    override fun doWork(): Result {
        val appContext = applicationContext
        val prefs = appContext.getSharedPreferences("fensu_backup", Context.MODE_PRIVATE)
        val lastScan = prefs.getLong("last_scan_time", 0L)

        val dirs = listOf(
            java.io.File("/sdcard/DCIM/Camera"),
            java.io.File("/sdcard/Pictures")
        )
        val pending = mutableListOf<String>()
        for (dir in dirs) {
            if (!dir.exists()) continue
            val files = dir.listFiles { f ->
                f.isFile && f.lastModified() > lastScan &&
                    (f.name.endsWith(".jpg", true) || f.name.endsWith(".jpeg", true) ||
                     f.name.endsWith(".png", true) || f.name.endsWith(".mp4", true) ||
                     f.name.endsWith(".webp", true) || f.name.endsWith(".heic", true))
            } ?: continue
            for (f in files)
                pending.add(f.absolutePath)
        }

        // 持久化待备份清单
        val existing = prefs.getStringSet("pending_files", emptySet()) ?: emptySet()
        val merged = (existing + pending)
        prefs.edit()
            .putStringSet("pending_files", merged)
            .putLong("last_scan_time", System.currentTimeMillis())
            .apply()

        return Result.success()
    }
}
