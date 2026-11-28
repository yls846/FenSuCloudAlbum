# FenSu Cloud Album 架构设计

## 分层

```
┌──────────────────────────────────────────┐
│ QML 层（界面/交互/动画）                    │
│  pages / components / dialogs / viewer /  │
│  editor / theme                           │
├──────────────────────────────────────────┤
│ AppContext（QML ↔ C++ 桥接单例）           │
├──────────────────────────────────────────┤
│ 核心业务层（C++20，跨平台）                  │
│  WebDAV │ Sync │ Database │ Media │ Album  │
│  Thumbnail │ Cache │ Editor                │
├──────────────────────────────────────────┤
│ PlatformService 接口（平台适配层）           │
│  Android(JNI→Kotlin) │ Linux │ Windows     │
└──────────────────────────────────────────┘
```

## 关键设计决策

1. **业务逻辑全部在 C++**，QML 只做展示与交互；AppContext 是唯一桥接点。
2. **WebDAV 自行实现**（QNetworkAccessManager），不依赖第三方 WebDAV 库。
3. **大文件流式 I/O**：上传用 `QNetworkAccessManager::put(request, QIODevice*)`，
   下载用 `readyRead` 分块写盘，全程无 `readAll()`。
4. **文件夹是同步任务单元**：`syncAlbum()` 先 MKCOL 再 PROPFIND 对比，
   逐文件生成上传/下载任务，保持目录层级。
5. **非破坏性编辑**：编辑操作基于参数流水线，保存副本默认不覆盖原图；
   替换时保留 `.orig` 备份。
6. **删除保护**：远端删除不直接删本地文件，标记 `REMOTE_DELETED` 由用户决定。

## 模块调用关系

```
QML ──► AppContext ──┬──► WebDAVClient ──► QNetworkAccessManager
                     ├──► SyncManager ────► WebDAVClient / MediaRepository
                     ├──► ThumbnailGenerator（QThreadPool 后台）
                     ├──► CacheManager
                     ├──► PhotoEditor
                     ├──► MediaRepository / AlbumRepository ──► SQLite
                     └──► PlatformService ──► Android Keystore 等
```

## 5GB 大文件传输方案

- **无固定大小上限**；实际限制由磁盘空间、服务器配置、文件系统决定。
- 上传：`QFile` 顺序读 → `QNetworkAccessManager::put(QNetworkRequest, QFile*)`
  流式发送，内存占用恒定（网络缓冲级别）。
- 下载：`readyRead` 每次 `read(8MB)` 写盘。
- 断点续传：上传带 `Content-Range`，下载带 `Range`；
  服务器不支持时回退从头传输并明确提示。
- 传输前检查目标磁盘可用空间。
- App 被杀后：SyncTasks 表持久化进度，重启恢复 PENDING。
- 校验：下载完成后比较 Content-Length 与文件大小。

## 数据库设计

见 [DATABASE.md](./DATABASE.md)

## 同步状态机

```
LOCAL_ONLY → UPLOADING → SYNCED
REMOTE_ONLY → DOWNLOADING → SYNCED
SYNCED → MODIFIED_LOCAL → UPLOADING → SYNCED
SYNCED → REMOTE_DELETED（用户决定保留或删除）
SYNCED → MODIFIED_LOCAL + MODIFIED_REMOTE → CONFLICT
任何状态 → ERROR（可重试）
```
