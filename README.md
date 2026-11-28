# FenSu Cloud Album（D版 · 第一版）

以 Google Photos Android 版为 UI 参考的 **WebDAV 云相册**。

- 平台：**Android 优先**，可扩展 Linux / Windows
- 技术栈：C++20 · Qt 6 · QML（Material 3）· SQLite · Qt Network（WebDAV 自行实现）
- 版本：0.1.0（D版）

## 功能

| 模块 | 状态 |
|---|---|
| WebDAV 客户端（PROPFIND/GET/PUT/DELETE/MKCOL/MOVE/COPY/HEAD） | ✅ |
| 大文件流式传输（分块、断点续传、Range） | ✅ |
| 增量同步（文件夹级任务、队列、指数退避重试、状态持久化） | ✅ |
| 相册 = WebDAV `Photos/` 下一级文件夹 | ✅ |
| 全部照片日期分组 + 日期时间线 + 多选模式 | ✅ |
| 缩略图异步生成（后台线程、去重、缓存） | ✅ |
| 照片查看器（缩放、滑动、视频播放） | ✅ |
| 照片编辑器（自动/剪裁/调整/滤镜，非破坏性） | ✅ |
| 修改日期和时间 | ✅ |
| Android Keystore 凭据存储 + 后台备份 Worker | ✅ |
| 深色/浅色主题 | ✅ |

**D版明确排除**：地点/地图/腾讯地图 API、AI 回忆、魔术橡皮擦等。

## 目录结构

```
FenSuCloudAlbum/
├── CMakeLists.txt
├── src/
│   ├── core/          # 跨平台业务逻辑（WebDAV/Sync/Database/Media/Thumbnail/Cache/Editor）
│   ├── platform/      # 平台适配层（android/linux/windows）
│   └── app/           # AppContext：QML ↔ C++ 桥接 + main.cpp
├── qml/
│   ├── pages/         # 相册/全部照片/搜索/设置等页面
│   ├── components/    # 卡片、工具栏、弹层
│   ├── dialogs/       # 对话框
│   ├── editor/        # 编辑器页面
│   ├── viewer/        # 查看器
│   └── theme/         # Material 3 主题与图标
├── android/           # Android 工程（Manifest/Gradle/Kotlin 平台层）
├── tests/             # Qt Test 单元测试
├── docs/              # 设计文档
└── resources/
```

## 构建

### 桌面（Linux）

```bash
sudo apt install qt6-base-dev qt6-declarative-dev qt6-multimedia-dev qt6-svg-dev cmake ninja-build
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
./build/FenSuCloudAlbum
```

### Windows

用 Qt Online Installer 安装 Qt 6.5+（MSVC + Qt Multimedia + Qt Svg），在 Qt Creator 中打开 `CMakeLists.txt` 直接构建。

### Android

1. 安装 Qt for Android（Android SDK + NDK 由 Qt 安装器管理）
2. Qt Creator → 打开工程 → 选择 Android Kit → 构建 APK
3. 或命令行：

```bash
cmake -S . -B build-android -G Ninja \
  -DCMAKE_PREFIX_PATH=$QT_ANDROID_PATH \
  -DCMAKE_TOOLCHAIN_FILE=$QT_ANDROID_PATH/lib/cmake/Qt6/qt.toolchain.cmake \
  -DANDROID_SDK_ROOT=$ANDROID_SDK_ROOT \
  -DANDROID_NDK_ROOT=$ANDROID_NDK_ROOT
cmake --build build-android --target apk
```

### CI（GitHub Actions）

`.github/workflows/build.yml` 已配置 Linux / Windows / Android 三平台构建。

## 测试

```bash
ctest --test-dir build --output-on-failure
```

## WebDAV 服务器要求

- 支持 PROPFIND（Depth 1）/ PUT / GET / DELETE / MKCOL / MOVE / COPY
- 建议支持 Range 与 Content-Range（断点续传），不支持时自动回退
- 推荐：Nextcloud / ownCloud / Apache mod_dav / nginx-dav-ext-module

云端目录约定：根目录下的 `Photos/` 文件夹为相册根，其一
级子文件夹显示为相册。

## 已知限制（D版）

- 视频缩略图为占位（后续版本接入帧提取）
- 编辑器裁剪为比例预置，自由拖动裁剪框待完善
- 地点、回忆、AI 编辑为后续版本
- 桌面版凭据存储为权限受限的本地文件（Android 使用 Keystore）

详见 [docs/](./docs/)。
