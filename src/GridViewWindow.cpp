#include "GridViewWindow.h"

#include <QFileInfo>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QImageReader>
#include <QLabel>
#include <QMouseEvent>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QSlider>
#include <QVBoxLayout>
#include <QWidget>

ThumbnailLabel::ThumbnailLabel(QString path, QWidget *parent)
    : QLabel(parent), m_path(std::move(path)) {
    setAlignment(Qt::AlignCenter);
    setCursor(Qt::PointingHandCursor);
    setStyleSheet(QStringLiteral(
        "border: 1px solid #444;"
        "background: #111;"
        "color: #ccc;"
        "padding: 4px;"));
    setToolTip(QFileInfo(m_path).fileName());
}

void ThumbnailLabel::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        emit clicked(m_path);
    }
    QLabel::mousePressEvent(event);
}

GridViewWindow::GridViewWindow(QWidget *parent)
    : QWidget(parent, Qt::Window) {
    setWindowTitle(QStringLiteral("cview — grid"));
    resize(1100, 800);

    auto *layout = new QVBoxLayout(this);

    auto *topBar = new QHBoxLayout();
    auto *sizeLabel = new QLabel(QStringLiteral("Thumbnail size:"), this);
    auto *sizeSlider = new QSlider(Qt::Horizontal, this);
    sizeSlider->setRange(80, 480);
    sizeSlider->setValue(m_thumbSize);
    sizeSlider->setMaximumWidth(260);
    topBar->addWidget(sizeLabel);
    topBar->addWidget(sizeSlider);
    topBar->addStretch(1);
    layout->addLayout(topBar);

    m_scroll = new QScrollArea(this);
    m_scroll->setWidgetResizable(true);
    m_scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    m_container = new QWidget(m_scroll);
    m_grid = new QGridLayout(m_container);
    m_grid->setSpacing(8);
    m_grid->setContentsMargins(8, 8, 8, 8);
    m_container->setLayout(m_grid);

    m_scroll->setWidget(m_container);
    layout->addWidget(m_scroll, 1);

    connect(sizeSlider, &QSlider::valueChanged, this, [this](int v) {
        m_thumbSize = v;
        rebuildGrid();
    });
}

void GridViewWindow::setImages(const QStringList &files) {
    m_files = files;
    rebuildGrid();
}

int GridViewWindow::computeColumns() const {
    const int viewportW = m_scroll->viewport()->width();
    const int spacing = m_grid->spacing();
    const int margins = m_grid->contentsMargins().left() + m_grid->contentsMargins().right();
    const int cellW = m_thumbSize + spacing;
    if (cellW <= 0) return 1;
    int cols = (viewportW - margins + spacing) / cellW;
    return std::max(1, cols);
}

void GridViewWindow::rebuildGrid() {
    // Tear down existing items
    QLayoutItem *item;
    while ((item = m_grid->takeAt(0)) != nullptr) {
        if (QWidget *w = item->widget()) {
            w->deleteLater();
        }
        delete item;
    }

    if (m_files.isEmpty()) return;

    m_columns = computeColumns();

    int row = 0, col = 0;
    for (const QString &path : m_files) {
        auto *cell = new QWidget(m_container);
        auto *cellLayout = new QVBoxLayout(cell);
        cellLayout->setContentsMargins(0, 0, 0, 0);
        cellLayout->setSpacing(2);

        auto *thumb = new ThumbnailLabel(path, cell);
        thumb->setFixedSize(m_thumbSize, m_thumbSize);

        QImageReader reader(path);
        reader.setAutoTransform(true);
        QSize original = reader.size();
        if (original.isValid()) {
            QSize scaled = original.scaled(
                m_thumbSize - 8, m_thumbSize - 8, Qt::KeepAspectRatio);
            reader.setScaledSize(scaled);
        }
        const QImage img = reader.read();
        if (!img.isNull()) {
            thumb->setPixmap(QPixmap::fromImage(img));
        } else {
            thumb->setText(QStringLiteral("(failed)"));
        }

        connect(thumb, &ThumbnailLabel::clicked,
                this, &GridViewWindow::imageSelected);

        auto *name = new QLabel(QFileInfo(path).fileName(), cell);
        name->setAlignment(Qt::AlignCenter);
        name->setStyleSheet(QStringLiteral("color: #ccc; font-size: 10pt;"));
        name->setWordWrap(true);
        name->setMaximumWidth(m_thumbSize);

        cellLayout->addWidget(thumb, 0, Qt::AlignHCenter);
        cellLayout->addWidget(name, 0, Qt::AlignHCenter);

        m_grid->addWidget(cell, row, col);
        if (++col >= m_columns) {
            col = 0;
            ++row;
        }
    }
}

void GridViewWindow::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
    const int newCols = computeColumns();
    if (newCols != m_columns) {
        rebuildGrid();
    }
}
