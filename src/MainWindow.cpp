#include "MainWindow.h"
#include "GridViewWindow.h"

#include <QApplication>
#include <QDir>
#include <QEvent>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QImageReader>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRegularExpression>
#include <QResizeEvent>
#include <QSet>
#include <QVBoxLayout>
#include <QWidget>

namespace {
QSet<QString> supportedExtensions() {
    QSet<QString> exts;
    const auto formats = QImageReader::supportedImageFormats();
    for (const QByteArray &fmt : formats) {
        exts.insert(QString::fromLatin1(fmt).toLower());
    }
    return exts;
}
}

MainWindow::MainWindow(const QString &dirPath, QWidget *parent)
    : QMainWindow(parent), m_dirPath(dirPath) {
    setWindowTitle(QStringLiteral("cview — %1").arg(dirPath));

    auto *central = new QWidget(this);
    auto *layout = new QVBoxLayout(central);

    m_imageLabel = new QLabel(central);
    m_imageLabel->setAlignment(Qt::AlignCenter);
    m_imageLabel->setMinimumSize(480, 360);
    m_imageLabel->setStyleSheet(QStringLiteral("background: #1a1a1a; color: #ccc;"));
    m_imageLabel->setText(QStringLiteral("Loading..."));
    layout->addWidget(m_imageLabel, 1);

    m_statusLabel = new QLabel(central);
    m_statusLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(m_statusLabel);

    auto *controls = new QHBoxLayout();
    m_prevBtn = new QPushButton(QStringLiteral("◀ Prev"), central);
    m_nextBtn = new QPushButton(QStringLiteral("Next ▶"), central);
    m_prevBtn->setFocusPolicy(Qt::NoFocus);
    m_nextBtn->setFocusPolicy(Qt::NoFocus);

    m_filterEdit = new QLineEdit(central);
    m_filterEdit->setPlaceholderText(
        QStringLiteral("Filter by extension (e.g. png,jpg) — blank = all"));
    m_filterEdit->setClearButtonEnabled(true);
    m_filterEdit->setFocusPolicy(Qt::ClickFocus);

    m_gridBtn = new QPushButton(QStringLiteral("Grid View"), central);
    m_gridBtn->setFocusPolicy(Qt::NoFocus);

    controls->addWidget(m_prevBtn);
    controls->addWidget(m_nextBtn);
    controls->addWidget(m_filterEdit, 1);
    controls->addWidget(m_gridBtn);
    layout->addLayout(controls);

    setCentralWidget(central);
    resize(960, 720);

    connect(m_prevBtn, &QPushButton::clicked, this, &MainWindow::onPrev);
    connect(m_nextBtn, &QPushButton::clicked, this, &MainWindow::onNext);
    connect(m_filterEdit, &QLineEdit::textChanged, this, &MainWindow::onFilterChanged);
    connect(m_gridBtn, &QPushButton::clicked, this, &MainWindow::onOpenGridView);

    qApp->installEventFilter(this);

    reloadFiles();
}

QStringList MainWindow::currentExtensions() const {
    const QString text = m_filterEdit->text().trimmed();
    if (text.isEmpty()) return {};

    const QStringList parts =
        text.split(QRegularExpression(QStringLiteral("[,\\s]+")), Qt::SkipEmptyParts);

    QStringList norm;
    norm.reserve(parts.size());
    for (QString p : parts) {
        if (p.startsWith(QLatin1Char('.'))) p = p.mid(1);
        norm << p.toLower();
    }
    return norm;
}

void MainWindow::reloadFiles() {
    QDir dir(m_dirPath);
    const QStringList userFilter = currentExtensions();
    const QSet<QString> supported = supportedExtensions();

    const QString prevPath =
        (!m_files.isEmpty() && m_index >= 0 && m_index < m_files.size())
            ? m_files[m_index]
            : QString();

    QStringList result;
    const auto entries = dir.entryInfoList(QDir::Files, QDir::Name | QDir::IgnoreCase);
    for (const QFileInfo &info : entries) {
        const QString ext = info.suffix().toLower();
        if (!supported.contains(ext)) continue;
        if (!userFilter.isEmpty() && !userFilter.contains(ext)) continue;
        result << info.absoluteFilePath();
    }
    m_files = result;

    int newIdx = m_files.indexOf(prevPath);
    if (newIdx < 0) newIdx = 0;
    if (newIdx >= m_files.size()) newIdx = 0;
    m_index = newIdx;

    showCurrent();

    if (m_gridView) {
        m_gridView->setImages(m_files);
    }
}

