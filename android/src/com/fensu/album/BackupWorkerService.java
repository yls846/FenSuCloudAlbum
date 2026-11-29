package com.fensu.album;

import android.app.Service;
import android.content.Intent;
import android.os.IBinder;

// 前台服务占位：后续版本用于长时间同步任务
public class BackupWorkerService extends Service {
    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }
}
