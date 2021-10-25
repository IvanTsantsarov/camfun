#include <QVideoWidget>
#include <QClipboard>
#include <QGuiApplication>
#include <QPainter>
#include <QMessageBox>

#include "mainwindow.h"
#include "ui_mainwindow.h"


#define SHOT_INTERVAL 5
#define SHOT_WIDTH 10

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    mTimerInterval = SHOT_INTERVAL;
    ui->spinInterval->setValue(SHOT_INTERVAL);
    ui->spinWidth->setValue(SHOT_WIDTH);

    ui->progress->setValue(0);
    ui->btnSave->setEnabled(false);

    mImageCapture = new QImageCapture;
    mCaptureSession.setImageCapture(mImageCapture);

    mCamera.reset(new QCamera(QMediaDevices::defaultVideoInput()));
    mCaptureSession.setCamera(mCamera.data());
    mCaptureSession.setVideoOutput(ui->video);

    connect(mImageCapture, &QImageCapture::imageCaptured, this, &MainWindow::onCaptureImage);
    mCamera->start();

    ui->video->hide();
    ui->result->show();

    mImageCapture->capture();
}


void MainWindow::onCaptureImage(int requestId, const QImage &img)
{
    Q_UNUSED(requestId);


    if( mImage.width() <= 0) {
        // Allocate image
        ui->progress->setMaximum(img.width() / mWidth);
        ui->result->setMaximumHeight(ui->result->width() * img.height() / img.width());
        mImage = img;
    }

    if( isStarted() ){
        // Copy to current frame to display
        QImage resultImage(img);

        // Accumulate new frame rectangle with specified mWidth
        QPainter p1(&mImage);
        QRect rectAccu(mPosition, 0, mWidth, mImage.height());
        p1.drawImage(rectAccu, img, rectAccu);

        // Draw accumulated image
        QPainter p2(&resultImage);

        // width till scan line
        int widthScan = mPosition + mWidth;

        QRect rectOld(0, 0, widthScan, mImage.height());
        p2.drawImage(rectOld, mImage, rectOld);

        // Draw scanning line
        p2.setPen( QPen(QColor(0, 255, 255), mWidth) );
        p2.drawLine( mPosition, 0, mPosition, mImage.height());

        // Show image
        ui->result->setImage(resultImage);
    }else {
        if( isIdle() ) {
            ui->result->setImage(img);
        }else {
            ui->result->setImage(mImage);
        }
    }

    ui->progress->setValue(mPosition / mWidth);


    if( isStarted() ) {
        if( mPosition < (mImage.width() - mWidth)) {
            mPosition +=  mWidth;
        }else {
            mState = State::Finished;
            ui->btnStart->setText("Cam On");
            ui->btnSave->setEnabled(true);
        }
    }

    mTimer.singleShot( mTimerInterval, this, SLOT(onSingleShot()) );
}



MainWindow::~MainWindow()
{
    delete ui;
}

bool MainWindow::start()
{
    mTimerInterval = ui->spinWidth->value();
    mWidth = ui->spinWidth->value();

    mPosition = 0;
    if( isIdle() ) {
        mState = State::Started;
        ui->btnStart->setText("Stop");
        ui->progress->setValue(0);
        ui->progress->setMinimum(0);
        ui->btnSave->setEnabled(false);
    } else
    if( isFinished() ) {
        mState = State::Idle;
        ui->btnSave->setEnabled(false);
        ui->btnStart->setText("Start");
    } else
    if( isStarted() ) {
        mState = State::Finished;
        ui->btnSave->setEnabled(true);
        ui->btnStart->setText("Cam On");
    }

    return true;
}


void MainWindow::on_btnStart_clicked()
{
    start();
}

void MainWindow::onSingleShot()
{
    mImageCapture->capture();
}



void ResultWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.drawImage( rect(), mImage );
}

ResultWidget::ResultWidget(QWidget *parent) : QWidget(parent)
{

}

void ResultWidget::setImage(const QImage &image)
{
    mImage = image;
    update();
}



void MainWindow::on_btnSave_clicked()
{
    QGuiApplication::clipboard()->setImage(mImage);
    QMessageBox::information(this, windowTitle(), "Copied to clipboard.");
}