void MainWindow::showCurrent() {
    if (m_files.isEmpty()) {
        m_imageLabel->setPixmap(QPixmap());
        m_imageLabel->setText(QStringLiteral("No images found in this directory."));
        m_currentPixmap = QPixmap();
        m_statusLabel->setText(QString());
        m_prevBtn->setEnabled(false);
        m_nextBtn->setEnabled(false);
        return;
    }
    m_prevBtn->setEnabled(m_files.size() > 1);
    m_nextBtn->setEnabled(m_files.size() > 1);

    const QString &path = m_files[m_index];
    QImageReader reader(path);
    reader.setAutoTransform(true);
    const QImage img = reader.read();
    if (img.isNull()) {
        m_currentPixmap = QPixmap();
        m_imageLabel->setPixmap(QPixmap());
        m_imageLabel->setText(
            QStringLiteral("Failed to load:\n%1\n\n%2").arg(path, reader.errorString()));
    } else {
        m_currentPixmap = QPixmap::fromImage(img);
        rescalePixmap();
    }
    m_statusLabel->setText(QStringLiteral("[%1 / %2]  %3")
                               .arg(m_index + 1)
                               .arg(m_files.size())
                               .arg(QFileInfo(path).fileName()));
}

void MainWindow::rescalePixmap() {
    if (m_currentPixmap.isNull()) return;
    m_imageLabel->setPixmap(m_currentPixmap.scaled(
        m_imageLabel->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation));
}

void MainWindow::resizeEvent(QResizeEvent *event) {
    QMainWindow::resizeEvent(event);
    rescalePixmap();
}

bool MainWindow::eventFilter(QObject *watched, QEvent *event) {
    if (event->type() != QEvent::KeyPress) {
        return QMainWindow::eventFilter(watched, event);
    }

    // Let the filter edit consume arrow keys for cursor movement.
    if (m_filterEdit && m_filterEdit->hasFocus()) {
        return QMainWindow::eventFilter(watched, event);
    }

    // Don't steal keys from other top-level windows (e.g. the grid view).
    QWidget *fw = QApplication::focusWidget();
    if (fw && fw->window() != this) {
        return QMainWindow::eventFilter(watched, event);
    }

    auto *ke = static_cast<QKeyEvent *>(event);
    switch (ke->key()) {
        case Qt::Key_Left:
        case Qt::Key_Up:
        case Qt::Key_PageUp:
        case Qt::Key_Backspace:
            onPrev();
            return true;
        case Qt::Key_Right:
        case Qt::Key_Down:
        case Qt::Key_PageDown:
        case Qt::Key_Space:
            onNext();
            return true;
        case Qt::Key_Home:
            if (!m_files.isEmpty()) { m_index = 0; showCurrent(); }
            return true;
        case Qt::Key_End:
            if (!m_files.isEmpty()) { m_index = m_files.size() - 1; showCurrent(); }
            return true;
        case Qt::Key_Escape:
            if (m_filterEdit) m_filterEdit->clearFocus();
            return true;
        default:
            break;
    }
    return QMainWindow::eventFilter(watched, event);
}

void MainWindow::onPrev() {
    if (m_files.isEmpty()) return;
    m_index = (m_index - 1 + m_files.size()) % m_files.size();
    showCurrent();
}

void MainWindow::onNext() {
    if (m_files.isEmpty()) return;
    m_index = (m_index + 1) % m_files.size();
    showCurrent();
}

void MainWindow::onFilterChanged() {
    reloadFiles();
}

void MainWindow::onOpenGridView() {
    if (!m_gridView) {
        m_gridView = new GridViewWindow(nullptr);
        connect(m_gridView.data(), &GridViewWindow::imageSelected,
                this, &MainWindow::onGridImageSelected);
    }
    m_gridView->setImages(m_files);
    m_gridView->show();
    m_gridView->raise();
    m_gridView->activateWindow();
}

void MainWindow::onGridImageSelected(const QString &path) {
    const int idx = m_files.indexOf(path);
    if (idx >= 0) {
        m_index = idx;
        showCurrent();
        raise();
        activateWindow();
    }
}

void MainWindow::selectFile(const QString &absolutePath) {
    const int idx = m_files.indexOf(absolutePath);
    if (idx >= 0) {
        m_index = idx;
        showCurrent();
    }
}
