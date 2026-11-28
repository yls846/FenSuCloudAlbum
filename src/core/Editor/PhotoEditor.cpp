#include "Editor/PhotoEditor.h"

#include <QImageReader>
#include <QImageWriter>
#include <QFileInfo>
#include <QDir>
#include <QPainter>
#include <QDebug>

PhotoEditor::PhotoEditor(QObject *parent)
    : QObject(parent)
{
}

bool PhotoEditor::open(const QString &sourcePath, int maxDim)
{
    QImageReader reader(sourcePath);
    reader.setAutoTransform(true);
    const QSize orig = reader.size();
    if (!orig.isValid()) {
        emit errorOccurred(tr("无法读取图片"));
        return false;
    }
    // 降采样读取，限制内存
    QSize scaled = orig;
    scaled.scale(maxDim, maxDim, Qt::KeepAspectRatio);
    reader.setScaledSize(scaled);
    m_original = reader.read();
    if (m_original.isNull()) {
        emit errorOccurred(tr("图片解码失败"));
        return false;
    }
    m_sourcePath = sourcePath;
    m_current = m_original;
    m_params.clear();
    m_cropRect = QRect();
    m_undoStack.clear();
    emit previewChanged();
    return true;
}

void PhotoEditor::pushUndo()
{
    if (m_undoStack.size() > 20)
        m_undoStack.removeFirst();
    m_undoStack.append(m_current);
}

void PhotoEditor::adjust(const QVariantMap &params)
{
    pushUndo();
    m_params = params;
    m_current = applyAdjustments(m_original, m_params);
    if (!m_cropRect.isNull() && m_cropRect.isValid())
        m_current = m_current.copy(m_cropRect);
    emit previewChanged();
}

QImage PhotoEditor::applyAdjustments(const QImage &img, const QVariantMap &params) const
{
    QImage out = img.convertToFormat(QImage::Format_ARGB32);

    const double brightness = params.value(QStringLiteral("brightness"), 0.0).toDouble();
    const double contrast = params.value(QStringLiteral("contrast"), 0.0).toDouble();
    const double saturation = params.value(QStringLiteral("saturation"), 0.0).toDouble();
    const double temperature = params.value(QStringLiteral("temperature"), 0.0).toDouble();
    const double sharpness = params.value(QStringLiteral("sharpness"), 0.0).toDouble();
    const double highlights = params.value(QStringLiteral("highlights"), 0.0).toDouble();
    const double shadows = params.value(QStringLiteral("shadows"), 0.0).toDouble();
    const double blacks = params.value(QStringLiteral("blacks"), 0.0).toDouble();
    const double whites = params.value(QStringLiteral("whites"), 0.0).toDouble();

    const double contrastFactor = 1.0 + contrast / 100.0;
    const int b = int(brightness * 2.55);

    for (int y = 0; y < out.height(); ++y) {
        QRgb *line = reinterpret_cast<QRgb *>(out.scanLine(y));
        for (int x = 0; x < out.width(); ++x) {
            QRgb px = line[x];
            double r = qRed(px);
            double g = qGreen(px);
            double bch = qBlue(px);

            // 亮度
            r += b; g += b; bch += b;

            // 对比度
            r = (r - 128.0) * contrastFactor + 128.0;
            g = (g - 128.0) * contrastFactor + 128.0;
            bch = (bch - 128.0) * contrastFactor + 128.0;

            // 色温：正值偏暖（加红减蓝），负值偏冷
            r += temperature * 0.8;
            bch -= temperature * 0.8;

            // 高光/阴影（按亮度加权）
            const double lum = 0.299 * r + 0.587 * g + 0.114 * bch;
            const double hl = qBound(0.0, (lum - 128.0) / 128.0, 1.0);
            const double sh = 1.0 - hl;
            r += highlights * hl * 0.6 - shadows * sh * 0.6;
            g += highlights * hl * 0.6 - shadows * sh * 0.6;
            bch += highlights * hl * 0.6 - shadows * sh * 0.6;

            // 黑/白色阶
            r += (r < 128 ? blacks : whites) * 0.4;
            g += (g < 128 ? blacks : whites) * 0.4;
            bch += (bch < 128 ? blacks : whites) * 0.4;

            // 饱和度（HSL 近似）
            if (saturation != 0.0) {
                const double avg = (r + g + bch) / 3.0;
                const double s = 1.0 + saturation / 100.0;
                r = avg + (r - avg) * s;
                g = avg + (g - avg) * s;
                bch = avg + (bch - avg) * s;
            }

            line[x] = qRgba(qBound(0, int(r), 255), qBound(0, int(g), 255),
                            qBound(0, int(bch), 255), qAlpha(px));
        }
    }

    // 锐度：3x3 拉普拉斯锐化
    if (sharpness > 0.01) {
        const QImage src = out;
        const double amount = sharpness / 50.0;
        for (int y = 1; y < out.height() - 1; ++y) {
            const QRgb *up = reinterpret_cast<const QRgb *>(src.constScanLine(y - 1));
            const QRgb *mid = reinterpret_cast<const QRgb *>(src.constScanLine(y));
            const QRgb *dn = reinterpret_cast<const QRgb *>(src.constScanLine(y + 1));
            QRgb *line = reinterpret_cast<QRgb *>(out.scanLine(y));
            for (int x = 1; x < out.width() - 1; ++x) {
                for (int c = 0; c < 3; ++c) {
                    const int shift = c * 8;
                    const auto ch = [shift](QRgb p) { return (p >> shift) & 0xff; };
                    const double lap = -ch(up[x]) - ch(mid[x-1]) + 5.0 * ch(mid[x]) - ch(mid[x+1]) - ch(dn[x]) - 0.5 * ch(up[x]) ;
                    double v = ch(mid[x]) + (lap - ch(mid[x])) * amount;
                    v = qBound(0.0, v, 255.0);
                    line[x] = (line[x] & ~(0xff << shift)) | (int(v) << shift);
                }
            }
        }
    }

    return out;
}

