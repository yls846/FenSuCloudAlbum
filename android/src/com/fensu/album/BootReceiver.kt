package com.fensu.album

import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent

// 开机后恢复备份任务
class BootReceiver : BroadcastReceiver() {
    override fun onReceive(context: Context, intent: Intent) {
        if (intent.action == Intent.ACTION_BOOT_COMPLETED) {
            PlatformBridge(context).scheduleBackupJob()
        }
    }
}
