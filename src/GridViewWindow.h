#pragma once

#include <QLabel>
#include <QStringList>
#include <QWidget>

class QGridLayout;
class QScrollArea;
class QResizeEvent;
class QMouseEvent;

class ThumbnailLabel : public QLabel {
    Q_OBJECT
public:
    ThumbnailLabel(QString path, QWidget *parent = nullptr);
    QString path() const { return m_path; }

signals:
    void clicked(const QString &path);

protected:
    void mousePressEvent(QMouseEvent *event) override;

private:
    QString m_path;
};

class GridViewWindow : public QWidget {
    Q_OBJECT
public:
    explicit GridViewWindow(QWidget *parent = nullptr);
    void setImages(const QStringList &files);

signals:
    void imageSelected(const QString &path);

protected:
    void resizeEvent(QResizeEvent *event) override;

private:
    void rebuildGrid();
    int computeColumns() const;

    QScrollArea *m_scroll = nullptr;
    QWidget *m_container = nullptr;
    QGridLayout *m_grid = nullptr;

    QStringList m_files;
    int m_thumbSize = 220;
    int m_columns = 0;
};
