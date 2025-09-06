#include <QVideoWidget>
#include <QClipboard>
#include <QGuiApplication>
#include <QPainter>
#include <QMessageBox>

#include <QGraphicsColorizeEffect>

#include "mainwindow.h"
#include "ui_mainwindow.h"


#define SHOT_INTERVAL 5
#define SHOT_WIDTH 10

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    mTransform.scale(-1, 1);

    mTimerInterval = SHOT_INTERVAL;
    ui->spinInterval->setValue(SHOT_INTERVAL);
    ui->spinWidth->setValue(SHOT_WIDTH);

    ui->progress->setValue(0);
    ui->btnSave->setEnabled(false);

    mImageCapture = new QImageCapture;
    mCaptureSession.setImageCapture(mImageCapture);


    // ui->video is hidden
    mCamera.reset(new QCamera(QMediaDevices::defaultVideoInput()));
    mCaptureSession.setCamera(mCamera.data());
    mCaptureSession.setVideoOutput(ui->video);

    QCamera::Features features = mCamera->supportedFeatures();
    ui->checkColorTemperature->setChecked(features & QCamera::Feature::ColorTemperature);
    ui->checkCustomFocusPoint->setChecked(features & QCamera::Feature::CustomFocusPoint);
    ui->checkExposureCompensation->setChecked(features & QCamera::Feature::ExposureCompensation);
    ui->checkFocusDistance->setChecked(features & QCamera::Feature::FocusDistance);
    ui->checkIsoSensitivity->setChecked(features & QCamera::Feature::IsoSensitivity);
    ui->checkManualExposureTime->setChecked(features & QCamera::Feature::ManualExposureTime);


    connect(mImageCapture, &QImageCapture::imageCaptured, this, &MainWindow::onCaptureImage);
    mCamera->start();

    ui->video->hide();
    ui->result->show();

    mImageCapture->capture();
}


void MainWindow::onCaptureImage(int requestId, const QImage &img)
{
    Q_UNUSED(requestId);

    // Allocate image and initialize progress bar
    if( mImage.width() <= 0) {
        ui->progress->setMaximum(img.width() / mWidth);
        ui->result->setMaximumHeight(ui->result->width() * img.height() / img.width());
        mImage = img.transformed(mTransform);

        QSize res = img.size();
        ui->labelFormat->setText( QString("%1x%2").arg(res.width()).arg(res.height()) );

        //ui->result->setMinimumWidth(ui->result->width() );
        //ui->result->setMinimumHeight(ui->result->width() * res.height() / res.width() );
    }

    if( isStarted() ){
        // Copy to current frame to display
        QImage resultImage(img.transformed(mTransform));

        // Accumulate new frame rectangle with specified mWidth
        QPainter p1(&mImage);
        QRect rectAccu(mPosition, 0, mWidth, mImage.height());
        p1.drawImage(rectAccu, resultImage, rectAccu);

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
            ui->result->setImage(img.transformed(mTransform));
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

