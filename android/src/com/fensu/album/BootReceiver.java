package com.fensu.album;

import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;

// 开机后恢复备份任务
public class BootReceiver extends BroadcastReceiver {
    @Override
    public void onReceive(Context context, Intent intent) {
        if (Intent.ACTION_BOOT_COMPLETED.equals(intent.getAction())) {
            new PlatformBridge(context).scheduleBackupJob();
        }
    }
}
