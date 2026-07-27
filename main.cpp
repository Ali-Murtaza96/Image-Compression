#include <QApplication>
#include <QMainWindow>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>
#include <QFileDialog>
#include <QComboBox>
#include <QPixmap>
#include <QFile>
#include <QSizePolicy>
#include <QScreen>
#include <QGuiApplication>
#include <QDesktopServices>
#include <QUrl>
#include <QDir>
#include "Pipeline.h"

class ImageCompressorGUI : public QMainWindow {
    Q_OBJECT
private:
    ImagePipeline pipeline;
    QLabel* imageLabel;
    QLabel* statusLabel;
    QString currentFile;

    /* Helper – enable/disable action buttons */
    QPushButton* btnProcess    = nullptr;
    QPushButton* btnCompress   = nullptr;
    QPushButton* btnDecompress = nullptr;

    void setActionButtonsEnabled(bool enabled) {
        if (btnProcess)    btnProcess->setEnabled(enabled);
        if (btnCompress)   btnCompress->setEnabled(enabled);
        if (btnDecompress) btnDecompress->setEnabled(enabled);
    }

public:
    ImageCompressorGUI(QWidget* parent = nullptr) : QMainWindow(parent) {

        /* ── Central widget ── */
        QWidget* central = new QWidget(this);
        central->setObjectName("centralWidget");
        central->setAttribute(Qt::WA_StyledBackground, true); // required for bg-image

        QVBoxLayout* root = new QVBoxLayout(central);
        root->setContentsMargins(28, 28, 28, 20);
        root->setSpacing(18);

        /* ── Image preview area ── */
        imageLabel = new QLabel("No Image Loaded");
        imageLabel->setObjectName("imageLabel");
        imageLabel->setAlignment(Qt::AlignCenter);
        imageLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

        /* ── Button panel (frosted-glass card) ── */
        QWidget* buttonPanel = new QWidget();
        buttonPanel->setObjectName("buttonPanel");
        buttonPanel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

        QHBoxLayout* btnLayout = new QHBoxLayout(buttonPanel);
        btnLayout->setContentsMargins(20, 14, 20, 14);
        btnLayout->setSpacing(20); // Spacing between the TWO groups

        /* ── Group 1: Input & Processing ── */
        QHBoxLayout* group1 = new QHBoxLayout();
        group1->setSpacing(0); // Zero gap for connected buttons
        group1->setContentsMargins(0, 0, 0, 0);

        QPushButton* btnLoad = new QPushButton("⬆  Load Image");
        btnLoad->setObjectName("btnLoad");
        btnLoad->setCursor(Qt::PointingHandCursor);

        QComboBox* comboProcess = new QComboBox();
        comboProcess->addItems({
            "Grayscale",
            "Sharpen",
            "Crop  1:1",
            "Crop  16:9",
            "Crop  4:3"
        });

        btnProcess = new QPushButton("⚙  Process");
        btnProcess->setObjectName("btnProcess");
        btnProcess->setCursor(Qt::PointingHandCursor);
        btnProcess->setEnabled(false);

        group1->addWidget(btnLoad);
        group1->addWidget(comboProcess);
        group1->addWidget(btnProcess);

        /* ── Group 2: Output & Directories ── */
        QHBoxLayout* group2 = new QHBoxLayout();
        group2->setSpacing(0); // Zero gap for connected buttons
        group2->setContentsMargins(0, 0, 0, 0);

        btnCompress = new QPushButton("🗜  Compress");
        btnCompress->setObjectName("btnCompress");
        btnCompress->setCursor(Qt::PointingHandCursor);
        btnCompress->setEnabled(false);

        btnDecompress = new QPushButton("📂  Decompress");
        btnDecompress->setObjectName("btnDecompress");
        btnDecompress->setCursor(Qt::PointingHandCursor);
        btnDecompress->setEnabled(false);

        QPushButton* btnOpenDir = new QPushButton("📁  Open Folder");
        btnOpenDir->setObjectName("btnOpenDir");
        btnOpenDir->setCursor(Qt::PointingHandCursor);

        group2->addWidget(btnCompress);
        group2->addWidget(btnDecompress);
        group2->addWidget(btnOpenDir);

        /* Add both groups to the panel layout with a stretch in the middle */
        btnLayout->addLayout(group1);
        btnLayout->addStretch(1);
        btnLayout->addLayout(group2);

        /* ── Status label ── */
        statusLabel = new QLabel("Status:  Ready");
        statusLabel->setObjectName("statusLabel");
        statusLabel->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
        statusLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

        /* ── Assemble root layout ── */
        root->addWidget(imageLabel,   1);
        root->addWidget(buttonPanel,  0);
        root->addWidget(statusLabel,  0);

        setCentralWidget(central);
        setWindowTitle("Image Compression System");

        /* ── Signals ── */

        /* Load */
        connect(btnLoad, &QPushButton::clicked, this, [this]() {
            QString filename = QFileDialog::getOpenFileName(
                this, "Open PPM Image", "", "PPM Files (*.ppm)");
            if (filename.isEmpty()) return;

            currentFile = filename;
            if (pipeline.loadImage(filename.toStdString())) {
                displayImage(filename);
                statusLabel->setText("✔  Loaded:  " + filename);
                setActionButtonsEnabled(true);
            } else {
                statusLabel->setText("✖  Failed to load image.");
                setActionButtonsEnabled(false);
            }
        });

        /* Process */
        connect(btnProcess, &QPushButton::clicked, this, [this, comboProcess]() {
            if (currentFile.isEmpty()) return;
            const int choice = comboProcess->currentIndex();

            bool gray    = (choice == 0);
            bool sharpen = (choice == 1);
            bool crop11  = (choice == 2);
            bool crop169 = (choice == 3);
            bool crop43  = (choice == 4);

            bool   doCrop      = crop11 || crop169 || crop43;
            double targetRatio = 1.0;
            if      (crop169) targetRatio = 16.0 / 9.0;
            else if (crop43)  targetRatio = 4.0  / 3.0;

            pipeline.applyProcessing(
                gray, false, 0, false, 0.0,
                false, sharpen, false, 1.0, 1.0,
                doCrop, targetRatio);

            pipeline.saveProcessed("processed.ppm");
            displayImage("processed.ppm");
            statusLabel->setText("✔  Processing applied – saved to processed.ppm");
        });

        /* Compress */
        connect(btnCompress, &QPushButton::clicked, this, [this]() {
            if (currentFile.isEmpty()) return;
            if (pipeline.compress("image.huff")) {
                statusLabel->setText("✔  Compression successful – saved to image.huff");
            } else {
                statusLabel->setText("✖  Compression failed.");
            }
        });

        /* Decompress */
        connect(btnDecompress, &QPushButton::clicked, this, [this]() {
            if (currentFile.isEmpty()) return;
            if (pipeline.decompress()) {
                pipeline.saveReconstructed("reconstructed.ppm");
                displayImage("reconstructed.ppm");
                statusLabel->setText("✔  Decompression successful – lossless match verified");
            } else {
                statusLabel->setText("✖  Decompression failed.");
            }
        });

        /* Open Directory */
        connect(btnOpenDir, &QPushButton::clicked, this, []() {
            QDesktopServices::openUrl(QUrl::fromLocalFile(QDir::currentPath()));
        });
    }

    void displayImage(const QString& filepath) {
        QPixmap pixmap(filepath);
        if (!pixmap.isNull()) {
            imageLabel->setPixmap(
                pixmap.scaled(imageLabel->size(),
                              Qt::KeepAspectRatio,
                              Qt::SmoothTransformation));
        }
    }
};

#include "main.moc"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    /* Load stylesheet */
    QFile styleFile("style.qss");
    if (styleFile.open(QFile::ReadOnly)) {
        app.setStyleSheet(QLatin1String(styleFile.readAll()));
    }

    ImageCompressorGUI window;
    window.showMaximized();
    return app.exec();
}