package com.fensu.album;

import android.content.Context;
import android.content.SharedPreferences;

import androidx.work.Worker;
import androidx.work.WorkerParameters;

import java.io.File;
import java.util.HashSet;
import java.util.Set;

/**
 * 相机目录备份 Worker。
 * D版：扫描 DCIM/Camera 与 Pictures 新增文件，
 * 通过 SharedPreferences 标记待上传清单，由 Qt 侧读取后入队。
 */
public class BackupWorker extends Worker {

    public BackupWorker(Context context, WorkerParameters params) {
        super(context, params);
    }

    private static boolean isMedia(String name) {
        String n = name.toLowerCase();
        return n.endsWith(".jpg") || n.endsWith(".jpeg") || n.endsWith(".png")
                || n.endsWith(".mp4") || n.endsWith(".webp") || n.endsWith(".heic");
    }

    @Override
    public Result doWork() {
        Context appContext = getApplicationContext();
        SharedPreferences prefs =
                appContext.getSharedPreferences("fensu_backup", Context.MODE_PRIVATE);
        long lastScan = prefs.getLong("last_scan_time", 0L);

        String[] dirs = {"/sdcard/DCIM/Camera", "/sdcard/Pictures"};
        Set<String> pending = new HashSet<>();
        for (String d : dirs) {
            File dir = new File(d);
            if (!dir.exists())
                continue;
            File[] files = dir.listFiles();
            if (files == null)
                continue;
            for (File f : files) {
                if (f.isFile() && f.lastModified() > lastScan && isMedia(f.getName()))
                    pending.add(f.getAbsolutePath());
            }
        }

        Set<String> existing =
                prefs.getStringSet("pending_files", new HashSet<String>());
        existing.addAll(pending);
        prefs.edit()
                .putStringSet("pending_files", existing)
                .putLong("last_scan_time", System.currentTimeMillis())
                .apply();

        return Result.success();
    }
}
