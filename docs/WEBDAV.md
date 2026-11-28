# WebDAV 模块说明

自行实现，基于 `QNetworkAccessManager`。

## 已实现方法

| 方法 | 说明 |
|---|---|
| PROPFIND | 目录列表；Depth 0/1；解析 Multi-Status XML（名称/大小/修改时间/ETag/类型/是否目录） |
| GET | 下载；支持 Range 断点续传；readyRead 分块写盘 |
| PUT | 上传；QFile 流式发送；支持 Content-Range 续传 |
| DELETE | 删除；404 视为已删除 |
| MKCOL | 建目录；405 视为已存在 |
| MOVE / COPY | 移动/复制（Destination + Overwrite: F） |
| HEAD | 取远端大小/ETag（续传前置检查） |
| OPTIONS | 连接测试使用 PROPFIND 代替（兼容性更广） |

## 错误处理

- 401/403 → 认证失败
- 404 → 资源不存在
- 413 → 服务器拒绝大文件
- 507 → 存储配额不足
- 416 → Range 不满足（续传起点无效）
- 超时：60 秒无数据中断
- TLS 错误：可选忽略（自签名服务器）或中止
- 网络中断：任务标记失败，由 SyncManager 指数退避重试

## 安全

- Basic Auth 凭据仅在内存中；日志中不出现密码。
- Android：凭据经 PlatformBridge → Keystore（AES/GCM）加密存储。
- 桌面：混淆后存储于仅本用户可读的文件（权限 600）。
- URL 逐段百分号编码，过滤 `..` 路径穿越。

## 大文件（≥5GB）

- 无应用层大小上限。
- 上传：`put(request, QFile*)` 流式；文件句柄由 Transfer 结构管理，
  请求结束才释放。
- 下载：`readyRead` → 8MB 块写盘；支持 Append 续写。
- 断点：上传 Content-Range / 下载 Range；服务器不支持时回退重传。
- 传输前检查磁盘空间（SyncManager 层）。
- 校验：下载后对比 Content-Length 与实际文件大小。
