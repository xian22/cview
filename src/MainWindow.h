#pragma once

#include <QMainWindow>
#include <QPixmap>
#include <QPointer>
#include <QStringList>

class QLabel;
class QLineEdit;
class QPushButton;
class GridViewWindow;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(const QString &dirPath, QWidget *parent = nullptr);

    void selectFile(const QString &absolutePath);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;

private slots:
    void onPrev();
    void onNext();
    void onFilterChanged();
    void onOpenGridView();
    void onGridImageSelected(const QString &path);

private:
    void reloadFiles();
    void showCurrent();
    void rescalePixmap();
    QStringList currentExtensions() const;

    QString m_dirPath;
    QStringList m_files;
    int m_index = 0;

    QLabel *m_imageLabel = nullptr;
    QLabel *m_statusLabel = nullptr;
    QLineEdit *m_filterEdit = nullptr;
    QPushButton *m_prevBtn = nullptr;
    QPushButton *m_nextBtn = nullptr;
    QPushButton *m_gridBtn = nullptr;

    QPointer<GridViewWindow> m_gridView;
    QPixmap m_currentPixmap;
};
