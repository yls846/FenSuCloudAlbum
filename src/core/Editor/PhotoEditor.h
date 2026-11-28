#pragma once

#include <QObject>
#include <QString>
#include <QImage>
#include <QVariantMap>

// 非破坏性照片编辑器。
// 原始文件不被覆盖；编辑参数 + 预览 -> 用户确认 -> 生成新文件。
// 超大文件使用 QImageReader 降采样预览，保存时按参数重新处理。
class PhotoEditor : public QObject
{
    Q_OBJECT
public:
    explicit PhotoEditor(QObject *parent = nullptr);

    // 打开编辑会话：载入降采样预览（maxDim 限制内存）
    Q_INVOKABLE bool open(const QString &sourcePath, int maxDim = 2048);

    // 调整参数（亮度/对比度/饱和度/色温/锐度/高光/阴影/黑色/白色）
    Q_INVOKABLE void adjust(const QVariantMap &params);
    // 自动增强
    Q_INVOKABLE void autoEnhance();
    // 裁剪（比例、区域）
    Q_INVOKABLE void crop(const QRect &rect);
    // 旋转 90° 倍数
    Q_INVOKABLE void rotate(int degrees);
    // 翻转
    Q_INVOKABLE void flip(bool horizontal);
    // 滤镜
    Q_INVOKABLE void applyFilter(const QString &filterName, double strength);

    Q_INVOKABLE void reset();
    Q_INVOKABLE void undo();
    Q_INVOKABLE bool canUndo() const;

    // 预览图（QImage 转为共享内存供 QML 显示）
    Q_INVOKABLE QImage preview() const;

    // 保存：生成新文件（saveCopy）或替换（saveOverwrite，保留 .orig 备份）
    Q_INVOKABLE bool saveCopy(const QString &destPath, int quality = 95);
    Q_INVOKABLE bool saveOverwrite(int quality = 95);

    Q_INVOKABLE QString sourcePath() const { return m_sourcePath; }

signals:
    void previewChanged();
    void errorOccurred(const QString &message);

private:
    void pushUndo();
    QImage applyAdjustments(const QImage &img, const QVariantMap &params) const;

    QString m_sourcePath;
    QImage m_original;     // 降采样后的工作底图
    QImage m_current;      // 当前编辑结果
    QVariantMap m_params;
    QRect m_cropRect;
    QList<QImage> m_undoStack;
};
