# 数据库设计

SQLite，WAL 模式，外键约束开启。位置：`AppData/Database/album.db`

## Albums

| 列 | 类型 | 说明 |
|---|---|---|
| id | TEXT PK | UUID |
| name | TEXT | 相册名（= 文件夹名） |
| remote_path | TEXT | WebDAV 相对路径，如 `Photos/动漫` |
| local_path | TEXT | 本地路径 |
| cover_media_id | TEXT | 封面媒体 id |
| media_count | INTEGER | 媒体数（缓存） |
| sort_order | INTEGER | 排序 |
| created_at / updated_at | TEXT | ISO 时间 |

## Media

| 列 | 类型 | 说明 |
|---|---|---|
| id | TEXT PK | UUID 或路径哈希 |
| album_id | TEXT FK | 所属相册 |
| file_name | TEXT | 文件名 |
| local_path / remote_path | TEXT | 本地/云端路径 |
| mime_type / media_type | TEXT | MIME 与 photo/video |
| file_size | INTEGER | 字节 |
| date_taken | TEXT | 拍摄/展示时间（ISO） |
| modified_time | TEXT | 文件修改时间 |
| width / height / duration | INTEGER | 尺寸与时长（秒） |
| thumbnail_path | TEXT | 缩略图缓存路径 |
| sync_status | TEXT | 见下 |
| etag / last_modified | TEXT | 远端校验信息 |

索引：`album_id`、`date_taken`、`sync_status`、`remote_path`

## SyncTasks（同步队列持久化）

| 列 | 说明 |
|---|---|
| id / task_type | UUID；mkcol/upload/download/delete/move/metadata |
| album_id / album_name | 所属相册 |
| file_name / local_path / remote_path | 文件定位 |
| status | PENDING/RUNNING/PAUSED/DONE/FAILED/CANCELED |
| bytes_done / bytes_total | 断点续传进度 |
| retry_count / error_message | 重试与错误 |
| created_at / updated_at | 时间 |

## SyncHistory / CacheEntries / AppSettings / SchemaVersion

- SyncHistory：操作审计（任务 id、动作、结果）
- CacheEntries：缓存索引（类型、源键、缓存路径、大小）
- AppSettings：key-value 通用设置（主题等）
- SchemaVersion：迁移版本号，升级只跑一次增量迁移

## 迁移机制

`DatabaseManager::runMigrations()` 按版本递增执行；
新增字段通过 `ALTER TABLE` 在版本分支中执行，绝不在启动时重复执行。