void PhotoEditor::autoEnhance()
{
    // 直方图拉伸式自动增强
    pushUndo();
    int minV[3] = {255, 255, 255};
    int maxV[3] = {0, 0, 0};
    for (int y = 0; y < m_original.height(); ++y) {
        const QRgb *line = reinterpret_cast<const QRgb *>(m_original.constScanLine(y));
        for (int x = 0; x < m_original.width(); ++x) {
            const QRgb px = line[x];
            minV[0] = qMin(minV[0], qRed(px));
            maxV[0] = qMax(maxV[0], qRed(px));
            minV[1] = qMin(minV[1], qGreen(px));
            maxV[1] = qMax(maxV[1], qGreen(px));
            minV[2] = qMin(minV[2], qBlue(px));
            maxV[2] = qMax(maxV[2], qBlue(px));
        }
    }
    QVariantMap p;
    if (maxV[0] - minV[0] < 40)
        p[QStringLiteral("brightness")] = 8.0;
    else
        p[QStringLiteral("contrast")] = 12.0;
    p[QStringLiteral("saturation")] = 6.0;
    adjust(p);
}

void PhotoEditor::crop(const QRect &rect)
{
    pushUndo();
    m_cropRect = rect;
    m_current = m_original.copy(rect);
    emit previewChanged();
}

void PhotoEditor::rotate(int degrees)
{
    pushUndo();
    QTransform t;
    t.rotate(degrees);
    m_current = m_current.transformed(t, Qt::SmoothTransformation);
    emit previewChanged();
}

void PhotoEditor::flip(bool horizontal)
{
    pushUndo();
    m_current = m_current.mirrored(horizontal, !horizontal);
    emit previewChanged();
}

void PhotoEditor::applyFilter(const QString &filterName, double strength)
{
    pushUndo();
    QVariantMap p = m_params;
    if (filterName == QLatin1String("vivid")) {
        p[QStringLiteral("saturation")] = 40.0 * strength;
        p[QStringLiteral("contrast")] = 15.0 * strength;
    } else if (filterName == QLatin1String("mono")) {
        // 黑白：饱和度 -100
        p[QStringLiteral("saturation")] = -100.0;
    } else if (filterName == QLatin1String("warm")) {
        p[QStringLiteral("temperature")] = 30.0 * strength;
    } else if (filterName == QLatin1String("cool")) {
        p[QStringLiteral("temperature")] = -30.0 * strength;
    } else if (filterName == QLatin1String("fade")) {
        p[QStringLiteral("contrast")] = -20.0 * strength;
        p[QStringLiteral("brightness")] = 10.0 * strength;
    }
    m_params = p;
    m_current = applyAdjustments(m_original, m_params);
    emit previewChanged();
}

void PhotoEditor::reset()
{
    pushUndo();
    m_params.clear();
    m_cropRect = QRect();
    m_current = m_original;
    emit previewChanged();
}

void PhotoEditor::undo()
{
    if (m_undoStack.isEmpty())
        return;
    m_current = m_undoStack.takeLast();
    emit previewChanged();
}

bool PhotoEditor::canUndo() const
{
    return !m_undoStack.isEmpty();
}

QImage PhotoEditor::preview() const
{
    return m_current;
}

bool PhotoEditor::saveCopy(const QString &destPath, int quality)
{
    if (m_current.isNull())
        return false;
    QDir().mkpath(QFileInfo(destPath).absolutePath());
    return m_current.save(destPath, "JPG", quality);
}

bool PhotoEditor::saveOverwrite(int quality)
{
    if (m_sourcePath.isEmpty() || m_current.isNull())
        return false;
    // 保留原始文件能力：先备份 .orig（只备份一次）
    const QString backup = m_sourcePath + QStringLiteral(".orig");
    if (!QFileInfo::exists(backup))
        QFile::copy(m_sourcePath, backup);
    return saveCopy(m_sourcePath, quality);
}
