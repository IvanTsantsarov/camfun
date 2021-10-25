#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QCamera>
#include <QTimer>
#include <QImageCapture>
#include <QMediaCaptureSession>
#include <QMediaDevices>
#include <QScopedPointer>
#include <QTransform>


QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE


class ResultWidget : public QWidget
{
    Q_OBJECT

    QImage mImage;

    void paintEvent(QPaintEvent *);

public:
    ResultWidget(QWidget* parent = nullptr);
    void setImage(const QImage& image);
};


class MainWindow : public QMainWindow
{
    Q_OBJECT

    enum State{
        Idle = 0,
        Started = 1,
        Finished = 2
    };

    State mState = Idle;

    inline bool isStarted(){ return State::Started == mState; }
    inline bool isIdle(){ return State::Idle == mState; }
    inline bool isFinished(){ return State::Finished == mState; }


    QImageCapture *mImageCapture = nullptr;
    QMediaCaptureSession mCaptureSession;
    QScopedPointer<QCamera> mCamera;
    QTimer mTimer;

    QTransform mTransform;

    int mPosition = -1;
    int mWidth = -1;
    int mTimerInterval = -1;

    QImage mImage;

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    bool start();

private slots:
    void on_btnStart_clicked();
    void onSingleShot();
    void onCaptureImage(int requestId, const QImage& img);


    void on_btnSave_clicked();

private:
    Ui::MainWindow *ui;
};
#endif // MAINWINDOW_H
